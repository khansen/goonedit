//---------------------------------------------------------------------------
#include <vcl.h>
#pragma hdrstop

#include "bmp256.h"
#include "gooneditor.h"
//---------------------------------------------------------------------------
#pragma package(smart_init)
#pragma resource "*.dfm"
TMainForm *MainForm;

// Following is a NES R,G,B palette by Loopy.

BYTE NESPalette[] = {
    117, 117, 117, 0,
     39,  27, 143, 0,
      0,   0, 171, 0,
     71,   0, 159, 0,
    143,   0, 119, 0,
    171,   0,  19, 0,
    167,   0,   0, 0,
    127,  11,   0, 0,
     67,  47,   0, 0,
      0,  71,   0, 0,
      0,  81,   0, 0,
      0,  63,  23, 0,
     27,  63,  95, 0,
      0,   0,   0, 0,
      0,   0,   0, 0,
      0,   0,   0, 0,
    188, 188, 188, 0,
      0, 115, 239, 0,
     35,  59, 239, 0,
    131,   0, 243, 0,
    191,   0, 191, 0,
    231,   0,  91, 0,
    219,  43,   0, 0,
    203,  79,  15, 0,
    139, 115,   0, 0,
      0, 151,   0, 0,
      0, 171,   0, 0,
      0, 147,  59, 0,
      0, 131, 139, 0,
      0,   0,   0, 0,
      0,   0,   0, 0,
      0,   0,   0, 0,
    255, 255, 255, 0,
     63, 191, 255, 0,
     95, 151, 255, 0,
    167, 139, 253, 0,
    247, 123, 255, 0,
    255, 119, 183, 0,
    255, 119,  99, 0,
    255, 155,  59, 0,
    243, 191,  63, 0,
    131, 211,  19, 0,
     79, 223,  75, 0,
     88, 248, 152, 0,
      0, 235, 219, 0,
      0,   0,   0, 0,
      0,   0,   0, 0,
      0,   0,   0, 0,
    255, 255, 255, 0,
    171, 231, 255, 0,
    199, 215, 255, 0,
    215, 203, 255, 0,
    255, 199, 255, 0,
    255, 199, 219, 0,
    255, 191, 179, 0,
    255, 219, 171, 0,
    255, 231, 163, 0,
    227, 255, 163, 0,
    171, 243, 191, 0,
    179, 255, 207, 0,
    159, 255, 243, 0,
      0,   0,   0, 0,
      0,   0,   0, 0,
      0,   0,   0, 0
    };

//---------------------------------------------------------------------------
__fastcall TMainForm::TMainForm(TComponent* Owner)
    : TForm(Owner)
{
}
//---------------------------------------------------------------------------

void __fastcall TMainForm::LoadGFXResource(BYTE res)
{
BYTE bufflen, repcount, dataval;
int infoaddr, chunkaddr, vramaddr, cpuaddr;

memset(VRAM, 0, 0x2000);
infoaddr = (ROM[0x1C2BD+(res<<1)] | (ROM[0x1C2BD+(res<<1)+1] << 8)) + 0x10010;
const int romsize = sizeof(ROM);
const int vramsize = sizeof(VRAM);
while (infoaddr < romsize && ROM[infoaddr] != 0xFF)
    {   // decompress a chunk
    if (infoaddr + 3 > romsize)
        return;
    chunkaddr = (ROM[infoaddr] * 0x4000) + 0x10;
    cpuaddr = ROM[infoaddr+1] | (ROM[infoaddr+2] << 8);
    chunkaddr += cpuaddr & 0x3FFF;
    if (chunkaddr + 2 > romsize)
        return;
    vramaddr = ROM[chunkaddr+1] | (ROM[chunkaddr] << 8);
    chunkaddr += 2;
    while (true)
        {
        if (chunkaddr >= romsize)
            return;
        repcount = ROM[chunkaddr++];
        if (repcount == 0xFF)
            break;
        bufflen = (BYTE)(repcount & 0x7F);
        if (vramaddr + bufflen > vramsize)
            return;
        if (repcount < 0x80)
            {   // RLE
            if (chunkaddr >= romsize)
                return;
            dataval = ROM[chunkaddr++];
            for (int i=0; i<repcount; i++)
                VRAM[vramaddr++] = dataval;
            }
        else
            {   // Uncompressed
            if (chunkaddr + bufflen > romsize)
                return;
            for (int i=0; i<bufflen; i++)
                VRAM[vramaddr++] = ROM[chunkaddr++];
            }
        }   // while
    infoaddr += 3;  // next chunk info
    }   // while
}

