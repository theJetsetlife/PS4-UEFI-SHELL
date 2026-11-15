/** @file
  TimerLib on the TSC for the PS4 (see the INF).
**/
#include <PiPei.h>
#include <Library/BaseLib.h>
#include <Library/HobLib.h>
#include <Library/PcdLib.h>
#include <Library/TimerLib.h>
#include <Guid/Ps4PlatformInfoHob.h>

STATIC
UINT64
Ps4TscFrequency (
  VOID
  )
{
  //
  // No cache: some users run before their globals are writable or before the HOB list moves.
  // GetFirstGuidHob is a short walk; Stall() callers do not need it to be fast.
  //
  VOID                   *Hob;
  PS4_PLATFORM_INFO_HOB  *Info;

  Hob = GetFirstGuidHob (&gPs4PlatformInfoHobGuid);
  if (Hob != NULL) {
    Info = (PS4_PLATFORM_INFO_HOB *)GET_GUID_HOB_DATA (Hob);
    if (Info->TscFrequency != 0) {
      return Info->TscFrequency;
    }
  }

  return PcdGet64 (PcdPs4TscFrequencyDefault);
}

STATIC
VOID
Ps4TscDelay (
  IN UINT64  Ticks
  )
{
  UINT64  Start;

  Start = AsmReadTsc ();
  while (AsmReadTsc () - Start < Ticks) {
    CpuPause ();
  }
}

UINTN
EFIAPI
MicroSecondDelay (
  IN UINTN  MicroSeconds
  )
{
  Ps4TscDelay (DivU64x32 (MultU64x64 (MicroSeconds, Ps4TscFrequency ()), 1000000u));
  return MicroSeconds;
}

UINTN
EFIAPI
NanoSecondDelay (
  IN UINTN  NanoSeconds
  )
{
  Ps4TscDelay (DivU64x32 (MultU64x64 (NanoSeconds, Ps4TscFrequency ()), 1000000000u));
  return NanoSeconds;
}

UINT64
EFIAPI
GetPerformanceCounter (
  VOID
  )
{
  return AsmReadTsc ();
}

UINT64
EFIAPI
GetPerformanceCounterProperties (
  OUT UINT64  *StartValue  OPTIONAL,
  OUT UINT64  *EndValue    OPTIONAL
  )
{
  if (StartValue != NULL) {
    *StartValue = 0;
  }

  if (EndValue != NULL) {
    *EndValue = MAX_UINT64;
  }

  return Ps4TscFrequency ();
}

UINT64
EFIAPI
GetTimeInNanoSecond (
  IN UINT64  Ticks
  )
{
  UINT64  Frequency;
  UINT64  Seconds;
  UINT64  Remainder;

  Frequency = Ps4TscFrequency ();
  Seconds   = DivU64x64Remainder (Ticks, Frequency, &Remainder);
  return MultU64x32 (Seconds, 1000000000u) + DivU64x64Remainder (MultU64x32 (Remainder, 1000000000u), Frequency, NULL);
}
