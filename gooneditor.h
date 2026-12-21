//---------------------------------------------------------------------------
#ifndef gooneditorH
#define gooneditorH
//---------------------------------------------------------------------------
#include <Classes.hpp>
#include <Controls.hpp>
#include <StdCtrls.hpp>
#include <Forms.hpp>
#include <Dialogs.hpp>
#include <Menus.hpp>
#include <ComCtrls.hpp>
//---------------------------------------------------------------------------
class TMainForm : public TForm
{
__published:	// IDE-managed Components
    TOpenDialog *OpenDialog;
    TMainMenu *MainMenu;
    TMenuItem *File1;
    TMenuItem *Open1;
    TMenuItem *Save1;
    TMenuItem *SaveAs1;
    TMenuItem *Exit1;
    TScrollBar *ScrollBar1;
    void __fastcall Open1Click(TObject *Sender);
    void __fastcall Exit1Click(TObject *Sender);
    void __fastcall File1Click(TObject *Sender);
    void __fastcall FormShow(TObject *Sender);
    void __fastcall FormCreate(TObject *Sender);
    void __fastcall FormDestroy(TObject *Sender);
    void __fastcall ScrollBar1Change(TObject *Sender);
    void __fastcall FormPaint(TObject *Sender);
    
    void __fastcall FormKeyDown(TObject *Sender, WORD &Key,
          TShiftState Shift);
private:	// User declarations
public:		// User declarations
    bool    ROMLoaded;
    char    FileName[256];
    BYTE    ROM[131088];
    BYTE    VRAM[0x2000];
    BYTE    CurrentSel;
    BYTE    CurrentRoom;
    BYTE    *RoomData;
    BYTE    *ItemData;
    BYTE    *DoorData;
    BYTE    *PalData;
    int     FileSize;
    Bitmap256   GoonBmp;
    unsigned long    NumBytes;
    BYTE    NameTable[16][16];
    BYTE    AttribTable[4][4];
    unsigned __int64 BitPatterns[8][256];
    void    *FileHandle;
    void __fastcall RenderNameTable(void);
    void __fastcall Load3DRoomSelection(BYTE sel);
    void __fastcall Load3DRoom(BYTE room);
    void __fastcall Draw3DRoom(void);
    void __fastcall Draw3DMacro(BYTE mac, BYTE x, BYTE y);
    void __fastcall Draw3DItem(void);
    void __fastcall DrawFrame(BYTE x, BYTE y, BYTE frame);
    void __fastcall DrawSprite(BYTE x, BYTE y, BYTE tile, BYTE attribs);
    void __fastcall LoadGFXResource(BYTE res);
    void __fastcall LoadNESPalette(int paladdr, int numcols, int firstcol, Bitmap256 *bmp);
    __fastcall TMainForm(TComponent* Owner);
};
//---------------------------------------------------------------------------
extern PACKAGE TMainForm *MainForm;
//---------------------------------------------------------------------------
#endif
