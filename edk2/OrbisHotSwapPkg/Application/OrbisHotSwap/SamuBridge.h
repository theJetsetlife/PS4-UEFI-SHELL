/** @file
  EV2 SAMU key-service bridge: independently authored interface contract.
  No firmware keys, SAMU command IDs, or third-party implementation are included.
**/
#ifndef EV2_SAMU_BRIDGE_H_
#define EV2_SAMU_BRIDGE_H_

#include <Uefi.h>

#define EV2_SAMU_BRIDGE_MAGIC        0x31425345U
#define EV2_SAMU_BRIDGE_ABI_VERSION  1U
#define EV2_SAMU_MAX_MESSAGE_BYTES   65536U

typedef enum {
  Ev2SamuOpCapabilities = 1,
  Ev2SamuOpOpaqueHandle = 2
} EV2_SAMU_OPERATION;

/* All fields are host-side descriptors, NOT an asserted Sony wire protocol. */
typedef struct {
  UINT32 Magic;
  UINT16 Version;
  UINT16 Size;
  UINT32 SourceFirmware;   /* e.g., 0x05530000 */
  UINT32 ServiceFirmware;  /* e.g., 0x09000000 */
  UINT32 Operation;
  UINT32 ServiceId;        /* Unassigned; not a known SAMU opcode */
  UINT64 KeyHandle;        /* Opaque session handle, never key bytes */
  UINT32 InputLength;
  UINT32 OutputCapacity;
} EV2_SAMU_REQUEST;

typedef EFI_STATUS (EFIAPI *EV2_SAMU_SUBMIT)(
  IN VOID *Context,
  IN CONST EV2_SAMU_REQUEST *Request,
  IN CONST VOID *Input OPTIONAL,
  OUT VOID *Output OPTIONAL,
  IN OUT UINTN *OutputLength
  );

typedef struct {
  UINT32 Magic;
  UINT16 Version;
  UINT16 Size;
  UINT32 SourceFirmware;
  UINT32 ServiceFirmware;
  EV2_SAMU_SUBMIT Submit;
  VOID *Context;
} EV2_SAMU_BRIDGE;

VOID
Ev2SamuBridgeInitialize (
  OUT EV2_SAMU_BRIDGE *Bridge,
  IN UINT32 SourceFirmware,
  IN UINT32 ServiceFirmware
  );

EFI_STATUS
Ev2SamuBridgeDispatch (
  IN CONST EV2_SAMU_BRIDGE *Bridge,
  IN CONST EV2_SAMU_REQUEST *Request,
  IN CONST VOID *Input OPTIONAL,
  OUT VOID *Output OPTIONAL,
  IN OUT UINTN *OutputLength
  );

EFI_STATUS
Ev2SamuBridgeSelfTest (
  VOID
  );

#endif
