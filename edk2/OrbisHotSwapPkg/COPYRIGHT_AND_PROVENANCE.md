# Copyright and provenance policy — Orbis HotSwap / EV2 SAMU bridge

This file documents handling of third-party copyrighted material in the Orbis HotSwap research build. This notice is **not a grant of rights** to third-party material.

## Existing EDK II code
- Preserve all preexisting EDK II SPDX identifiers, copyright notices, license texts, and required attribution in any copied or modified files.
- Keep EDK II's applicable license terms with distributions of modified EDK II code.
- Do not replace upstream headers with EV2 headers or imply that EV2 owns upstream code.

## Al-Azif PS4 CFW Toolkit
- Source: https://github.com/Al-Azif/ps4-cfw-toolkit
- Copyright: **Copyright (c) 2022 Al Azif**
- The repository's `LICENSE` states: **All rights reserved, contact for licensing and distribution requests.**
- Code from this repository must **not** be copied, vendored, ported, or redistributed in this project without explicit permission or another valid legal basis.
- Reading public source to understand file format distinctions is not equivalent to receiving a software license.
- Any independent interfaces or code must be documented as independently authored; don't represent copied implementations as clean-room work.

## Sony / PS4 proprietary components
- `80010002_kernel.self`, PUP/DEC extracts, SAMU firmware, key material, and related proprietary assets are **separate user-supplied inputs**.
- Preserve original files and byte-for-byte provenance; don't strip notices or misrepresent ownership.
- Do **not** commit these proprietary binaries or keys to the repository, publish in Actions artifacts, or place sensitive bytes in CI logs.
- Manifests may include non-sensitive filenames, firmware version, byte lengths, and cryptographic hashes.
- The application reads the file from a separately prepared FAT volume at runtime. No proprietary image is embedded in the EFI program.

## Future integrations
Before importing any third-party file or patch:
1. Record source URL, upstream commit/revision, author, license, and any copyright notices.
2. Confirm actual rights for copying, modification, and redistribution.
3. Retain original headers and include required notices in distributed source/binaries.
4. If rights are uncertain, keep the implementation out of the repository and use a documented external input or independently authored interface.
5. Never include protected keys or credentials in source, build outputs, or log archives.

## Status
As of this notice, OrbisHotSwap's EDK II integration is a separately authored staging application. The SAMU key-service interface is only a proposed compatibility layer; **it does not contain or expose actual protected keys**, and no third-party CFW Toolkit code has been imported here.
