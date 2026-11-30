# Existing-only storage startup regression

Native simulator only. Uses complete real shared storage/deployment/allocator
sources, real cJSON and real Zephyr NVS/FCB/flash simulator. Fixture configuration
is supplied as explicit compile definitions, not product Kconfig qualification.
Synthetic RAM flash is initialized/corrupted by the test. No real device,
credential, network, recovery/provisioning or firmware deployment is involved.

Configure with an existing Zephyr toolchain and cJSON checkout:

```
cmake -S tests/storage-existing -B <new-build-directory> -GNinja \
  -DBOARD=native_sim/native/64 \
  -DMENDER_TEST_CJSON_INCLUDE=<existing-cjson-directory-containing-cJSON.c>
cmake --build <new-build-directory>
<new-build-directory>/zephyr/zephyr.exe
```

Supply the existing Zephyr/Python/SDK paths for your workspace. Do not install
or download prerequisites through this test. It verifies guarded blank/corrupt
mount denial, clean existing records and later writes, failed FCB initialization
without destructive fallback, persisted-state validation and CRC-valid malformed
string framing. It is not exhaustive power-loss, hardware/bootloader, physical
preservation, application-record-schema or consumer compatibility proof.

Assisted-by: Briar