//---------------------------------------------------------------------------

void __fastcall TMainForm::Open1Click(TObject *Sender)
{
if (OpenDialog->Execute() == false)
    {
    if (ROMLoaded)
        return;
    int result = Application->MessageBox("You must select a Goonies II ROM to open.", "Error message", MB_OKCANCEL);
    if (result == ID_CANCEL)
        Application->Terminate();
    else
        Open1Click(Sender);
    return;
    }

strcpy(FileName, OpenDialog->FileName.c_str());

// Open file

FileHandle = CreateFile(FileName,
                        GENERIC_READ,
                        NULL,
                        NULL,
                        OPEN_EXISTING,
                        FILE_ATTRIBUTE_NORMAL,
                        NULL);
if (FileHandle == INVALID_HANDLE_VALUE)
    {
    Application->MessageBox("Could not open the specified file.", "Error message", MB_OK);
    Open1Click(Sender);
    return;
    }

// Retrieve filesize

FileSize = GetFileSize(FileHandle, NULL);
if (FileSize != 131088)
    {
    Application->MessageBox("Error: The Goonies II ROM must be 131,088 bytes in size.", "Size error", MB_OK);
    CloseHandle(FileHandle);
    Open1Click(Sender);
    return;
    }

// Read contents of file

ReadFile(FileHandle,
        ROM,
        FileSize,
        &NumBytes,
        NULL);
CloseHandle(FileHandle);

// Check if ROM ID at 1FFF9h is correct

if (memcmp(&ROM[0x1FFF9], "GOONIES", 7))
    {
    Application->MessageBox("Fatal error: The ROM ID string is incorrect. This is not a valid Goonies II ROM!", "Error message", MB_OK);
    Application->Terminate();
    return;
    }

ROMLoaded = true;
ScrollBar1Change(Sender);
}
//---------------------------------------------------------------------------

void __fastcall TMainForm::Exit1Click(TObject *Sender)
{
Application->Terminate();
}
//---------------------------------------------------------------------------

void __fastcall TMainForm::File1Click(TObject *Sender)
{
Save1->Enabled = ROMLoaded;
SaveAs1->Enabled = ROMLoaded;
}
//---------------------------------------------------------------------------
void __fastcall TMainForm::FormShow(TObject *Sender)
{
Open1Click(Sender);
}
//---------------------------------------------------------------------------

void __fastcall TMainForm::FormCreate(TObject *Sender)
{
// Set up bitmap header

GoonBmp.bminfo.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
GoonBmp.bminfo.bmiHeader.biWidth = 128;
GoonBmp.bminfo.bmiHeader.biHeight = -128;
GoonBmp.bminfo.bmiHeader.biPlanes = 1;
GoonBmp.bminfo.bmiHeader.biBitCount = 8;
GoonBmp.bminfo.bmiHeader.biCompression = BI_RGB;
GoonBmp.bminfo.bmiHeader.biSizeImage = 0;
GoonBmp.bminfo.bmiHeader.biClrUsed = 0;
GoonBmp.bminfo.bmiHeader.biClrImportant = 0;

// Create bitmap

GoonBmp.bmhnd = CreateDIBSection(GetDC(MainForm->Handle),
                                (BITMAPINFO *)&GoonBmp.bminfo,
                                DIB_RGB_COLORS,
                                &GoonBmp.bmptr,
                                NULL,
                                NULL);

// Create bit patterns

for (int z=0; z<8; z++)
    for (int y=0; y<256; y++)
        for (int x=0; x<8; x++)
            ((BYTE *)BitPatterns[z])[(y << 3) + x] = (BYTE)(((y >> (x ^ 7)) & 1) << z);
}
//---------------------------------------------------------------------------

