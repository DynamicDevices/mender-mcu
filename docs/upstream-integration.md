# Upstream integration into the maintained fork

This candidate merges upstream main
`1b3df49db253f8819f97fa1b9a5371e5488ee4ce` into fork main
`67b124a27b7e77f9d04eb0c2df54dc2f87d8616a` without changing consumer pins.
It is development source, not a release or hardware qualification.

## Conflict decisions

- Keep both the fork's unreleased notes and upstream's release history.
- Retain durable state-transition failure handling and terminal cleanup. Apply
  that handling also to upstream's new no-reboot rollback transition; never run
  another state callback after a failed persistence operation.
- Combine upstream ESP-IDF deployment-log support with the fork's bounded
  allocation for long messages. Use upstream's local-level logging macro while
  retaining the source filename in the message.
- Preserve the ESP-IDF storage-label build definition and explanatory comment.
- Retain the fork's Zephyr NVS storage implementation exactly. This preserves
  caller-allocated application records, the single owner/lock, mount-only
  initialization, checked deployment-data writes and owned CRC buffers.

## Deliberately deferred storage-recovery difference

Upstream adds a marker and automatic NVS wiping on mount failure, marker
mismatch, or missing marker without recognized valid Mender records. Consumers
may own other records in that NVS, which upstream's legacy-data recognition does
not reconstruct. This integration does **not** adopt that erase policy, introduce
markers or change existing stored bytes. A separate explicit recovery/layout
decision and preservation/re-onboarding tests are needed before doing so.
The old recovery behaviour is retained, not claimed equivalent to upstream.

## Verification and remaining limits

Actual-C ASan/UBSan fixtures cover update-state persistence/loop detection and
cleanup, deployment-data CRC ownership and invalid reads, generic existing-owner
application namespaces with bounds/faults/locking, and RAM staging with allocator,
chunk-order and incomplete-close failures. The transition fixture uses the
actual upstream error-classification macro.

Exact-head CI and genuine independent review remain required before merge.
These fixtures do not establish ESP-IDF or Zephyr target/runtime qualification,
flash preservation on a physical board, or any consumer-pin promotion.

Assisted-by: Briar
