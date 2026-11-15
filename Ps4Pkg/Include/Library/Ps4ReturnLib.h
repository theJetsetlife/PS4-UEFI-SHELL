/** @file
  Hand control back to the PS4 shim, which boots Linux again so the RAM log can be read.
**/
#ifndef PS4_RETURN_LIB_H_
#define PS4_RETURN_LIB_H_

#define PS4_RETURN_ASSERT     1
#define PS4_RETURN_EXCEPTION  2
#define PS4_RETURN_RESET      3
#define PS4_RETURN_TIMEOUT    4

/** Records Reason in the RAM log and jumps to the shim. Returns only if returning is disabled. **/
VOID
EFIAPI
Ps4ReturnToShim (
  IN UINTN  Reason
  );

#endif