void __fastcall TMainForm::FormDestroy(TObject *Sender)
{
if (GoonBmp.bmhnd)
    DeleteObject(GoonBmp.bmhnd);
}
//---------------------------------------------------------------------------

void __fastcall TMainForm::LoadNESPalette(int paladdr, int numcols, int firstcol, Bitmap256 *bmp)
{
BYTE nescol;
for (int i=0; i<numcols; i++)
    {
    nescol = (BYTE)(ROM[paladdr+i] & 0x3F);
    bmp->bminfo.bmiColors[firstcol+i].rgbBlue = NESPalette[(nescol << 2) + 2];
    bmp->bminfo.bmiColors[firstcol+i].rgbGreen = NESPalette[(nescol << 2) + 1];
    bmp->bminfo.bmiColors[firstcol+i].rgbRed = NESPalette[(nescol << 2) + 0];
    bmp->bminfo.bmiColors[firstcol+i].rgbReserved = 0;
    }
}
//---------------------------------------------------------------------------

void __fastcall TMainForm::Load3DRoom(BYTE room)
{
int addr;
addr = (ROM[0x1F26B + (room<<1)] | (ROM[0x1F26C + (room<<1)] << 8)) - 0x8000 + 0x4010;
RoomData = &ROM[addr];
addr = (ROM[0x6391 + (room<<1)] | (ROM[0x6392 + (room<<1)] << 8)) - 0x8000 + 0x4010;
ItemData = &ROM[addr];
addr = (ROM[0x668B + (room<<1)] | (ROM[0x668C + (room<<1)] << 8)) - 0x8000 + 0x4010;
DoorData = &ROM[addr];
Draw3DRoom();
}

//---------------------------------------------------------------------------

void __fastcall TMainForm::Load3DRoomSelection(BYTE sel)
{
int addr;
BYTE gfx, pal, room;
gfx = ROM[0x1F19F+sel];
LoadGFXResource(gfx);
pal = ROM[0x4E3F + (gfx-12)];
addr = (ROM[0x1C49A + (pal<<1)] | (ROM[0x1C49B + (pal<<1)] << 8)) + 0x10012;
PalData = &ROM[addr];
LoadNESPalette(addr, 32, 0, &GoonBmp);
room = ROM[0x5C9F+sel];
Load3DRoom(room);
}

//---------------------------------------------------------------------------

void __fastcall TMainForm::Draw3DRoom(void)
{
BYTE macro;
for (BYTE j=0; j<4; j++)
    {   // 4 macros vertically
    for (BYTE i=0; i<4; i++)
        {   // 4 macros horizontally
        macro = RoomData[(j << 2) + i];
        Draw3DMacro(macro, i, j);
        }
    }
RenderNameTable();
Draw3DItem();
}

//---------------------------------------------------------------------------

void __fastcall TMainForm::Draw3DMacro(BYTE mac, BYTE x, BYTE y)
{
int macroaddr = (mac << 4) + 0x7068;
    for (int j=0; j<4; j++)
        for (int i=0; i<4; i++)
            NameTable[(y << 2) + j][(x << 2) + i] = ROM[macroaddr++];
AttribTable[y][x] = ROM[0x6FB1 + mac];
}

//---------------------------------------------------------------------------

void __fastcall TMainForm::Draw3DItem(void)
{
//if (ItemData[2] == 0)
//    return; // No item in room
DrawFrame(64, 96, ItemData[1]);
}

//---------------------------------------------------------------------------

