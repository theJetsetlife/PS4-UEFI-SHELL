/** @file
  PS4 platform information handed from the shim to the UEFI payload as a GUIDed HOB.
  The shim (macos-ps4/shim/shim.c) writes exactly this layout.
**/
#ifndef PS4_PLATFORM_INFO_HOB_H_
#define PS4_PLATFORM_INFO_HOB_H_

#define PS4_PLATFORM_INFO_HOB_GUID \
  { 0xb9a8e14d, 0xceea, 0x4557, { 0x8c, 0xbf, 0xf9, 0x62, 0x77, 0x1f, 0xe0, 0x73 } }

#define PS4_PLATFORM_INFO_REVISION  2

#pragma pack(1)
typedef struct {
  UINT32    Revision;
  UINT32    Reserved;
  UINT64    TscFrequency;         ///< Hz, Linux's EMC-timer calibration (verified against NTP)
  UINT64    LapicTimerFrequency;  ///< Hz, LAPIC timer input clock measured by the shim (0 = unknown)
  UINT64    GlueBar2;             ///< Aeolia func 4 BAR2 physical base
  UINT64    GlueBar4;             ///< Aeolia func 4 BAR4 physical base (MSI block, HPET, UART, ICC)
  UINT64    ShimRegionBase;       ///< reserved crash-kexec region the shim and payload run from
  UINT64    ShimRegionSize;
  // Revision 2:
  UINT64    RamDiskBase;          ///< FAT disk image for the RAM disk (OpenCore + recovery), 0 = none
  UINT64    RamDiskSize;          ///< bytes
} PS4_PLATFORM_INFO_HOB;
#pragma pack()

extern EFI_GUID  gPs4PlatformInfoHobGuid;

#endif
