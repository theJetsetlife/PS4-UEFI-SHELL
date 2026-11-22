# OrbisHotSwap v0.3 — EDK II application and SAMU interface

This package stages a user-supplied Orbis 5.53 SELF image in UEFI-owned RAM, reports memory diagnostics, releases the staging memory, and returns to the UEFI Shell. It does **not** transfer CPU control, replace OrbisOS, or implement a Sony boot protocol.

Version 0.3 also runs a **non-hardware SAMU bridge ABI self-test**. The interface is deliberately unbound and cannot access secure key material.

## Build

From the checked-in `edk2` workspace:

```bash
make -C BaseTools -j2
mkdir -p Conf
. edksetup.sh
build -p OrbisHotSwapPkg/OrbisHotSwapPkg.dsc -a X64 -t GCC -b DEBUG -n 2
```

GitHub Actions also builds this app: see `.github/workflows/orbis-hotswap.yml`. It publishes only the generated `OrbisHotSwap.efi` executable and its SHA-256 digest.

## Runtime

On a FAT volume containing `OrbisHotSwap.efi`, optionally place a separately supplied file named `80010002_kernel.self` at its root. Launch the application from the UEFI Shell. The SAMU ABI self-test runs before image staging; the image itself is still required for staging.

Read `SAMU_KEY_SHIM.md` and `COPYRIGHT_AND_PROVENANCE.md` before integrating further dependencies.

**No Sony firmware, protected keys, or all-rights-reserved CFW Toolkit code is included in the repository or CI artifacts.**
