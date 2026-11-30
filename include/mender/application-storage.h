/* SPDX-License-Identifier: Apache-2.0; Assisted-by: Briar. */
#ifndef MENDER_APPLICATION_STORAGE_H
#define MENDER_APPLICATION_STORAGE_H
#include <stddef.h>
#include <stdint.h>
/* Trusted application policy, not a remote request or authority token.
 * Keys below 0x100 are reserved for the storage owner's metadata.
 * The application allocates non-overlapping namespaces and owns schemas,
 * integrity, transactions and migration. No mount of a second NVS owner.
 */
struct mender_storage_app_namespace {
    uint16_t first_key;
    unsigned key_count;
    size_t minimum_write, maximum_record;
};
/* Mount the existing shared owner; never create application records here.
 * Zephyr NVS startup can mutate/recover storage unless
 * CONFIG_MENDER_STORAGE_NVS_MOUNT_EXISTING_ONLY is enabled. With that option,
 * startup requiring program/erase is rejected without backing-driver mutation.
 * Namespace/geometry checks do not prove live keys are unused or records valid.
 */
int mender_storage_app_init(const struct mender_storage_app_namespace *);
/* Read returns NVS's stored length, possibly greater than capacity, or errno.
 * Application must validate that length and its record format. Buffer contents
 * on failure are unspecified. The namespace's maximum_record bounds capacity.
 */
int mender_storage_app_read(const struct mender_storage_app_namespace *,unsigned,void *,size_t);
/* 0 means durable/unchanged. Errors can be uncertain: reconcile read-only,
 * never automatically retry. Owner lock serializes I/O, not transactions.
 */
int mender_storage_app_write(const struct mender_storage_app_namespace *,unsigned,const void *,size_t);
#endif
