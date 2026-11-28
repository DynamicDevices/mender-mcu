/* SPDX-License-Identifier: Apache-2.0; Assisted-by: Briar.
 * Included only by storage.c, inside its existing NVS owner. */
#include <mender/application-storage.h>
static bool storage_app_namespace_valid(const struct mender_storage_app_namespace *ns)
{
    return ns && ns->first_key >= 0x100u && ns->key_count &&
        ns->key_count <= 0x10000u - ns->first_key &&
        ns->minimum_write && ns->minimum_write <= ns->maximum_record &&
        ns->maximum_record <= UINT16_MAX;
}
int mender_storage_app_init(const struct mender_storage_app_namespace *ns)
{
    if (!storage_app_namespace_valid(ns)) return -EINVAL;
    k_mutex_lock(&application_nvs_owner_lock, K_FOREVER);
    int rc = application_nvs_mounted ? 0 :
        (mender_storage_init_impl(true) == MENDER_OK ? 0 : -EIO);
    if (!rc && (size_t)mender_storage_nvs_handle.sector_size < ns->maximum_record + 16u)
        rc = -ENOSPC;
    k_mutex_unlock(&application_nvs_owner_lock);
    return rc;
}
int mender_storage_app_read(const struct mender_storage_app_namespace *ns,
                           unsigned slot, void *data, size_t capacity)
{
    if (!storage_app_namespace_valid(ns) || slot >= ns->key_count ||
        !data || !capacity || capacity > ns->maximum_record) return -EINVAL;
    k_mutex_lock(&application_nvs_owner_lock, K_FOREVER);
    int rc = application_nvs_mounted ? (int)nvs_read(&mender_storage_nvs_handle,
        ns->first_key + slot, data, capacity) : -ENODEV;
    k_mutex_unlock(&application_nvs_owner_lock);
    return rc;
}
int mender_storage_app_write(const struct mender_storage_app_namespace *ns,
                            unsigned slot, const void *data, size_t length)
{
    if (!storage_app_namespace_valid(ns) || slot >= ns->key_count || !data ||
        length < ns->minimum_write || length > ns->maximum_record) return -EINVAL;
    k_mutex_lock(&application_nvs_owner_lock, K_FOREVER);
    int rc = application_nvs_mounted ? (int)nvs_write(&mender_storage_nvs_handle,
        ns->first_key + slot, data, length) : -ENODEV;
    k_mutex_unlock(&application_nvs_owner_lock);
    return rc == 0 || rc == (int)length ? 0 : (rc < 0 ? rc : -EIO);
}