void __fastcall TMainForm::DrawFrame(BYTE x, BYTE y, BYTE frame)
{
BYTE numtiles, tile, xpos, ypos, attrib, val;
int frameaddr;
frameaddr = (ROM[0xA509 + (frame<<1)] | (ROM[0xA50A + (frame<<1)] << 8)) + 0x10;
numtiles = ROM[frameaddr++];
for (int i=0; i<numtiles; i++)
    {
    val = ROM[frameaddr++];
    if (val >= 0x80)
        ypos = (BYTE)((val >> 1) | 0x80);
    else
        ypos = (BYTE)(val >> 1);
    tile = ROM[frameaddr++];
    if ((val & 1) == 0)
        attrib = ROM[frameaddr++];
    xpos = ROM[frameaddr++];
    if (ypos < 0x80)
        ypos = (BYTE)(y + ypos);
    else
        ypos = (BYTE)(y - ((ypos ^ 0xFF) + 1));
    if (xpos < 0x80)
        xpos = (BYTE)(x + xpos);
    else
        xpos = (BYTE)(x - ((xpos ^ 0xFF) + 1));
    DrawSprite(xpos, ypos, tile, attrib);
    }
}

//---------------------------------------------------------------------------

void __fastcall TMainForm::DrawSprite(BYTE x, BYTE y, BYTE tile, BYTE attribs)
{
BYTE *tileptr, pal, val;
unsigned __int64 paladd, tileline;
int bmpos, tilesel = 0;
tileptr = &VRAM[tile << 4];
pal = (BYTE)((attribs & 3) + 4);
paladd = (pal << 2) | ((pal << 2) << 8) | ((pal << 2) << 16) | ((pal << 2) << 24);
paladd += paladd * 4294967296;
bmpos = (y << 7) + x;   // Calculate position on bitmap
switch (attribs >> 6)
    {
    case 0: // Normal
    for (int a=0; a<16; a++) // Do 16 lines
        {
        if (bmpos >= (128*128))
            break;
        if (a == 8)
            tilesel = 16;
        tileline = BitPatterns[0][tileptr[(a & 7) + tilesel]] | BitPatterns[1][tileptr[(a & 7) + 8 + tilesel]] | paladd;
        for (int b=0; b<8; b++)
            {
            val = (BYTE)(tileline >> (b << 3));
            if (val & 3)
                ((BYTE *)GoonBmp.bmptr)[bmpos+b] = val;
            }
        bmpos += 128;
        }
    break;

    case 1: // Horizontal flip
    for (int a=0; a<16; a++) // Do 16 lines
        {
        if (bmpos >= (128*128))
            break;
        if (a == 8)
            tilesel = 16;
        tileline = BitPatterns[0][tileptr[(a & 7) + tilesel]] | BitPatterns[1][tileptr[(a & 7) + 8 + tilesel]] | paladd;
        for (int b=0; b<8; b++)
            {
            val = (BYTE)(tileline >> (b << 3));
            if (val & 3)
                ((BYTE *)GoonBmp.bmptr)[bmpos+(7-b)] = val;
            }
        bmpos += 128;
        }
    break;

    case 2: //Vertical flip
    for (int a=15; a>=0; a--) // Do 16 lines
        {
        if (bmpos >= (128*128))
            break;
        if (a == 8)
            tilesel = 16;
        tileline = BitPatterns[0][tileptr[(a & 7) + tilesel]] | BitPatterns[1][tileptr[(a & 7) + 8 + tilesel]] | paladd;
        for (int b=0; b<8; b++)
            {
            val = (BYTE)(tileline >> (b << 3));
            if (val & 3)
                ((BYTE *)GoonBmp.bmptr)[bmpos+b] = val;
            }
        bmpos += 128;
        }
    break;

    case 3: // Both
    for (int a=15; a>=0; a--) // Do 16 lines
        {
        if (bmpos >= (128*128))
            break;
        if (a == 8)
            tilesel = 16;
        tileline = BitPatterns[0][tileptr[(a & 7) + tilesel]] | BitPatterns[1][tileptr[(a & 7) + 8 + tilesel]] | paladd;
        for (int b=0; b<8; b++)
            {
            val = (BYTE)(tileline >> (b << 3));
            if (val & 3)
                ((BYTE *)GoonBmp.bmptr)[bmpos+(7-b)] = val;
            }
        bmpos += 128;
        }
    break;
    }   // end switch
}

