/* PC tests. Optional argument: SceShell_text.bin, to check offsets against it. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/rows.h"

int main(int argc, char **argv)
{
    uint8_t out[ROWS_MAX];
    const uint8_t in[] = { 0, 4, 5 }, noname[] = { 4, 5 }, bad[] = { 0, 99 };
    assert(rows_add_title_id(out, in, 3) == 4 && !memcmp(out, "\0\xF0\4\5", 4));
    assert(rows_add_title_id(out, noname, 2) == 3 && !memcmp(out, "\4\5\xF0", 3));
    assert(!rows_add_title_id(out, bad, 2) && !rows_add_title_id(out, in, 0));
    assert(!rows_add_title_id(out, in, ROWS_MAX) && !rows_add_title_id(out, NULL, 3));

    uint16_t w[32];
    assert(title_id_to_utf16(w, 32, "PCSE00491") == 9 && w[0] == 'P' && w[9] == 0);
    assert(!title_id_to_utf16(w, 32, NULL) && !title_id_to_utf16(w, 32, ""));
    assert(!title_id_to_utf16(w, 4, "PCSB00185") && !title_id_to_utf16(w, 32, "A B"));

    if (argc > 1) {
        static uint8_t text[0x600000];
        FILE *f = fopen(argv[1], "rb");
        assert(f && fread(text, 1, sizeof(text), f) > 0x45B238);
        fclose(f);
        uint32_t stub[4];
        memcpy(stub, text + 0x459D58, 16);
        printf("name getter at dump time: %08X\n", stub_target(stub));
        assert(stub_target(stub));
        const struct { uint32_t off; uint16_t h0, h1; } code[] = {
            { 0x0E005C, 0xE92D, 0x4FF0 }, { 0x0E0406, 0xE92D, 0x4DF0 },
            { 0x0DB96C, 0xB510, 0x1C04 }, { 0x0DB984, 0xE92D, 0x4FF0 } };
        for (int i = 0; i < 4; i++) {
            uint16_t h[2];
            memcpy(h, text + code[i].off, 4);
            printf("+%06X: %04X %04X\n", code[i].off, h[0], h[1]);
            assert(h[0] == code[i].h0 && h[1] == code[i].h1);
        }
    }
    puts("all tests passed");
    return 0;
}
