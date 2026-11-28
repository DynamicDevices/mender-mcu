# Additive F1 board-record namespace

Assisted-by: Briar.

This candidate adds relative slots0..127 at NVS keys0xf200..0xf27f to the
existing single Mender Zephyr NVS owner. Existing Mender keys, F1 slots0..7,
record formats, CRC, locking, mounting and deployment logs are unchanged.
The public API cannot mount, erase, delete, reformat or address arbitrary keys.
It propagates exhaustion and uncertain writes; callers must reconcile read-only.
An oversized/empty stored record is an error, not absence or permission to format.

The intended consumer uses two banks of64 records: one144-byte root and at most
63 chunks of1024bytes per bank. That is a format bound, NOT proof that maximum
payloads fit a particular flash. Actual layout/capacity/unknown-record inspection
and independent review are mandatory before initialisation or live writes.
The controller's old records/epoch/log regions must not be repurposed. Complete
admission/config/update ownership must span the transaction above this per-I/O
lock. Manufacturer identity and namespace access do not authorise membership.

`python3 tests/f1-records/run.py` compiles the actual API implementation under
ASan/UBSan, checks all128 relative keys, bounds, owner locking, unavailable owner,
oversized/empty/unknown records, ENOSPC propagation, identical writes and short
write failure. This is synthetic I/O, not flash power-loss or device acceptance.
The consumer atomic-store tests separately cover interruption around every I/O.

This change does not promote DD_PIN or change PIN-POLICY. Shared canonical-pin
promotion still requires the existing coordinated four-consumer process and
smoke matrix. This F1 task must not change unrelated consumer repositories or
claim their qualification. No hardware writes or shipment artifacts are made.
