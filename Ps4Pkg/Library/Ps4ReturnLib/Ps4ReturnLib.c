/** @file
  Jump back to the PS4 shim (see the INF). The shim's resume entry takes the reason in RCX.
**/
#include <Base.h>
#include <Library/BaseLib.h>
#include <Library/PcdLib.h>
#include <Library/Ps4ReturnLib.h>

#define PS4_LOG_MAGIC  0x474f4c34u   // "4LOG", struct shim_log in shim/shim_params.h

typedef
VOID
(EFIAPI *PS4_SHIM_RESUME)(
  IN UINTN  Reason
  );

VOID
EFIAPI
Ps4ReturnToShim (
  IN UINTN  Reason
  )
{
  volatile UINT32  *Log;

  if (!FixedPcdGetBool (PcdPs4ReturnToShim)) {
    return;
  }

  Log = (volatile UINT32 *)(UINTN)FixedPcdGet64 (PcdPs4LogBuffer);
  if ((Log[0] == PS4_LOG_MAGIC) && (Log[1] == 0)) {
    Log[1] = (UINT32)Reason;
  }

  DisableInterrupts ();
  ((PS4_SHIM_RESUME)(UINTN)FixedPcdGet64 (PcdPs4ShimResumeEntry))(Reason);
  CpuDeadLoop ();
}
