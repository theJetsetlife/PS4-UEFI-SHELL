#!/bin/bash
# Build EDK2's Universal Payload (ELF) inside the ps4-edk2 container.
# Usage: build-upl.sh [extra -D defines...]
set -euo pipefail
cd /work/edk2
export PYTHONDONTWRITEBYTECODE=1
export SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH:-$(date +%s)}   # virtual RTC's initial time
[ -x BaseTools/Source/C/bin/GenFw ] || make -C BaseTools -j"$(nproc)" >/work/basetools.log 2>&1
export PACKAGES_PATH=/work/edk2:/work
ARGS=("$@"); set --
set +u; source edksetup.sh >/dev/null; set -u
python3 UefiPayloadPkg/UniversalPayloadBuild.py -t GCC -a X64 -b DEBUG "${ARGS[@]}"
