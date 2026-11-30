/* SPDX-License-Identifier: Apache-2.0; Assisted-by: Briar. */
#include <errno.h>
#include <string.h>
#include <zephyr/ztest.h>
#include <zephyr/drivers/flash/flash_simulator.h>
#include <zephyr/drivers/flash.h>
#include <zephyr/kvss/nvs.h>
#include <zephyr/storage/flash_map.h>
#include <zephyr/sys/crc.h>
#include <mender/application-storage.h>
#include <mender/client.h>
#include "storage.h"

#define PART storage_partition
#define PAGE 1024U
#define DATA_BYTES (2 * PAGE)
#define ALL_BYTES (4 * PAGE)
static const struct device *const dev = DEVICE_DT_GET(
    DT_MTD_FROM_PARTITION(DT_NODELABEL(PART)));
static uint8_t *region;
static uint8_t before[ALL_BYTES];
static unsigned mutations;

static int deny_write(const struct device *unused, off_t offset, uint8_t value)
{
    ARG_UNUSED(unused); ARG_UNUSED(offset); ARG_UNUSED(value);
    ++mutations;
    return -EROFS;
}
static int deny_erase(const struct device *unused, off_t offset)
{
    ARG_UNUSED(unused); ARG_UNUSED(offset);
    ++mutations;
    return -EROFS;
}
static const struct flash_simulator_cb deny = {
    .write_byte = deny_write, .erase_unit = deny_erase };

static void preserve_begin(void)
{
    memcpy(before, region, sizeof(before));
    mutations = 0;
    flash_simulator_set_callbacks(dev, &deny);
}
static void preserve_end(void)
{
    zassert_mem_equal(before, region, sizeof(before));
    zassert_equal(mutations, 0, "mutation reached backing driver");
    flash_simulator_set_callbacks(dev, NULL);
}

ZTEST(existing_storage, test_actual_owner_and_parser)
{
    size_t size;
    zassert_true(device_is_ready(dev));
    uint8_t *memory = flash_simulator_get_memory(dev, &size);
    zassert_not_null(memory);
    zassert_true(PARTITION_OFFSET(PART) + ALL_BYTES <= size);
    region = memory + PARTITION_OFFSET(PART);
    memset(region, 0xff, ALL_BYTES);
    const struct mender_storage_app_namespace ns = {
        .first_key = 0x1234, .key_count = 2,
        .minimum_write = 1, .maximum_record = 64 };
    uint8_t value[4];
    preserve_begin();
    zassert_equal(mender_storage_app_init(&ns), -EIO);
    zassert_equal(mender_storage_app_read(&ns, 0, value, sizeof(value)), -ENODEV);
    preserve_end();
    memset(region, 0x27, DATA_BYTES);
    preserve_begin();
    zassert_equal(mender_storage_app_init(&ns), -EIO);
    preserve_end();

    /* Set up valid simulated records using actual NVS. Not a second product
     * owner, data migration or authorization to format an installed device. */
    memset(region, 0xff, DATA_BYTES);
    struct nvs_fs fixture = { .flash_device = dev,
        .offset = PARTITION_OFFSET(PART), .sector_size = PAGE, .sector_count = 2 };
    zassert_ok(nvs_mount(&fixture));
    const uint8_t expected[] = {0x91, 0x27, 0x43, 0x68};
    zassert_equal(nvs_write(&fixture, ns.first_key, expected, sizeof(expected)), sizeof(expected));
    preserve_begin();
    zassert_ok(mender_storage_app_init(&ns));
    zassert_equal(mender_storage_app_read(&ns, 0, value, sizeof(value)), sizeof(value));
    zassert_mem_equal(value, expected, sizeof(value));
    preserve_end();
    const uint8_t updated[] = {0x52, 0x17, 0x34, 0x89};
    zassert_ok(mender_storage_app_write(&ns, 0, updated, sizeof(updated)));
    zassert_equal(mender_storage_app_read(&ns, 0, value, sizeof(value)), sizeof(value));
    zassert_mem_equal(value, updated, sizeof(value));

    memset(region + DATA_BYTES, 0x27, ALL_BYTES - DATA_BYTES);
    preserve_begin();
    zassert_equal(mender_storage_init(), MENDER_FAIL);
    preserve_end();

    char id[37]; int state;
    zassert_equal(mender_client_get_persisted_update_summary(id, &state), MENDER_NOT_FOUND);
    char json[] = "{\"version\":1,\"id\":\"11111111-2222-3333-4444-555555555555\","
        "\"artifact_name\":null,\"payload_types\":[],\"provides\":null,"
        "\"state\":0,\"state_data_store_count\":0}";
    zassert_equal(mender_storage_set_deployment_data(json), MENDER_OK);
    preserve_begin();
    zassert_equal(mender_client_get_persisted_update_summary(id, &state), MENDER_OK);
    zassert_equal(state, 0);
    preserve_end();
    char bad_json[sizeof(json) + 12];
    snprintf(bad_json, sizeof(bad_json), "%s trailing", json);
    zassert_equal(mender_storage_set_deployment_data(bad_json), MENDER_OK);
    preserve_begin();
    zassert_equal(mender_client_get_persisted_update_summary(id, &state), MENDER_FAIL);
    preserve_end();

    char marker[] = "shared-native-framing-fault-7519";
    zassert_equal(mender_storage_set_deployment_data(marker), MENDER_OK);
    uint8_t *found = NULL; unsigned matches = 0;
    for (unsigned i = 0; i + sizeof(marker) + sizeof(uint32_t) <= DATA_BYTES; ++i) {
        if (!memcmp(region + i, marker, sizeof(marker))) { found = region + i; ++matches; }
    }
    zassert_equal(matches, 1);
    found[sizeof(marker) - 1] = 'X';
    uint32_t crc = crc32_ieee(found, sizeof(marker));
    memcpy(found + sizeof(marker), &crc, sizeof(crc));
    preserve_begin();
    char *stored = NULL;
    zassert_equal(mender_storage_get_deployment_data(&stored), MENDER_FAIL);
    zassert_is_null(stored);
    preserve_end();
}
ZTEST_SUITE(existing_storage, NULL, NULL, NULL, NULL, NULL);
