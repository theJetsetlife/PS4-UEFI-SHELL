# OrbisHotSwap v0.3 — read-only APU survey

This branch builds directly on the known-working v0.2 **EDK II RAM-staging** source, **not** on the abandoned key-handle shim branch. It adds an evidence-backed, read-only PCI identity survey and does not change Directboot, CPU handoff, GPUs, or protected firmware.

## New capability
`ApuSurvey.c` uses `EFI_PCI_ROOT_BRIDGE_IO_PROTOCOL` to read **one standard PCI config dword** at each of four known bus/device/function addresses (00:01.0 GPU 1002:9920; 00:01.1 HDMI 1002:9921; 00:14.1 Aeolia Ethernet 104d:909e; 00:14.4 Aeolia glue 104d:90a1). It reports expected or different device IDs. PCI identity is **not SAMU status**; in particular, no APU GPU register-bank address is inferred from the indexed-register code offsets.

There is no MMIO, DMA, PCI config write, SAMU message submission, Syscon command, key handling or firmware alteration. Survey failure does not block normal staging and return to EFI Shell.

## Build
From `edk2/`:
```bash
make -C BaseTools -j2
mkdir -p Conf
. edksetup.sh
build -p OrbisHotSwapPkg/OrbisHotSwapPkg.dsc -a X64 -t GCC -b DEBUG -n 2
```

Place the separately supplied 5.53 `80010002_kernel.self` at the root of the same FAT filesystem to exercise RAM staging. The code copies the SELF into UEFI RAM, prints the allocation, frees it and returns to Shell. **No executable mapping or kernel handoff is implemented.** CI uploads the EFI program only.

See `SAMU_TRANSPORT_BOUNDARIES.md` for the SAA-001 split between x86 SBL/APU traffic and Aeolia–Syscon ICC/SNVS.

Copyright: original sources retain notices; Sony binaries, secrets and all-rights-reserved Al-Azif toolkit source are not committed.
