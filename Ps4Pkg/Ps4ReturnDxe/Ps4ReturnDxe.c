/** @file
  Returns to Linux (via the shim) PcdPs4ReturnAfterBootSeconds after ReadyToBoot, or after
  PcdPs4WatchdogSeconds in any case, so every test run ends with its log readable from Linux.
  With a RAM disk (OpenCore run) only the watchdog applies: the boot loader needs the time, and
  once it calls ExitBootServices no timer fires any more.
**/
#include <Uefi.h>
#include <Guid/EventGroup.h>
#include <Library/DebugLib.h>
#include <Library/HobLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/UefiLib.h>
#include <Library/Ps4ReturnLib.h>
#include <Guid/Ps4PlatformInfoHob.h>

STATIC EFI_EVENT  mTimer;

STATIC
VOID
EFIAPI
Ps4TimeUp (
  IN EFI_EVENT  Event,
  IN VOID       *Context
  )
{
  DEBUG ((DEBUG_ERROR, "PS4: %a - returning to Linux\n", (CHAR8 *)Context));
  Ps4ReturnToShim (PS4_RETURN_TIMEOUT);
}

STATIC
VOID
EFIAPI
Ps4ReadyToBoot (
  IN EFI_EVENT  Event,
  IN VOID       *Context
  )
{
  EFI_HOB_GUID_TYPE      *Hob;
  PS4_PLATFORM_INFO_HOB  *Info;

  gBS->CloseEvent (Event);
  Hob = GetFirstGuidHob (&gPs4PlatformInfoHobGuid);
  if (Hob != NULL) {
    Info = (PS4_PLATFORM_INFO_HOB *)GET_GUID_HOB_DATA (Hob);
    if ((Info->Revision >= 2) && (Info->RamDiskSize != 0)) {
      DEBUG ((DEBUG_ERROR, "PS4: ReadyToBoot with a RAM disk - only the watchdog stays armed\n"));
      return;
    }
  }

  if (FixedPcdGet32 (PcdPs4ReturnAfterBootSeconds) != 0) {
    DEBUG ((DEBUG_ERROR, "PS4: ReadyToBoot - returning to Linux in %u s\n", FixedPcdGet32 (PcdPs4ReturnAfterBootSeconds)));
    gBS->SetTimer (mTimer, TimerRelative, (UINT64)FixedPcdGet32 (PcdPs4ReturnAfterBootSeconds) * 10000000ull);
  }
}

EFI_STATUS
EFIAPI
Ps4ReturnDxeEntry (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS  Status;
  EFI_EVENT   ReadyToBoot;

  Status = gBS->CreateEvent (EVT_TIMER | EVT_NOTIFY_SIGNAL, TPL_CALLBACK, Ps4TimeUp, "timer expired", &mTimer);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  if (FixedPcdGet32 (PcdPs4WatchdogSeconds) != 0) {
    gBS->SetTimer (mTimer, TimerRelative, (UINT64)FixedPcdGet32 (PcdPs4WatchdogSeconds) * 10000000ull);
  }

  EfiCreateEventReadyToBootEx (TPL_CALLBACK, Ps4ReadyToBoot, NULL, &ReadyToBoot);
  DEBUG ((DEBUG_ERROR, "PS4: watchdog %u s, return %u s after ReadyToBoot\n",
    FixedPcdGet32 (PcdPs4WatchdogSeconds), FixedPcdGet32 (PcdPs4ReturnAfterBootSeconds)));
  return EFI_SUCCESS;
}
