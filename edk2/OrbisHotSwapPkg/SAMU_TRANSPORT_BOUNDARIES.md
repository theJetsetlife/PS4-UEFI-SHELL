# SAA-001 SAMU transport boundary — research correction

The **9.00 Orbis x86 host SBL service** passes through a host shared buffer and AMD APU/GPU indexed register interface; an ordinary SBL transaction has **not** been traced through the external EAP/EMC/Syscon ICC service. Host driver machine-code observations identify a 1 MiB allocation, 16 KiB alignment check, 168-byte higher-level request cap, and 24..4096-byte lower-level driver bounds. Observed index/data offsets `0x22000`/`0x22004` belong to an OS register abstraction and are **not** validated UEFI physical BAR addresses.

A separate **SNVS security-state route** is documented by fail0verflow: SAMU protects secure nonvolatile data associated with Syscon while Aeolia handles ICC communication. This external published link is **not** a captured live request from our PS4 and does not grant authority over SAMU's protected keys. Primary references:
- https://fail0verflow.com/blog/2018/ps4-aeolia/
- https://fail0verflow.com/blog/2018/ps4-syscon/

On SAA-001, SAMU resides **inside AMD Liverpool APU**, while Aeolia EAP/EMC and Syscon are separate silicon. Board scans do not show the internal APU-to-SAMU fabric.

### UEFI implementation boundary

`ApuSurvey.c` reads only the PCI vendor/device identity dword for a short known list of endpoints. No BAR probing/sizing, GPU MMIO, IOMMU or PCI command changes, DMA mappings, secure commands or SAMU key operations are performed.

Even if IDs match, continuity of GPUVM, interrupt ownership, cache coherency, and security-processor state across Directboot remains **unverified**. The old software `SamuBridge` key-handle contract was a wrong hypothesis and is intentionally absent from this branch.

Perimeter images (EAP KBL, EAP Kernel, EMC IPL, Syscon full/patch) remain useful for *offline format, boot-state and compatibility analysis* only. Do not treat image repackaging as bypassing SAMU's internal authorization.
