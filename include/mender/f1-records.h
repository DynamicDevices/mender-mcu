/* SPDX-License-Identifier: Apache-2.0; Assisted-by: Briar. */
#ifndef MENDER_F1_RECORDS_H
#define MENDER_F1_RECORDS_H
#include <stddef.h>
/* Additive namespace ONLY. Existing F1 slots0..7 (0xf100..0xf107) and Mender
 * records are unchanged. This API reuses their single mounted NVS owner.
 * Namespace/layout/live-unused-data review is mandatory BEFORE first use.
 * Unknown keys are not free: the caller must refuse genesis over any existing
 * namespace record. No format/erase/delete/mount/rollback operation is exposed.
 */
#define MENDER_F1_BOARD_KEY_BASE 0xf200u
#define MENDER_F1_BOARD_KEYS 128u
#define MENDER_F1_BOARD_RECORD_MAX 1024u
/* Relative slot0..127, not an arbitrary NVS key. Read returns exact stored
 * length, -ENOENT, or negative error. Oversized records fail with -EOVERFLOW;
 * errors clear the supplied read buffer. Capacity is not a data-length promise.
 */
int mender_storage_f1_board_read(unsigned,void *,size_t);
/* Success0 means durable (including an identical existing record). Any error
 * can be an uncertain receipt: reconcile read-only, never blindly replay.
 * Exhaustion returns the actual NVS error; no data deletion/reformat fallback.
 * Caller must serialize complete multi-record admission/update transactions;
 * the owner lock protects each I/O, not an entire membership transaction.
 */
int mender_storage_f1_board_write(unsigned,const void *,size_t);
#endif
