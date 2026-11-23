/** @file
  Independent read-only PS4 APU PCI identity survey.
  No SAMU message, key, MMIO, or DMA access.
**/
#ifndef EV2_APU_SURVEY_H_
#define EV2_APU_SURVEY_H_
#include <Uefi.h>
EFI_STATUS Ev2ApuPciSurvey (VOID);
#endif
