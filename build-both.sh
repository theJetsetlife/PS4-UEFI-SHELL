#!/bin/bash
# Build the PS4 payload (out/upl-ps4.elf) and the QEMU stand-in (../qemu/out/upl-qemu.elf),
# after saving the EDK2 changes to ps4-edk2.patch.   build-both.sh [ps4|qemu]
set -uo pipefail
cd /mnt/build/macos-ps4/uefi
git -C edk2 diff > ps4-edk2.patch
COMMON="-D PS4=TRUE -D PS4_FB_DEBUG=TRUE -D MAX_LOGICAL_PROCESSORS=1 -D TIMER_SUPPORT=LAPIC -D RAM_DISK_ENABLE=TRUE
        -D SERIAL_DRIVER_ENABLE=FALSE -D DISABLE_SERIAL_TERMINAL=TRUE"
rc=0
for v in ${1:-qemu ps4}; do
  if [ "$v" = qemu ]; then X="-D PS4_QEMU=TRUE -D PS4_LAPIC_TIMER_HZ=1000000000"; D=../qemu/out/upl-qemu.elf
  else X="-D PS4_LOG_LEVEL=0x80000042"; D=out/upl-ps4.elf; fi
  docker run --rm -u "$(id -u):$(id -g)" -e HOME=/tmp -v "$PWD:/work" ps4-edk2:24.04 /work/build-upl.sh $COMMON $X > build-$v.log 2>&1
  r=$?; echo "$v: exit $r"; [ $r = 0 ] && cp edk2/Build/UefiPayloadPkgX64/UniversalPayload.elf "$D" || rc=1
done
exit $rc
