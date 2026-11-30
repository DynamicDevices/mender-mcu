/* SPDX-License-Identifier: Apache-2.0; Assisted-by: Briar.
 * Kernel-only, synchronous NVS mount under the existing storage-owner lock.
 * The temporary device is never registered/published or retained by the NVS
 * handle. No recovery/format/program/erase can reach the backing driver here.
 */
#ifndef MENDER_NVS_MOUNT_EXISTING_H
#define MENDER_NVS_MOUNT_EXISTING_H
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <zephyr/drivers/flash.h>
#if defined(__has_include) && __has_include(<zephyr/kvss/nvs.h>)
#include <zephyr/kvss/nvs.h>
#else
#include <zephyr/fs/nvs.h>
#endif

struct mender_nvs_mount_reader {
    const struct device *backing;
    off_t offset;
    size_t length;
    bool mutation_attempted;
    int read_error;
};

static int mender_mount_read(const struct device *dev, off_t offset,
                             void *data, size_t length)
{
    struct mender_nvs_mount_reader *reader = (void *)dev->config;
    if (offset < reader->offset ||
        (uint64_t)(offset - reader->offset) > reader->length ||
        length > reader->length - (size_t)(offset - reader->offset)) {
        if (!reader->read_error) { reader->read_error = -EINVAL; }
        return -EINVAL;
    }
    int result = flash_read(reader->backing, offset, data, length);
    if (result) {
        if (result > 0) { result = -EIO; }
        if (!reader->read_error) { reader->read_error = result; }
    }
    return result;
}

static int mender_mount_write_denied(const struct device *dev, off_t offset,
                                     const void *data, size_t length)
{
    struct mender_nvs_mount_reader *reader = (void *)dev->config;
    reader->mutation_attempted = true;
    ARG_UNUSED(offset); ARG_UNUSED(data); ARG_UNUSED(length);
    return -EROFS;
}

static int mender_mount_erase_denied(const struct device *dev, off_t offset, size_t length)
{
    struct mender_nvs_mount_reader *reader = (void *)dev->config;
    reader->mutation_attempted = true;
    ARG_UNUSED(offset); ARG_UNUSED(length);
    return -EROFS;
}

static const struct flash_parameters *mender_mount_parameters(const struct device *dev)
{
    const struct mender_nvs_mount_reader *reader = dev->config;
    return flash_get_parameters(reader->backing);
}

#ifdef CONFIG_FLASH_PAGE_LAYOUT
static void mender_mount_layout(const struct device *dev,
    const struct flash_pages_layout **layout, size_t *count)
{
    const struct mender_nvs_mount_reader *reader = dev->config;
    const struct flash_driver_api *api = reader->backing->api;
    api->page_layout(reader->backing, layout, count);
}
#endif

static const struct flash_driver_api mender_mount_reader_api = {
    .read = mender_mount_read,
    .write = mender_mount_write_denied,
    .erase = mender_mount_erase_denied,
    .get_parameters = mender_mount_parameters,
#ifdef CONFIG_FLASH_PAGE_LAYOUT
    .page_layout = mender_mount_layout,
#endif
};

static int mender_nvs_mount_existing(struct nvs_fs *fs)
{
    if (!fs) { return -EINVAL; }
    fs->ready = false;
    if (!fs->flash_device || fs->offset < 0 || !fs->sector_size ||
        fs->sector_count < 2 || fs->sector_size > SIZE_MAX / fs->sector_count ||
        !device_is_ready(fs->flash_device) || k_is_in_isr()) {
        return -EINVAL;
    }
    const struct device *backing = fs->flash_device;
    const uintmax_t offset_max = ((uintmax_t)1 << (sizeof(off_t) * CHAR_BIT - 1)) - 1;
    const size_t length = (size_t)fs->sector_size * fs->sector_count;
    if (length > offset_max - (uintmax_t)fs->offset) { return -EINVAL; }
    const struct flash_driver_api *api = backing->api;
    if (!api || !api->read || !api->get_parameters) { return -EINVAL; }
#ifdef CONFIG_FLASH_PAGE_LAYOUT
    if (!api->page_layout) { return -EINVAL; }
#endif
    struct mender_nvs_mount_reader reader = {
        .backing = backing, .offset = fs->offset,
        .length = length,
    };
    struct device readonly = *backing;
    readonly.config = &reader;
    readonly.api = &mender_mount_reader_api;
    fs->ready = false;
    fs->flash_device = &readonly;
    int result = nvs_mount(fs);
    if (reader.mutation_attempted) { result = -EROFS; }
    /* NVS may interpret a failed comparison/read while exploring recovery.
     * Preserve any backing-read failure even if later code returns success or
     * attempts a denied recovery mutation. Never publish such a mount. */
    if (reader.read_error) { result = reader.read_error; }
    /* NVS retains the parameters returned by the backing driver, not the
     * temporary device/config. Restore the device on every return path.
     * Normal subsequent writes retain their existing owner/policy checks.
     */
    fs->flash_device = backing;
    if (result) { fs->ready = false; }
    return result;
}
#endif
