/** @file
  Read-only PCI config-space survey for SAA-001.
  No inferred SAMU physical BAR, index/data register reads, or writes.
**/
#include "ApuSurvey.h"
#include <Protocol/PciRootBridgeIo.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/UefiLib.h>

typedef struct {
  UINT8 Bus;
  UINT8 Device;
  UINT8 Function;
  UINT16 Vendor;
  UINT16 DeviceId;
  CONST CHAR16 *Label;
} EV2_PCI_TARGET;

STATIC CONST EV2_PCI_TARGET mTargets[] = {
  {0, 0x01, 0, 0x1002, 0x9920, L"Liverpool GPU"},
  {0, 0x01, 1, 0x1002, 0x9921, L"Liverpool HDMI audio"},
  {0, 0x14, 1, 0x104d, 0x909e, L"Aeolia Ethernet"},
  {0, 0x14, 4, 0x104d, 0x90a1, L"Aeolia PCIe glue"}
};

EFI_STATUS Ev2ApuPciSurvey (VOID)
{
  EFI_STATUS Status;
  EFI_PCI_ROOT_BRIDGE_IO_PROTOCOL *Bridge = NULL;
  UINTN I;
  UINTN Matched = 0;
  UINT32 Id;

  Print(L"[APU-SURVEY] PCI IDs only (no SAMU hardware access)\n");
  Status = gBS->LocateProtocol(&gEfiPciRootBridgeIoProtocolGuid, NULL, (VOID **)&Bridge);
  if (EFI_ERROR(Status)) {
    Print(L"[APU-SURVEY] RootBridgeIo unavailable: %r\n", Status);
    return Status;
  }

  for (I = 0; I < sizeof(mTargets) / sizeof(mTargets[0]); ++I) {
    Id = MAX_UINT32;
    Status = Bridge->Pci.Read(
      Bridge, EfiPciWidthUint32,
      EFI_PCI_ADDRESS(mTargets[I].Bus, mTargets[I].Device, mTargets[I].Function, 0),
      1, &Id);
    if (EFI_ERROR(Status)) {
      Print(L"[APU-SURVEY] %s at 00:%02x.%u: %r\n",
        mTargets[I].Label, mTargets[I].Device, mTargets[I].Function, Status);
      continue;
    }
    Print(L"[APU-SURVEY] %s 00:%02x.%u %04x:%04x %s\n",
      mTargets[I].Label, mTargets[I].Device, mTargets[I].Function,
      (UINT32)(Id & 0xffffU), (UINT32)(Id >> 16),
      ((Id & 0xffffU) == mTargets[I].Vendor && (Id >> 16) == mTargets[I].DeviceId)
      ? L"MATCH" : L"DIFFERENT");
    if ((Id & 0xffffU) == mTargets[I].Vendor &&
        (Id >> 16) == mTargets[I].DeviceId) {
      ++Matched;
    }
  }

  Print(L"[APU-SURVEY] %u/%u PCI IDs matched; SAMU state remains unobserved\n",
    (UINT32)Matched, (UINT32)(sizeof(mTargets) / sizeof(mTargets[0])));
  Print(L"[APU-SURVEY] SBL GPU interface and Aeolia/Syscon ICC are separate paths\n");
  return (Matched > 0) ? EFI_SUCCESS : EFI_NOT_FOUND;
}
