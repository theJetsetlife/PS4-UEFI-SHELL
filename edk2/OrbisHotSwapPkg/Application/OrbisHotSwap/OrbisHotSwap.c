#include <Uefi.h>
#include <Library/UefiLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/PrintLib.h>
#include <Protocol/LoadedImage.h>
#include <Protocol/SimpleFileSystem.h>
#include <Guid/FileInfo.h>

#include "SamuBridge.h"

#define IMAGE_LIMIT (128ULL * 1024ULL * 1024ULL)
#define ORBIS_SELF_MAGIC 0x1D3D154FU
#define ELF_EHDR_SIZE 64
#define ELF_PHDR_SIZE 56

STATIC UINT16 U16(CONST UINT8 *P) { return (UINT16)P[0] | ((UINT16)P[1] << 8); }
STATIC UINT32 U32(CONST UINT8 *P) { return (UINT32)P[0] | ((UINT32)P[1] << 8) | ((UINT32)P[2] << 16) | ((UINT32)P[3] << 24); }
STATIC UINT64 U64(CONST UINT8 *P) { return (UINT64)U32(P) | ((UINT64)U32(P + 4) << 32); }

STATIC EFI_STATUS InspectElf(CONST UINT8 *B, UINTN Size) {
  UINT64 Entry, Phoff, End, FileEnd, MemEnd;
  UINT16 Phentsize, Phnum, Type, Machine;
  UINTN I, Loads = 0;
  if (Size < ELF_EHDR_SIZE || CompareMem(B, "\x7f" "ELF", 4) != 0) {
    Print(L"Image is not an ELF executable. No loader is attempted.\n");
    return EFI_UNSUPPORTED;
  }
  if (B[4] != 2 || B[5] != 1 || B[6] != 1) {
    Print(L"Unsupported ELF class, byte order, or version.\n"); return EFI_UNSUPPORTED;
  }
  Type = U16(B + 16); Machine = U16(B + 18);
  if (Machine != 62 || (Type != 2 && Type != 3)) {
    Print(L"Not an x86-64 executable/shared ELF image (type=%u machine=%u).\n", Type, Machine);
    return EFI_UNSUPPORTED;
  }
  Entry = U64(B + 24); Phoff = U64(B + 32);
  Phentsize = U16(B + 54); Phnum = U16(B + 56);
  if (Phentsize != ELF_PHDR_SIZE || !Phnum || Phnum > 256 || Phoff > Size ||
      (UINT64)Phnum > ((UINT64)Size - Phoff) / Phentsize) {
    Print(L"Invalid program-header table.\n"); return EFI_COMPROMISED_DATA;
  }
  End = Phoff + (UINT64)Phnum * Phentsize;
  Print(L"ELF64 x86-64 type=%u entry=0x%lx phdr_count=%u phdr_end=0x%lx\n", Type, Entry, Phnum, End);
  for (I=0; I<Phnum; ++I) {
    CONST UINT8 *P = B + (UINTN)Phoff + I * Phentsize;
    UINT32 Ptype=U32(P);
    UINT64 Off=U64(P+8), Vaddr=U64(P+16), Filesz=U64(P+32), Memsz=U64(P+40);
    if (Ptype != 1) continue;
    if (Filesz > Memsz || Off > Size || Filesz > (UINT64)Size - Off ||
        Vaddr > MAX_UINT64 - Memsz) {
      Print(L"LOAD segment %u rejected: invalid bounds.\n", I);
      return EFI_COMPROMISED_DATA;
    }
    FileEnd=Off+Filesz; MemEnd=Vaddr+Memsz;
    Print(L"LOAD %u: offset=0x%lx vaddr=0x%lx file_end=0x%lx mem_end=0x%lx\n",
       I, Off, Vaddr, FileEnd, MemEnd);
    ++Loads;
  }
  if (!Loads) { Print(L"No loadable segments.\n"); return EFI_UNSUPPORTED; }
  Print(L"STRUCTURE ACCEPTED; BOOT ABI UNKNOWN; HANDOFF REFUSED.\n");
  return EFI_SUCCESS;
}

STATIC EFI_STATUS StageOrbisImage(CONST UINT8 *Image, UINTN Size) {
  EFI_STATUS Result;
  EFI_PHYSICAL_ADDRESS Base = 0;
  UINTN Pages = EFI_SIZE_TO_PAGES(Size);
  if (Size < 0x80 || U32(Image) != ORBIS_SELF_MAGIC) {
    Print(L"Expected Orbis SELF image; staging cancelled.\n");
    return EFI_UNSUPPORTED;
  }
  Result = gBS->AllocatePages(AllocateAnyPages, EfiLoaderData, Pages, &Base);
  if (EFI_ERROR(Result)) return Result;
  ZeroMem((VOID *)(UINTN)Base, EFI_PAGES_TO_SIZE(Pages));
  CopyMem((VOID *)(UINTN)Base, Image, Size);
  Print(L"[STAGE] SELF image: %lu bytes at physical 0x%lx (%lu pages)\n",
        (UINT64)Size, (UINT64)Base, (UINT64)Pages);
  Print(L"[STAGE] Code transfer: NOT IMPLEMENTED; only image staging is performed.\n");
  Result = gBS->FreePages(Base, Pages);
  if (!EFI_ERROR(Result)) Print(L"[STAGE] RAM image released.\n");
  return Result;
}

