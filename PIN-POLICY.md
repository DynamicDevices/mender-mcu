# Common `mender-mcu` pin policy (Dynamic Devices)

**Status:** F1 storage-safety promotion candidate (2026-11-30); not active until reviewed/merged

**Owner:** firmware lanes using Hosted Mender MCU on Zephyr 4.4  

This fork (`DynamicDevices/mender-mcu`) is the **shared Mender MCU client** for
Active ESL / DD Zephyr products. Product firmware repos must **not** carry
divergent local copies of the client.

## Canonical pin

| Field | Value |
|-------|--------|
| Remote | `https://github.com/DynamicDevices/mender-mcu` |
| Branch (development) | `main` (the previous development branch is archived/retired) |
| **West `revision`** | **`7c0ada9ba1bf1b433fbb36e9489050f18539e821`** (full 40-char SHA) |
| Short | `7c0ada9` — *do not* use abbreviated SHAs in west manifests (CI `west update -o=--depth=1` cannot resolve them) |
| **Machine pin** | [`DD_PIN`](./DD_PIN) (one SHA, one line) — CI SoT |
| **Immutable tag** | `dd-pin-7c0ada9` planned at the exact client commit; not created or activated by this draft |

This client commit consolidates the maintained fork/upstream reconciliation,
generic application-record NVS API and persisted update-state hooks. Product
namespaces and adapters live in consumer code, not in this shared client. F1's
existing adapter preserves its legacy/128-key membership namespaces and old ABI;
other consumers must pass their own applicable source/native compatibility gates.
The client retains the reviewed RAM-staged image update path. This promotion
does not allocate product storage, provision identities, change partition maps,
or replace boot/update keys. The previous32a1f89 pin remains the live reference until
the coordinated promotion is reviewed and merged; a local candidate is not live.

This coordinated proposal does not activate the live canonical pin merely by
passing local candidate checks. Alex must review the shared-client and all four
consumer candidates, satisfy applicable review/smoke gates, then merge the shared
promotion before consumer canonical CI can pass. Consumer CI must continue to
reject live canonical pin drift; do not substitute a PR-local pin in that gate.
The canonical checker continues to reject live pin drift. Candidate-local checker
tests must be labelled as such, not counted as consumer CI against live main.
All applicable native/source smokes and required reviews/CI remain separate gates,
subject only to the development-promotion exception below.
No other-product hardware operation is authorised by this F1 promotion window;
conditional hardware checks are unperformed, not passed or inferred absent.
Historical LED-pin evidence remains in `docs/F1-LED-PIN-REPAIR-20261109.md` and is
not validation of this newer client candidate.

