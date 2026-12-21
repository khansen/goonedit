#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstring>
#include <initializer_list>

#define __fastcall
#define __int64 long long
using BYTE = unsigned char;
using WORD = std::uint16_t;
using DWORD = std::uint32_t;
struct TObject {};
enum TShiftState { noShift };
enum { VK_RIGHT, VK_LEFT, VK_DOWN, VK_UP, MB_OK };
struct App {
    int messages = 0;
    void MessageBox(const char *, const char *, int) { ++messages; }
} app;
App *Application = &app;

struct TMainForm {
    BYTE ROM[131088]{}, VRAM[0x2000]{};
    BYTE NameTable[16][16]{}, AttribTable[4][4]{};
    unsigned __int64 BitPatterns[8][256]{}, pixels[128 * 128 / 8]{};
    struct Bitmap { void *bmptr; } GoonBmp{pixels};
    bool ROMLoaded = false;
    BYTE *DoorData = nullptr;
    int room = -1, paints = 0;
    void Load3DRoom(BYTE id) { room = id; }
    void FormPaint(TObject *) { ++paints; }

    void LoadGFXResource(BYTE);
    void Draw3DMacro(BYTE, BYTE, BYTE);
    void RenderNameTable();
    void initPatterns();
    void FormKeyDown(TObject *, WORD &, TShiftState);
};

#include "../build/methods.inc"

void testChunks() {
    TMainForm form;
    auto put = [&](int at, std::initializer_list<BYTE> bytes) {
        std::copy(bytes.begin(), bytes.end(), form.ROM + at);
    };
    // Resource 3 has two chunks in different banks, one ending at the last VRAM byte.
    put(0x1C2BD + 6, {0x34, 0x12});
    put(0x11244, {1, 0x20, 0x80, 2, 0x40, 0xC0, 0xFF});
    put(0x4030, {0x10, 0x01, 3, 0x42, 0x83, 0x10, 0xff, 0x12, 0xff});
    put(0x8050, {0x1f, 0xfe, 2, 7, 0xff});
    std::memset(form.VRAM, 0xcc, sizeof(form.VRAM));
    form.LoadGFXResource(3);
    const BYTE expected[] = {0, 0x42, 0x42, 0x42, 0x10, 0xff, 0x12, 0};
    assert(std::memcmp(form.VRAM + 0x1000, expected, sizeof(expected)) == 0);
    assert(form.VRAM[0x1ffe] == 7 && form.VRAM[0x1fff] == 7);

    // Stop before a run crosses the end of VRAM. The previous chunk is intact.
    put(0x8050, {0x1f, 0xfe, 3, 7, 0xff});
    form.LoadGFXResource(3);
    assert(form.VRAM[0x1ffe] == 0 && form.VRAM[0x1001] == 0x42);
    put(0x11244, {0xff});
    form.LoadGFXResource(3);
    for (BYTE value : form.VRAM) assert(value == 0);
}

void testTiles() {
    TMainForm form;
    form.initPatterns();
    form.ROM[0x6fb1 + 5] = 0xe4; // Four quadrants use palettes 0, 1, 2 and 3.
    for (int i = 0; i < 16; ++i) form.ROM[0x7068 + 5 * 16 + i] = 1 + i;
    form.Draw3DMacro(5, 2, 1);
    assert(form.NameTable[4][8] == 1 && form.NameTable[7][11] == 16);
    assert(form.NameTable[4][7] == 0 && form.AttribTable[1][2] == 0xe4);
    form.VRAM[0x1010] = 0x90;
    form.VRAM[0x1018] = 0x50;
    form.RenderNameTable();
    const auto *p = reinterpret_cast<const BYTE *>(form.pixels) + 32 * 128 + 64;
    const BYTE row[] = {1, 2, 0, 3, 0, 0, 0, 0};
    assert(std::memcmp(p, row, 8) == 0);
    assert(p[16] == 4 && p[16 * 128] == 8 && p[16 * 128 + 16] == 12);
}

void testDoors() {
    TMainForm form;
    auto key = [&](WORD code) { form.FormKeyDown(nullptr, code, noShift); };
    key(VK_RIGHT);
    assert(form.room == -1);
    // No left door, so the down entry immediately follows the right entry.
    BYTE doors[] = {0x0d, 0, 0xff, 9, 0, 0xff, 12, 1, 0, 4};
    form.ROMLoaded = true;
    form.DoorData = doors;
    key(VK_LEFT);
    assert(form.paints == 0);
    key(VK_RIGHT);
    assert(form.room == 9);
    key(VK_DOWN);
    assert(form.room == 12);
    key(VK_UP);
    assert(app.messages == 1 && form.room == 12 && form.paints == 2);
}

int main() {
    testChunks();
    testTiles();
    testDoors();
}