//---------------------------------------------------------------------------

void __fastcall TMainForm::RenderNameTable(void)
{
int attribdata, pal, tile;
unsigned __int64 paladd;
DWORD bmpos = 0;
BYTE *tileptr;
for (int y=0; y<16; y++)
    {
    for (int x=0; x<16; x++)
        {
        attribdata = AttribTable[y >> 2][x >> 2];
        pal = (attribdata >> (((y & 2) << 1) + (x & 2))) & 3;
        paladd = (pal << 2) | ((pal << 2) << 8) | ((pal << 2) << 16) | ((pal << 2) << 24);
        paladd += paladd * 4294967296;
        tile = NameTable[y][x];
        tileptr = &VRAM[(tile << 4) + 0x1000];
        for (int a=0; a<8; a++) // Do eight lines
            ((unsigned __int64 *)GoonBmp.bmptr)[bmpos + x + (a << 4)] = BitPatterns[0][tileptr[a]]
                                                                        | BitPatterns[1][tileptr[a+8]] | paladd;
        }
    bmpos += 128;
    }
}

//---------------------------------------------------------------------------

void __fastcall TMainForm::ScrollBar1Change(TObject *Sender)
{
CurrentSel = (BYTE)ScrollBar1->Position;
Load3DRoomSelection(CurrentSel);
FormPaint(Sender);
}
//---------------------------------------------------------------------------

void __fastcall TMainForm::FormPaint(TObject *Sender)
{
HDC WinHDC = GetDC(MainForm->Handle);
StretchDIBits(WinHDC,
                0,
                0,
                512,
                512,
                0,
                0,
                128,
                128,
                GoonBmp.bmptr,
                (BITMAPINFO *) &GoonBmp.bminfo,
                DIB_RGB_COLORS,
                SRCCOPY);
ReleaseDC(MainForm->Handle, WinHDC);
Canvas->TextOut(10, 525, IntToStr(ScrollBar1->Position));
}
//---------------------------------------------------------------------------

void __fastcall TMainForm::FormKeyDown(TObject *Sender, WORD &Key,
      TShiftState /* Shift */)
{
if (!ROMLoaded || !DoorData)
    return;
int doorofs = 1;
switch (Key)
    {
    case VK_RIGHT:
    if ((DoorData[0] & 1) == 0)
        return; // Can't go right
    break;
    case VK_LEFT:
    if ((DoorData[0] & 2) == 0)
        return; // Can't go left
    if (DoorData[0] & 1)
        doorofs += 3;
    break;
    case VK_DOWN:
    if ((DoorData[0] & 4) == 0)
        return; // Can't go down
    if (DoorData[0] & 2)
        doorofs += 3;
    if (DoorData[0] & 1)
        doorofs += 3;
    break;
    case VK_UP:
    if ((DoorData[0] & 8) == 0)
        return; // Can't go up
    if (DoorData[0] & 4)
        doorofs += 3;
    if (DoorData[0] & 2)
        doorofs += 3;
    if (DoorData[0] & 1)
        doorofs += 3;
    break;
    default:
    return;
    }

if ((DoorData[doorofs] == 0x00)
    && (DoorData[doorofs+1] == 0xFF))
    {   // New 3D-room
    Load3DRoom(DoorData[doorofs+2]);
    FormPaint(Sender);
    }
else
    {   // Door leads to 2D-section
    Application->MessageBox("Sorry, door leads to 2D-section, can't go there yet...", "", MB_OK);
    }
}
//---------------------------------------------------------------------------