Predecessor pin `1dbc35b` on `feature/zephyr-4.4-mbedtls4` is **superseded** (local TLS/4.4 port replaced by upstream #247).

Docs-only commits on the pin branch after the pin SHA do **not** require consumer
west bumps — west tracks the **client** commit in `DD_PIN`, not branch tip.

## Consumer product repos (must match)

| Product | Manifest | Board focus |
|---------|----------|-------------|
| F1 gateway | [`zephyr-rt1186-f1`](https://github.com/DynamicDevices/zephyr-rt1186-f1) `f1-controller/west.yml` | FRDM-IMXRT1186 |
| Room display | [`zephyr-rt1170-room-display`](https://github.com/DynamicDevices/zephyr-rt1170-room-display) `room-display/west.yml` | MIMXRT1170-EVK |
| E-ink / RT118x integration | [`zephyr-rt1186-eink`](https://github.com/DynamicDevices/zephyr-rt1186-eink) `mender-mcu-integration/west.yml` | RT1180-EVK / FRDM-1186 reference |
| F1 Flexi controller | [`zephyr-mcx-f1-flexi`](https://github.com/active-esl/zephyr-mcx-f1-flexi) `app/west.yml` | MCXN947 candidate; hardware proof separate |

Agent skill (ops): `~/.cursor/skills/mender-hosted/` — Hosted tenant/PAT, deploy, accept.

## Rules

1. **One pin for all consumers.** Bumping `mender-mcu` means updating **every**
   consumer `west.yml` in the same change set (or coordinated PRs the same day).
2. **Full SHA only** in west manifests.
3. **No product-local forks** of `mender-mcu` source. If you need a client fix,
   land it here first, then bump pins.
4. **Product-local stays product-local:** board overlays, `device_type`, partition
   maps, MCUboot signing keys, ELE opaque TLS / `psa_crypto_driver`, artifact
   names, Hosted device groups.
5. **Proof class:** native_sim ≠ EVK flash ≠ custom PCB — pin is shared; proof is not.
6. After a pin bump: run the **smoke matrix** below before calling the bump done.
7. Consumer CI must run `scripts/check-consumer-pin.sh` (or equivalent) against
   `DD_PIN` so pin drift fails the build.

## How to bump

```bash
# 1) Land + push reviewed client commits on main
NEW=$(git rev-parse HEAD)   # full SHA of the *client* commit to pin

# 2) Update DD_PIN + PIN-POLICY + all four consumer west.yml (dry-run then apply)
./scripts/bump-consumer-pins.sh "$NEW"          # preview
./scripts/bump-consumer-pins.sh "$NEW" --apply

# 3) Annotate + push immutable tag
git tag -a "dd-pin-${NEW:0:7}" "$NEW" -m "Shared Zephyr 4.4 mender-mcu pin"
git push origin "dd-pin-${NEW:0:7}"

# 4) Commit/push this repo + each consumer; west update; smoke matrix
```

Local verify one consumer before push:

```bash
./scripts/check-consumer-pin.sh /data_drive/dd/zephyr-rt1186-f1/f1-controller/west.yml
```

## Smoke matrix (required after a pin bump)

Proof class must be named honestly. Check boxes in the bump PR / notes.

| # | Product | Check | Pass criteria |
|---|---------|-------|----------------|
| 1 | F1 | `./scripts/smoke-native-sim-mender.sh` (or native_sim Hosted path) | builds; Hosted check-in or documented noop path |
| 2 | F1 | FRDM Hosted (when board present) | `No deployment available` or intentional OTA finish on **fleet-signed** image |
| 3 | Room-display | `./scripts/build-native-sim.sh` (+ Mender smoke if wired) | host build green; note if OTA not yet on EVK |
| 4 | E-ink | `./scripts/test-mender-native-sim.sh` / Phase 0b | Hosted noop path green |
| 5 | E-ink | RT118x EVK/FRDM (when present) | Ethernet + Hosted check-in; OTA only if intended |

### Development promotion exception: `7c0ada9` (30 November 2026)

Alex explicitly approved promoting the existing shared-storage fix at
`7c0ada9ba1bf1b433fbb36e9489050f18539e821` for F1, with other-product tests
deferred and actual affected F1/shared CI still mandatory. The signed full
replacement proposal has digest
`03eaca3540328d15c71e4136661561fd42965d39a07727f33e4f2c84bf30c4a3`.
It keeps the existing expiry and accepts honest local self-review only within
the previously approved interval. This is not independent or App-published review.

For this exact revision, room-display and eInk build/runtime compatibility tests
are **deferred / not executed**, not passed. No other-product functional work or
test execution is resumed. This exception does not extend to later revisions.
Consumer metadata must still be coordinated, and the live canonical pin checker,
F1/shared CI, signing and ordinary current-head/base merge checks remain required.
Other products may regress without those deferred tests; none is qualified by
this F1 development promotion.

The storage fix adds existing-only NVS mount behavior, removes destructive FCB
failure fallback, and rejects malformed persisted update records. The actual
shared native regression passed against this exact source, including observed
write/erase guards; it does not prove whole-boot or physical rig safety. Existing
source-bound F1 parser/storage tests may be reused while unchanged. Hardware
resource use, image verification, authenticated CAN updates, boot confirmation
and actual rig operation remain separate acceptance checks. Hosted is disabled
for the named development rig; native/Hosted evidence is not CAN hardware proof.

### Development promotion exception: `32a1f89` (30 November 2026)

Alex explicitly authorized this development promotion without the E-ink Hosted
noop runtime test (matrix row 4). That test is **deferred / not executed**, not
passed; it is not a prerequisite for this named promotion. This exception is
specific to client commit `32a1f89ae0e320396644e4c37c05cca9b21e5364`, not a
standing exemption for later pin changes. No E-ink build, test or runtime work is
resumed by this promotion, and no E-ink runtime compatibility is claimed.

The F1 native simulator completed an uncompressed, isolated lab noop deployment
through download, install and commit; Hosted confirmed one device succeeded and
none failed. Its original simulated flash was preserved. This is native simulator
proof, not firmware flashing, reboot, signed-image or physical rig qualification.
Existing room-display native build and E-ink compile-only evidence remain their
original proof classes; neither substitutes for the deferred E-ink runtime test.

Canonical `DD_PIN` checking, coordinated full-SHA consumer manifests, required
F1/shared CI and current-head/base merge checks remain mandatory. Local self-review
is explicitly accepted for this F1 promotion on 30 November only; label it as
self-review, not independent review or an App-published pass. Physical flashing,
storage preservation, credentials and security gates are unchanged. A possible
E-ink runtime regression remains an acknowledged risk until separately tested.

Do **not** claim EVK/FRDM proof from native_sim alone.

## Out of scope for this repo

- Hosted Mender org / tenant tokens (Bitwarden `cursor-agent-lab`)  
- Per-product MCUboot key ceremonies  
- ELE HyperRAM / OCRAM NVM fixes (`DynamicDevices/psa_crypto_driver`)  
