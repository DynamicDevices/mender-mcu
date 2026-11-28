# Application storage and update-state hooks

Assisted-by: Briar.

## Storage owner boundary

The generic `mender/application-storage.h` interface lets trusted applications
allocate bounded record namespaces through the existing Zephyr NVS owner.
The dependency has no application record IDs, schemas or product slot meanings.
Keys below 0x100 remain reserved for Mender; namespaces must not wrap and must
provide valid write/record size bounds. Applications own collision avoidance
with other applications, schema validation, journaling and migration.

`mender_storage_app_init` mounts the existing owner without writing application
records or loading update caches, and checks sector capacity for the namespace.
Read returns the actual stored length (which may exceed supplied capacity) or
errno; applications must validate length and record format. Write returns zero
only for a complete or unchanged durable record. A short write is `-EIO`.
Any write error can be uncertain and requires read-only reconciliation, not an
automatic retry. Per-I/O locking is not a multi-record transaction or admission
authority. No second mount, raw erase, format or recovery-policy change is added.

Existing product adapters must move with this source API change before dependency
promotion. This source refactor does not promote any shared consumer pin.

## Update metadata and pinning

`mender_client_get_persisted_update_summary(id, state)` reads a fresh stored
deployment object and returns only a validated 36-character hexadecimal UUID
and integral state in the supported range. The ID buffer must hold 37 bytes.
`MENDER_NOT_FOUND` means no stored deployment; malformed or unreadable state is
an error, not idle. On failure with valid pointers the outputs are empty/-1.
The function frees its temporary deployment object and does not write storage.

Call `mender_client_pin_deployment(id)` before client activation, with a
lowercase UUID. Setup must be serialized by the caller; it is not a concurrent
runtime reconfiguration API. A second pin is rejected, including the same UUID.
The pin is immutable for the rest of the boot and checked for both new and
resumed deployments. It is consumed before terminal-record deletion, including
failed deletion, preventing reuse in that boot. An unpinned client retains its
normal deployment-selection behavior.

State persistence errors now stop update callbacks for the rest of the boot.
This latch is intentional: a later successful probe must not silently resume
callbacks after the relationship between durable state and performed actions
became uncertain. Recovery requires a subsequent boot with state validation;
automatic in-boot retry/clearing is not part of this API contract.
Loop detection is different from a persistence error: its counter-reset signal
transitions to FAILURE, persists that state and enters normal failure handling.
If persisting FAILURE fails, the same fail-closed latch stops callbacks.
Terminal-record deletion failures are retried on a subsequent scheduled run;
new deployment work remains blocked while cleanup is pending. A resumed END
record is cleaned up instead of replaying update callbacks.

Deployment-data CRC appending uses a separate allocation so ownership of the
caller's JSON buffer remains unchanged. CRC-check failure frees the temporary
read buffer rather than returning it as valid state.

## Offline regression tests

Run `python3 tests/application-hooks/test_hooks.py` with an installed C compiler
supporting AddressSanitizer and UndefinedBehaviorSanitizer (override with `CC`).
The fixtures compile actual hook function bodies from the candidate sources,
using synthetic NVS, allocation and metadata failures. Generic storage tests live in `tests/application-storage/run.py`. Hook tests cover UUID and
numeric-state validation, pin consumption, persistence-error latching, cleanup
retry state and CRC buffer ownership. No cloud, credentials or board is used.

These focused fixtures stub platform and JSON accessors: they do not compile
the complete client state machine, validate real flash readback, or establish
Zephyr integration, reboot recovery or physical-device acceptance. Full target
builds and independent exact-candidate review remain required downstream.

(Briar helped draft this)
