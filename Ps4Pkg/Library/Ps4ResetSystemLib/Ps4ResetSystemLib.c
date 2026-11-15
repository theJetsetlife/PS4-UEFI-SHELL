/** @file
  ResetSystemLib for the PS4 (see the INF): log the request and park the CPU.
**/
#include <Uefi.h>
#include <Library/BaseLib.h>
#include <Library/DebugLib.h>
#include <Library/ResetSystemLib.h>
#include <Library/Ps4ReturnLib.h>

STATIC
VOID
Ps4Park (
  IN CONST CHAR8  *What
  )
{
  DEBUG ((DEBUG_ERROR, "PS4: %a requested - returning to Linux\n", What));
  Ps4ReturnToShim (PS4_RETURN_RESET);
  DEBUG ((DEBUG_ERROR, "PS4: no way back to Linux in this build - hold the power button\n"));
  CpuDeadLoop ();
}

VOID
EFIAPI
ResetCold (
  VOID
  )
{
  Ps4Park ("cold reset");
}

VOID
EFIAPI
ResetWarm (
  VOID
  )
{
  Ps4Park ("warm reset");
}

VOID
EFIAPI
ResetShutdown (
  VOID
  )
{
  Ps4Park ("shutdown");
}

VOID
EFIAPI
ResetPlatformSpecific (
  IN UINTN  DataSize,
  IN VOID   *ResetData
  )
{
  Ps4Park ("platform-specific reset");
}

VOID
EFIAPI
ResetSystem (
  IN EFI_RESET_TYPE  ResetType,
  IN EFI_STATUS      ResetStatus,
  IN UINTN           DataSize,
  IN VOID            *ResetData OPTIONAL
  )
{
  switch (ResetType) {
    case EfiResetWarm:
      ResetWarm ();
      break;
    case EfiResetShutdown:
      ResetShutdown ();
      break;
    case EfiResetPlatformSpecific:
      ResetPlatformSpecific (DataSize, ResetData);
      break;
    default:
      ResetCold ();
      break;
  }
}