EFI_STATUS EFIAPI UefiMain(IN EFI_HANDLE ImageHandle, IN EFI_SYSTEM_TABLE *SystemTable) {
  EFI_STATUS Status, MapStatus;
  EFI_LOADED_IMAGE_PROTOCOL *Loaded = NULL;
  EFI_SIMPLE_FILE_SYSTEM_PROTOCOL *Fs = NULL;
  EFI_FILE_PROTOCOL *Root = NULL, *File = NULL;
  EFI_FILE_INFO *Info = NULL;
  UINTN InfoSize = 0, ReadSize = 0;
  UINT8 *Data = NULL;
  UINTN MapSize = 0, Key = 0, DescSize = 0;
  UINT32 DescVer = 0;
  EFI_MEMORY_DESCRIPTOR *Map = NULL;
  (VOID)SystemTable;
  Print(L"OrbisHotSwap 0.3 - SELF staging and SAMU ABI diagnostics\n");
  (VOID)Ev2SamuBridgeSelfTest();
  Print(L"No ExitBootServices, control register edits, or kernel jumps.\n");
  Status = gBS->HandleProtocol(ImageHandle, &gEfiLoadedImageProtocolGuid, (VOID**)&Loaded);
  if (EFI_ERROR(Status)) goto Done;
  Status = gBS->HandleProtocol(Loaded->DeviceHandle, &gEfiSimpleFileSystemProtocolGuid, (VOID**)&Fs);
  if (EFI_ERROR(Status)) goto Done;
  Status = Fs->OpenVolume(Fs, &Root);
  if (EFI_ERROR(Status)) goto Done;
  Status = Root->Open(Root, &File, L"\\80010002_kernel.self", EFI_FILE_MODE_READ, 0);
  if (EFI_ERROR(Status)) { Print(L"Place 80010002_kernel.self at the root of this filesystem.\n"); goto Done; }
  Status = File->GetInfo(File, &gEfiFileInfoGuid, &InfoSize, NULL);
  if (Status != EFI_BUFFER_TOO_SMALL || InfoSize == 0) goto Done;
  Info = AllocateZeroPool(InfoSize);
  if (!Info) { Status = EFI_OUT_OF_RESOURCES; goto Done; }
  Status = File->GetInfo(File, &gEfiFileInfoGuid, &InfoSize, Info);
  if (EFI_ERROR(Status)) goto Done;
  if (Info->FileSize == 0 || Info->FileSize > IMAGE_LIMIT) {
    Print(L"Image empty or exceeds 128 MiB limit.\n"); Status = EFI_BAD_BUFFER_SIZE; goto Done;
  }
  ReadSize = (UINTN)Info->FileSize;
  Data = AllocatePool(ReadSize);
  if (!Data) { Status = EFI_OUT_OF_RESOURCES; goto Done; }
  Status = File->Read(File, &ReadSize, Data);
  if (EFI_ERROR(Status) || ReadSize != (UINTN)Info->FileSize) {
    Print(L"Incomplete image read.\n"); Status = EFI_DEVICE_ERROR; goto Done;
  }
  Print(L"Image bytes: %lu\n", (UINT64)ReadSize);
  if (ReadSize >= sizeof(UINT32) && U32(Data) == ORBIS_SELF_MAGIC) {
    Print(L"Orbis SELF container detected.\n");
    Status = StageOrbisImage(Data, ReadSize);
  } else {
    Status = InspectElf(Data, ReadSize);
  }
  MapStatus=gBS->GetMemoryMap(&MapSize, NULL, &Key, &DescSize, &DescVer);
  if (MapStatus == EFI_BUFFER_TOO_SMALL && DescSize && MapSize < 1024*1024) {
    MapSize += DescSize * 8;
    Map=AllocatePool(MapSize);
    if (Map) {
      MapStatus=gBS->GetMemoryMap(&MapSize, Map, &Key, &DescSize, &DescVer);
      if (!EFI_ERROR(MapStatus)) Print(L"UEFI map: %lu bytes, %lu descriptors (not Orbis boot map).\n",(UINT64)MapSize,(UINT64)(MapSize/DescSize));
    }
  }
Done:
  Print(L"Handoff not implemented. Final staging status: %r\n", Status);
  if (Map) FreePool(Map);
  if (Data) FreePool(Data);
  if (Info) FreePool(Info);
  if (File) File->Close(File);
  if (Root) Root->Close(Root);
  return Status;
}
