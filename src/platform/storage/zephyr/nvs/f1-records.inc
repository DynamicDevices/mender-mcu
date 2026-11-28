/* SPDX-License-Identifier: Apache-2.0; Assisted-by: Briar.
 * Included only by storage.c, inside its existing single NVS owner. */
#include <mender/f1-records.h>
#include <string.h>
int mender_storage_f1_board_read(unsigned slot,void *data,size_t capacity)
{
    if (slot >= MENDER_F1_BOARD_KEYS || !data || !capacity ||
        capacity > MENDER_F1_BOARD_RECORD_MAX) return -EINVAL;
    k_mutex_lock(&f1_nvs_owner_lock, K_FOREVER);
    int rc = f1_nvs_mounted ? (int)nvs_read(&mender_storage_nvs_handle,
        MENDER_F1_BOARD_KEY_BASE + slot, data, capacity) : -ENODEV;
    k_mutex_unlock(&f1_nvs_owner_lock);
    if (rc > (int)capacity) rc = -EOVERFLOW;
    if (rc <= 0) {
        memset(data, 0, capacity);
        if (!rc) rc = -EBADMSG;
    }
    return rc;
}
int mender_storage_f1_board_write(unsigned slot,const void *data,size_t length)
{
    if (slot >= MENDER_F1_BOARD_KEYS || !data || !length ||
        length > MENDER_F1_BOARD_RECORD_MAX) return -EINVAL;
    k_mutex_lock(&f1_nvs_owner_lock, K_FOREVER);
    int rc = f1_nvs_mounted ? (int)nvs_write(&mender_storage_nvs_handle,
        MENDER_F1_BOARD_KEY_BASE + slot, data, length) : -ENODEV;
    k_mutex_unlock(&f1_nvs_owner_lock);
    return rc == 0 || rc == (int)length ? 0 : (rc < 0 ? rc : -EIO);
}
