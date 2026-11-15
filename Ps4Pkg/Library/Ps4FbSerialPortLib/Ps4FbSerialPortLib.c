/** @file
  Framebuffer text console posing as a serial port (see the INF).

  Text is drawn with a 5x7 font scaled x2 (12x16 cells: 160 columns x 67 rows at 1080p),
  white on black, in PANES columns of text side by side (3 x 52 characters x 51 rows below the
  shim's title at 1080p = about 150 lines per photo). Lower case is shown as upper case. A full
  pane continues in the next one, the last wraps to the first; the line after the cursor is
  always cleared, so the newest text is the one just above the blank line.
**/
#include <Base.h>
#include <Library/BaseLib.h>
#include <Library/IoLib.h>
#include <Library/PcdLib.h>
#include <Library/SerialPortLib.h>
#include <Library/Ps4ReturnLib.h>

#define FB_CONSOLE_MAGIC  0x4E4F4334u   // "4CON"
#define SCALE             2
#define CELL_W            (6 * SCALE)
#define CELL_H            (8 * SCALE)
#define PANES             3

typedef struct {
  UINT32    Magic;
  UINT32    Column;
  UINT32    Row;
  UINT32    TopRow;   ///< first row the console may use (the shim keeps its status above)
  UINT32    Pane;     ///< which side-by-side text column the cursor is in
} PS4_FB_CONSOLE_STATE;

