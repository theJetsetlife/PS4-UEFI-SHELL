/** @file
  Registers the shim's disk image as a RAM disk, and hands OpenCore the CPU clock.

  The cycle script writes a FAT disk image (OpenCore + macOS recovery) into memory Linux keeps
  out of use; the shim reserves it and reports it in PS4_PLATFORM_INFO_HOB (revision 2).
**/

#include <Uefi.h>
#include <Library/DebugLib.h>
#include <Library/HobLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/UefiRuntimeServicesTableLib.h>
#include <Protocol/RamDisk.h>
#include <Guid/Ps4PlatformInfoHob.h>

//
// OpenCore measures the TSC against the ACPI PM timer, which does not count on the PS4, and then
// computes CPU and bus frequency 0 (XNU divides by the bus frequency early in i386_init). Its
// RELEASE build first takes a cached value from this variable; provide the shim's TSC rate there.
//
STATIC EFI_GUID  mOcVendorVariableGuid = {
  0x4D1FDA02, 0x38C7, 0x4A6A, { 0x9C, 0xC6, 0x4B, 0xCC, 0xA8, 0xB3, 0x01, 0x02 }
};

STATIC
VOID
Ps4ProvideCpuFrequency (
  IN UINT64  TscFrequency
  )
{
  EFI_STATUS  Status;

  if (TscFrequency == 0) {
    return;
  }

  Status = gRT->SetVariable (
                  L"acpi-cpu-frequency",
                  &mOcVendorVariableGuid,
                  EFI_VARIABLE_BOOTSERVICE_ACCESS,
                  sizeof (TscFrequency),
                  &TscFrequency
                  );
  DEBUG ((DEBUG_WARN, "PS4: acpi-cpu-frequency = %lu Hz for OpenCore: %r\n", TscFrequency, Status));
}

EFI_STATUS
EFIAPI
Ps4RamDiskDxeEntry (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_HOB_GUID_TYPE         *Hob;
  PS4_PLATFORM_INFO_HOB     *Info;
  EFI_RAM_DISK_PROTOCOL     *RamDisk;
  EFI_DEVICE_PATH_PROTOCOL  *DevicePath;
  EFI_STATUS                Status;
  CONST UINT8               *Mbr;

  Hob = GetFirstGuidHob (&gPs4PlatformInfoHobGuid);
  if (Hob == NULL) {
    return EFI_NOT_FOUND;
  }

  Info = (PS4_PLATFORM_INFO_HOB *)GET_GUID_HOB_DATA (Hob);
  if ((Info->Revision < 2) || (Info->RamDiskBase == 0) || (Info->RamDiskSize == 0)) {
    DEBUG ((DEBUG_WARN, "PS4: no RAM disk image\n"));
    return EFI_NOT_FOUND;
  }

  Ps4ProvideCpuFrequency (Info->TscFrequency);

  Mbr = (CONST UINT8 *)(UINTN)Info->RamDiskBase;
  DEBUG ((
    DEBUG_WARN,
    "PS4: RAM disk image at 0x%lx, %lu MB, sector 0 ends %02x %02x\n",
    Info->RamDiskBase,
    Info->RamDiskSize >> 20,
    Mbr[510],
    Mbr[511]
    ));

  Status = gBS->LocateProtocol (&gEfiRamDiskProtocolGuid, NULL, (VOID **)&RamDisk);
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "PS4: no RAM disk protocol: %r\n", Status));
    return Status;
  }

  Status = RamDisk->Register (Info->RamDiskBase, Info->RamDiskSize, &gEfiVirtualDiskGuid, NULL, &DevicePath);
  DEBUG ((DEBUG_WARN, "PS4: RAM disk registered: %r\n", Status));
  return Status;
}
