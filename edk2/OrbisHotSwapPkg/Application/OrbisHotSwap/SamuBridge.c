/** @file
  EV2 SAMU key-service bridge, stage 0: no privileged hardware access.
  This source is independently authored and uses only EDK II interfaces.
**/
#include "SamuBridge.h"

#include <Library/BaseMemoryLib.h>
#include <Library/UefiLib.h>

VOID
Ev2SamuBridgeInitialize (
  OUT EV2_SAMU_BRIDGE *Bridge,
  IN UINT32 SourceFirmware,
  IN UINT32 ServiceFirmware
  )
{
  if (Bridge == NULL) {
    return;
  }

  ZeroMem (Bridge, sizeof (*Bridge));
  Bridge->Magic = EV2_SAMU_BRIDGE_MAGIC;
  Bridge->Version = EV2_SAMU_BRIDGE_ABI_VERSION;
  Bridge->Size = (UINT16)sizeof (*Bridge);
  Bridge->SourceFirmware = SourceFirmware;
  Bridge->ServiceFirmware = ServiceFirmware;
}

EFI_STATUS
Ev2SamuBridgeDispatch (
  IN CONST EV2_SAMU_BRIDGE *Bridge,
  IN CONST EV2_SAMU_REQUEST *Request,
  IN CONST VOID *Input OPTIONAL,
  OUT VOID *Output OPTIONAL,
  IN OUT UINTN *OutputLength
  )
{
  if (Bridge == NULL || Request == NULL || OutputLength == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  if (Bridge->Magic != EV2_SAMU_BRIDGE_MAGIC ||
      Bridge->Version != EV2_SAMU_BRIDGE_ABI_VERSION ||
      Bridge->Size != sizeof (*Bridge) ||
      Request->Magic != EV2_SAMU_BRIDGE_MAGIC ||
      Request->Version != EV2_SAMU_BRIDGE_ABI_VERSION ||
      Request->Size != sizeof (*Request)) {
    return EFI_INCOMPATIBLE_VERSION;
  }

  if (Request->SourceFirmware != Bridge->SourceFirmware ||
      Request->ServiceFirmware != Bridge->ServiceFirmware) {
    return EFI_UNSUPPORTED;
  }

  if (Request->Operation != Ev2SamuOpCapabilities &&
      Request->Operation != Ev2SamuOpOpaqueHandle) {
    return EFI_UNSUPPORTED;
  }

  if (Request->InputLength > EV2_SAMU_MAX_MESSAGE_BYTES ||
      Request->OutputCapacity > EV2_SAMU_MAX_MESSAGE_BYTES) {
    return EFI_BAD_BUFFER_SIZE;
  }

  if ((Request->InputLength != 0 && Input == NULL) ||
      (Request->OutputCapacity != 0 && Output == NULL)) {
    return EFI_INVALID_PARAMETER;
  }

  if (*OutputLength < Request->OutputCapacity) {
    *OutputLength = Request->OutputCapacity;
    return EFI_BUFFER_TOO_SMALL;
  }

  /* Never treat a handle as a pointer, key, or credential. */
  if (Request->Operation == Ev2SamuOpOpaqueHandle &&
      Request->KeyHandle == 0) {
    return EFI_INVALID_PARAMETER;
  }

  /* No transport is connected in this stage. */
  if (Bridge->Submit == NULL) {
    return EFI_NOT_READY;
  }

  return Bridge->Submit (
           Bridge->Context, Request, Input, Output, OutputLength
           );
}

EFI_STATUS
Ev2SamuBridgeSelfTest (
  VOID
  )
{
  EV2_SAMU_BRIDGE Bridge;
  EV2_SAMU_REQUEST Request;
  EFI_STATUS Status;
  UINTN OutputLength = 0;
  UINTN Failures = 0;

  Ev2SamuBridgeInitialize (&Bridge, 0x05530000U, 0x09000000U);
  ZeroMem (&Request, sizeof (Request));
  Request.Magic = EV2_SAMU_BRIDGE_MAGIC;
  Request.Version = EV2_SAMU_BRIDGE_ABI_VERSION;
  Request.Size = (UINT16)sizeof (Request);
  Request.SourceFirmware = Bridge.SourceFirmware;
  Request.ServiceFirmware = Bridge.ServiceFirmware;
  Request.Operation = Ev2SamuOpCapabilities;

  Status = Ev2SamuBridgeDispatch (
             &Bridge, &Request, NULL, NULL, &OutputLength
             );
  if (Status != EFI_NOT_READY) {
    ++Failures;
  }

  Request.Operation = Ev2SamuOpOpaqueHandle;
  Status = Ev2SamuBridgeDispatch (
             &Bridge, &Request, NULL, NULL, &OutputLength
             );
  if (Status != EFI_INVALID_PARAMETER) {
    ++Failures;
  }

  Request.KeyHandle = 1; /* Test token only; not a real SAMU handle. */
  Status = Ev2SamuBridgeDispatch (
             &Bridge, &Request, NULL, NULL, &OutputLength
             );
  if (Status != EFI_NOT_READY) {
    ++Failures;
  }

  Request.Operation = 0xFFFFFFFFU;
  Status = Ev2SamuBridgeDispatch (
             &Bridge, &Request, NULL, NULL, &OutputLength
             );
  if (Status != EFI_UNSUPPORTED) {
    ++Failures;
  }

  Print (
    L"[SAMU-ABI] v1 mock-free tests: %u failures; hardware backend absent\n",
    (UINT32)Failures
    );
  Print (L"[SAMU-ABI] No SAMU access, key extraction, or firmware modification\n");

  return (Failures == 0) ? EFI_SUCCESS : EFI_DEVICE_ERROR;
}