// 5x7 glyphs for 0x20..0x5F, one byte per row, bit 4 = leftmost pixel.
STATIC CONST UINT8  mFont[64][7] = {
  { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 }, // ' '
  { 0x04, 0x04, 0x04, 0x04, 0x04, 0x00, 0x04 }, // !
  { 0x0a, 0x0a, 0x0a, 0x00, 0x00, 0x00, 0x00 }, // "
  { 0x0a, 0x0a, 0x1f, 0x0a, 0x1f, 0x0a, 0x0a }, // #
  { 0x04, 0x0f, 0x14, 0x0e, 0x05, 0x1e, 0x04 }, // $
  { 0x18, 0x19, 0x02, 0x04, 0x08, 0x13, 0x03 }, // %
  { 0x0c, 0x12, 0x14, 0x08, 0x15, 0x12, 0x0d }, // &
  { 0x0c, 0x04, 0x08, 0x00, 0x00, 0x00, 0x00 }, // '
  { 0x02, 0x04, 0x08, 0x08, 0x08, 0x04, 0x02 }, // (
  { 0x08, 0x04, 0x02, 0x02, 0x02, 0x04, 0x08 }, // )
  { 0x00, 0x04, 0x15, 0x0e, 0x15, 0x04, 0x00 }, // *
  { 0x00, 0x04, 0x04, 0x1f, 0x04, 0x04, 0x00 }, // +
  { 0x00, 0x00, 0x00, 0x00, 0x0c, 0x04, 0x08 }, // ,
  { 0x00, 0x00, 0x00, 0x1f, 0x00, 0x00, 0x00 }, // -
  { 0x00, 0x00, 0x00, 0x00, 0x00, 0x0c, 0x0c }, // .
  { 0x00, 0x01, 0x02, 0x04, 0x08, 0x10, 0x00 }, // /
  { 0x0e, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0e }, // 0
  { 0x04, 0x0c, 0x04, 0x04, 0x04, 0x04, 0x0e }, // 1
  { 0x0e, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1f }, // 2
  { 0x1f, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0e }, // 3
  { 0x02, 0x06, 0x0a, 0x12, 0x1f, 0x02, 0x02 }, // 4
  { 0x1f, 0x10, 0x1e, 0x01, 0x01, 0x11, 0x0e }, // 5
  { 0x06, 0x08, 0x10, 0x1e, 0x11, 0x11, 0x0e }, // 6
  { 0x1f, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08 }, // 7
  { 0x0e, 0x11, 0x11, 0x0e, 0x11, 0x11, 0x0e }, // 8
  { 0x0e, 0x11, 0x11, 0x0f, 0x01, 0x02, 0x0c }, // 9
  { 0x00, 0x0c, 0x0c, 0x00, 0x0c, 0x0c, 0x00 }, // :
  { 0x00, 0x0c, 0x0c, 0x00, 0x0c, 0x04, 0x08 }, // ;
  { 0x02, 0x04, 0x08, 0x10, 0x08, 0x04, 0x02 }, // <
  { 0x00, 0x00, 0x1f, 0x00, 0x1f, 0x00, 0x00 }, // =
  { 0x08, 0x04, 0x02, 0x01, 0x02, 0x04, 0x08 }, // >
  { 0x0e, 0x11, 0x01, 0x02, 0x04, 0x00, 0x04 }, // ?
  { 0x0e, 0x11, 0x01, 0x0d, 0x15, 0x15, 0x0e }, // @
  { 0x0e, 0x11, 0x11, 0x1f, 0x11, 0x11, 0x11 }, // A
  { 0x1e, 0x11, 0x11, 0x1e, 0x11, 0x11, 0x1e }, // B
  { 0x0e, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0e }, // C
  { 0x1c, 0x12, 0x11, 0x11, 0x11, 0x12, 0x1c }, // D
  { 0x1f, 0x10, 0x10, 0x1e, 0x10, 0x10, 0x1f }, // E
  { 0x1f, 0x10, 0x10, 0x1e, 0x10, 0x10, 0x10 }, // F
  { 0x0e, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0f }, // G
  { 0x11, 0x11, 0x11, 0x1f, 0x11, 0x11, 0x11 }, // H
  { 0x0e, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0e }, // I
  { 0x07, 0x02, 0x02, 0x02, 0x02, 0x12, 0x0c }, // J
  { 0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11 }, // K
  { 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1f }, // L
  { 0x11, 0x1b, 0x15, 0x15, 0x11, 0x11, 0x11 }, // M
  { 0x11, 0x11, 0x19, 0x15, 0x13, 0x11, 0x11 }, // N
  { 0x0e, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0e }, // O
  { 0x1e, 0x11, 0x11, 0x1e, 0x10, 0x10, 0x10 }, // P
  { 0x0e, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0d }, // Q
  { 0x1e, 0x11, 0x11, 0x1e, 0x14, 0x12, 0x11 }, // R
  { 0x0f, 0x10, 0x10, 0x0e, 0x01, 0x01, 0x1e }, // S
  { 0x1f, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04 }, // T
  { 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0e }, // U
  { 0x11, 0x11, 0x11, 0x11, 0x11, 0x0a, 0x04 }, // V
  { 0x11, 0x11, 0x11, 0x15, 0x15, 0x15, 0x0a }, // W
  { 0x11, 0x11, 0x0a, 0x04, 0x0a, 0x11, 0x11 }, // X
  { 0x11, 0x11, 0x11, 0x0a, 0x04, 0x04, 0x04 }, // Y
  { 0x1f, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1f }, // Z
  { 0x0e, 0x08, 0x08, 0x08, 0x08, 0x08, 0x0e }, // [
  { 0x00, 0x10, 0x08, 0x04, 0x02, 0x01, 0x00 }, // backslash
  { 0x0e, 0x02, 0x02, 0x02, 0x02, 0x02, 0x0e }, // ]
  { 0x04, 0x0a, 0x11, 0x00, 0x00, 0x00, 0x00 }, // ^
  { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1f }, // _
};

#define PS4_LOG_MAGIC   0x474f4c34u   // "4LOG": struct shim_log in shim/shim_params.h
#define PS4_LOG_HEADER  64

