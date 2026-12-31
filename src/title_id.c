#include <taihen.h>
#include "rows.h"
#include "title_id.h"

/* NIDs as used by devnoname120/livearea-search. */
#define LSDB_LIB            0x6BC25E17
#define NID_GET_TITLE_ID    0x1F569CFC
#define NID_GET_TITLE       0x4141EBCD
#define NID_GET_SHORT_TITLE 0x3B064DF5
#define NID_GET_NAME        0xD02A8B85

typedef const char *(*get_string_t)(const void *app_info);
static get_string_t get_title_id;

static uint32_t lsdb_export(uint32_t nid)
{
    uintptr_t f = 0;
    if (taiGetModuleExportFunc("SceLsdb", LSDB_LIB, nid, &f) < 0)
        return 0;
    return (uint32_t)f;
}

int title_id_init(const uint32_t *getter_stub)
{
    uint32_t used = stub_target(getter_stub) & ~1u;
    static const uint32_t nids[] = { NID_GET_TITLE, NID_GET_SHORT_TITLE, NID_GET_NAME };
    int match = 0;

    for (unsigned i = 0; i < sizeof(nids) / sizeof(nids[0]); i++)
        if (used && (lsdb_export(nids[i]) & ~1u) == used)
            match = 1;

    get_title_id = (get_string_t)lsdb_export(NID_GET_TITLE_ID);
    return (match && get_title_id) ? 0 : -1;
}

uint32_t title_id_get(const void *app_info, uint16_t *dst, uint32_t cap)
{
    return title_id_to_utf16(dst, cap, app_info ? get_title_id(app_info) : 0);
}
