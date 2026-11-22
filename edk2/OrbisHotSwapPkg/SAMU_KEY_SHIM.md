# EV2 SAMU key-service shim (Stage 0)

The shim is a **host-side interface contract**, not a SAMU cryptographic key, SAMU firmware emulator, or an Orbis 5.53-to-9.00 compatibility implementation.

## Implemented

- Independently authored, versioned `EV2_SAMU_REQUEST` and `EV2_SAMU_BRIDGE` types
- Explicit source-firmware and service-firmware identifiers
- Opaque key-handle fields; no API for exporting protected key bytes
- Input/output size limits, null checks, version checks, and operation checks
- A backend callback to be populated only by a separately verified transport
- Four basic runtime checks: unbound capability query, missing handle, unbound handle operation, unsupported operation

## Intentionally not implemented

- Discovery or probing of SAMU hardware MMIO, DMA or queues
- Sony-specific SAMU commands, key derivation, authorization bypass or key extraction
- Retaining kernel 9.00 services across a kernel handoff
- Firmware image replacement or executing the staged Orbis 5.53 kernel

When no backend is present the bridge returns `EFI_NOT_READY`. The capabilities operation is a host-side placeholder and does not claim that a Sony SAMU command exists.

## Copyright and source provenance

The implementation above does not copy Al-Azif's CFW Toolkit source. See `COPYRIGHT_AND_PROVENANCE.md` for restrictions: the toolkit is all-rights-reserved, and Sony firmware remains separately supplied. Do not commit proprietary firmware or keys.