/** Appends to the RAM log the shim set up (read back from Linux after the round trip). **/
STATIC
VOID
LogAppend (
  IN CONST UINT8  *Buffer,
  IN UINTN        Length
  )
{
  volatile UINT32  *Magic;
  volatile UINT64  *Used;
  UINT8            *Text;
  UINT64           Room;

  Magic = (volatile UINT32 *)(UINTN)FixedPcdGet64 (PcdPs4LogBuffer);
  if (*Magic != PS4_LOG_MAGIC) {
    return;
  }

  Used = (volatile UINT64 *)(UINTN)(FixedPcdGet64 (PcdPs4LogBuffer) + 8);
  Text = (UINT8 *)(UINTN)(FixedPcdGet64 (PcdPs4LogBuffer) + PS4_LOG_HEADER);
  Room = FixedPcdGet64 (PcdPs4LogSize) - PS4_LOG_HEADER;
  while ((Length-- > 0) && (*Used < Room)) {
    Text[*Used] = *Buffer++;
    *Used       = *Used + 1;
  }
}

/** TRUE if Buffer contains Needle (both short ASCII). **/
STATIC
BOOLEAN
Contains (
  IN CONST UINT8  *Buffer,
  IN UINTN        Length,
  IN CONST CHAR8  *Needle
  )
{
  UINTN  Index;
  UINTN  Match;

  for (Index = 0; Index < Length; Index++) {
    for (Match = 0; Needle[Match] != 0 && Index + Match < Length && Buffer[Index + Match] == (UINT8)Needle[Match]; Match++) {
    }

    if (Needle[Match] == 0) {
      return TRUE;
    }
  }

  return FALSE;
}

STATIC
PS4_FB_CONSOLE_STATE *
ConsoleState (
  VOID
  )
{
  PS4_FB_CONSOLE_STATE  *State;

  State = (PS4_FB_CONSOLE_STATE *)(UINTN)FixedPcdGet64 (PcdPs4FbConsoleState);
  if (State->Magic != FB_CONSOLE_MAGIC) {
    State->Magic  = FB_CONSOLE_MAGIC;
    State->Column = 0;
    State->Row    = 0;
    State->TopRow = 0;
    State->Pane   = 0;
  }

  return State;
}

STATIC
VOID
FillCell (
  IN UINT32  Column,
  IN UINT32  Row,
  IN UINT8   Char
  )
{
  volatile UINT32  *Line;
  UINT32           X;
  UINT32           Y;
  UINT32           Px;
  UINT32           Py;
  UINT8            Bits;
  UINT32           Index;

  if ((Char >= 0x60) && (Char <= 0x7e)) {
    Char = (Char >= 'a' && Char <= 'z') ? (UINT8)(Char - 'a' + 'A') : (Char == '`') ? '\'' : (Char == '|') ? '!' : (Char == '{') ? '(' : (Char == '}') ? ')' : '-';
  }

  Index = ((Char >= 0x20) && (Char < 0x60)) ? (UINT32)(Char - 0x20) : (UINT32)('?' - 0x20);

  for (Y = 0; Y < CELL_H; Y++) {
    Py   = Row * CELL_H + Y;
    Line = (volatile UINT32 *)(UINTN)(FixedPcdGet64 (PcdPs4FbBase) + (UINT64)Py * FixedPcdGet32 (PcdPs4FbStride));
    Bits = ((Y / SCALE) < 7) ? mFont[Index][Y / SCALE] : 0;
    for (X = 0; X < CELL_W; X++) {
      Px       = Column * CELL_W + X;
      Line[Px] = (((X / SCALE) < 5) && ((Bits & (0x10 >> (X / SCALE))) != 0)) ? 0x00ffffff : 0x00000000;
    }
  }
}

STATIC
UINT32
PaneColumns (
  VOID
  )
{
  return FixedPcdGet32 (PcdPs4FbWidth) / CELL_W / PANES;
}

STATIC
VOID
ClearRow (
  IN UINT32  Pane,
  IN UINT32  Row
  )
{
  UINT32  Column;

  for (Column = 0; Column < PaneColumns (); Column++) {
    FillCell (Pane * PaneColumns () + Column, Row, ' ');
  }
}

