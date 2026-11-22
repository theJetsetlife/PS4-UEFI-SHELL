# OrbisHotSwap v0.2 — EDK II application

This is the Orbis 5.53 SELF RAM-staging application, integrated into this repository's EDK II workspace.

**Scope:** Load a locally supplied `80010002_kernel.self` from the same FAT filesystem as the EFI app, copy its bytes into page-backed UEFI RAM, print staging and UEFI map diagnostics, then release memory. It does not transfer CPU control, replace OrbisOS, or implement a Sony boot protocol.

## GitHub Actions build

See `.github/workflows/orbis-hotswap.yml`. It builds `OrbisHotSwap.efi` using GCC5/X64 on Ubuntu and uploads **only the EFI application** as a CI artifact. No Sony firmware or kernel bytes are committed or uploaded.

## Local build

From the `edk2` directory:

```bash
make -C BaseTools -j2
. edksetup.sh
build -p OrbisHotSwapPkg/OrbisHotSwapPkg.dsc -a X64 -t GCC5 -b DEBUG -n 2
```

Put the resulting `OrbisHotSwap.efi` and your own `80010002_kernel.self` in the root of a FAT volume. Launch `OrbisHotSwap.efi` from the UEFI Shell.

Kernel content is user-supplied separately and deliberately absent from this Git repository and GitHub Actions build logs/artifacts.