STATIC
VOID
NextLine (
  IN OUT PS4_FB_CONSOLE_STATE  *State
  )
{
  UINT32  Rows;

  Rows          = FixedPcdGet32 (PcdPs4FbHeight) / CELL_H;
  State->Column = 0;
  State->Row++;
  if (State->Row >= Rows) {
    State->Row  = State->TopRow;
    State->Pane = (State->Pane + 1) % PANES;
  }

  ClearRow (State->Pane, State->Row);
  if (State->Row + 1 >= Rows) {
    ClearRow ((State->Pane + 1) % PANES, State->TopRow);
  } else {
    ClearRow (State->Pane, State->Row + 1);
  }
}

RETURN_STATUS
EFIAPI
SerialPortInitialize (
  VOID
  )
{
  return RETURN_SUCCESS;
}

UINTN
EFIAPI
SerialPortWrite (
  IN UINT8  *Buffer,
  IN UINTN  NumberOfBytes
  )
{
  PS4_FB_CONSOLE_STATE  *State;
  UINTN                 Index;
  UINT32                Columns;

  if ((Buffer == NULL) || (NumberOfBytes == 0)) {
    return 0;
  }

  State   = ConsoleState ();
  Columns = PaneColumns () - 1;   // one blank cell between panes
  for (Index = 0; Index < NumberOfBytes; Index++) {
    if (FixedPcdGetBool (PcdPs4DebugPortE9)) {
      IoWrite8 (0xE9, Buffer[Index]);
    }

    if (Buffer[Index] == '\n') {
      NextLine (State);
    } else if (Buffer[Index] == '\r') {
      State->Column = 0;
    } else {
      if (State->Column >= Columns) {
        NextLine (State);
      }

      FillCell (State->Pane * PaneColumns () + State->Column++, State->Row, Buffer[Index]);
    }
  }

  LogAppend (Buffer, NumberOfBytes);

  //
  // Fatal messages end the run: EDK2 parks the CPU right after printing them, so hand control
  // back to the shim (which boots Linux) once the message is on screen and in the log.
  //   ASSERT: "ASSERT [Module] File(Line): Expr" (also "ASSERT_EFI_ERROR (...)")
  //   CPU exception dump: ends with " (ImageBase=..., EntryPoint=...) !!!!" (printed as the last of
  //   three pieces) or "!!!! Can't find image information. !!!!"
  //
  if (Contains (Buffer, NumberOfBytes, "ASSERT [") || Contains (Buffer, NumberOfBytes, "DXE_ASSERT!")) {
    Ps4ReturnToShim (PS4_RETURN_ASSERT);
  } else if ((Contains (Buffer, NumberOfBytes, "ImageBase=") && Contains (Buffer, NumberOfBytes, "!!!!")) ||
             Contains (Buffer, NumberOfBytes, "Can't find image information"))
  {
    Ps4ReturnToShim (PS4_RETURN_EXCEPTION);
  }

  return NumberOfBytes;
}

UINTN
EFIAPI
SerialPortRead (
  OUT UINT8  *Buffer,
  IN  UINTN  NumberOfBytes
  )
{
  return 0;
}

BOOLEAN
EFIAPI
SerialPortPoll (
  VOID
  )
{
  return FALSE;
}

RETURN_STATUS
EFIAPI
SerialPortSetControl (
  IN UINT32  Control
  )
{
  return RETURN_UNSUPPORTED;
}

RETURN_STATUS
EFIAPI
SerialPortGetControl (
  OUT UINT32  *Control
  )
{
  *Control = 0;
  return RETURN_SUCCESS;
}

RETURN_STATUS
EFIAPI
SerialPortSetAttributes (
  IN OUT UINT64              *BaudRate,
  IN OUT UINT32              *ReceiveFifoDepth,
  IN OUT UINT32              *Timeout,
  IN OUT EFI_PARITY_TYPE     *Parity,
  IN OUT UINT8               *DataBits,
  IN OUT EFI_STOP_BITS_TYPE  *StopBits
  )
{
  return RETURN_UNSUPPORTED;
}
