/*
 * GameID+: adds a "Title ID" row to the LiveArea information screen.
 * Offsets were read from a firmware 3.65 SceShell (module NID 0x5549BF1F).
 * On anything else the plugin does nothing.
 */
#include <psp2/io/fcntl.h>
#include <psp2/kernel/clib.h>
#include <psp2/kernel/modulemgr.h>
#include <psp2/kernel/threadmgr.h>
#include <taihen.h>
#include "rows.h"
#include "title_id.h"

#define SHELL_NID_365    0x5549BF1F

/* SceShell code offsets (3.65) */
#define OFF_LIST_CTOR    0x0E005C   /* chooses the row list for the app type */
#define OFF_BUILD_ROW    0x0E0406   /* creates the widget for one row */
#define OFF_ROW_NEW      0x0DB96C   /* row widget constructor */
#define OFF_ROW_SET      0x0DB984   /* row widget: set label and value */
#define OFF_NAME_STUB    0x459D58   /* import: app name getter (ARM) */
#define OFF_NEW_STUB     0x45B228   /* import: PAF operator new (ARM) */
#define ROW_SIZE         0x2D0

/* Fields of the list object */
#define LIST_APP_INFO    0x18
#define LIST_COUNT       0x20
#define LIST_TYPES       0x24
/* Fields of the "build this row" argument */
#define ITEM_INDEX       0x08
#define ITEM_PARENT      0x0C

#define LIB_PAF_TOPLEVEL 0x4D9A9DD0
#define NID_GET_TEXT     0x19CEFDA7
#define LIB_AVCONFIG     0x79E0F03F
#define NID_AV_REGISTER  0xFB5E3E74

#define LABEL_HASH       0x7D1D7A6Eu   /* private text ID for our label */
#define FIELD(p, off, type) (*(type *)((char *)(p) + (off)))

typedef struct { const uint16_t *data; uint32_t length; } paf_wstring;

static const uint16_t label[] = u"Title ID";

static tai_hook_ref_t av_ref, text_ref, ctor_ref, build_ref;
static SceUID av_hook = -1, text_hook = -1, ctor_hook = -1, build_hook = -1;
static SceUID worker = -1, ready = -1;
static volatile int stopping;
static SceUID shell_modid;
static uint32_t text_base;

/* One line per start-up step, so a failure can be reported. */
static void status(const char *what, uint32_t value)
{
    char line[96];
    int n = sceClibSnprintf(line, sizeof(line), "%s %08X\n", what, (unsigned)value);
    SceUID fd = sceIoOpen("ux0:data/gameidplus.log",
                          SCE_O_WRONLY | SCE_O_CREAT | SCE_O_APPEND, 0666);
    if (fd >= 0) {
        sceIoWrite(fd, line, n);
        sceIoClose(fd);
    }
}

static void *get_text_patched(void *plugin, void *id)
{
    if (id && FIELD(id, 12, uint32_t) == LABEL_HASH)
        return (void *)label;
    return TAI_CONTINUE(void *, text_ref, plugin, id);
}

static void *list_ctor_patched(void *self, void *a1, void *a2, void *a3,
                               void *a4, void *a5, void *a6, void *a7, void *a8)
{
    void *ret = TAI_CONTINUE(void *, ctor_ref, self, a1, a2, a3, a4, a5, a6, a7, a8);

    /* The screen keeps a pointer to the list, so it must outlive this call. */
    static uint8_t lists[4][ROWS_MAX];
    static unsigned next;
    uint8_t *mine = lists[next++ % 4];

    uint32_t n = rows_add_title_id(mine, FIELD(self, LIST_TYPES, const uint8_t *),
                                   FIELD(self, LIST_COUNT, uint32_t));
    if (n) {
        FIELD(self, LIST_TYPES, uint8_t *) = mine;
        FIELD(self, LIST_COUNT, uint32_t) = n;
    }
    return ret;
}

static void *title_id_row(void *self, void *item)
{
    void *(*alloc)(uint32_t) = (void *)(text_base + OFF_NEW_STUB);
    void *(*row_new)(void *, void *, int) = (void *)((text_base + OFF_ROW_NEW) | 1);
    void (*row_set)(void *, uint32_t, const paf_wstring *) =
        (void *)((text_base + OFF_ROW_SET) | 1);

    void *mem = alloc(ROW_SIZE);
    if (!mem)
        return NULL;
    void *row = row_new(mem, FIELD(item, ITEM_PARENT, void *), 0);
    if (!row)
        return NULL;

    /* The row copies the string. An empty one is shown as "-" by SceShell. */
    uint16_t id[32];
    paf_wstring value = { id, title_id_get(FIELD(self, LIST_APP_INFO, void *), id, 32) };
    row_set(row, LABEL_HASH, &value);
    return row;
}

static void *build_row_patched(void *self, void *info, void *item)
{
    const uint8_t *types = FIELD(self, LIST_TYPES, const uint8_t *);
    uint32_t i = FIELD(item, ITEM_INDEX, uint32_t);

    if (types && i < FIELD(self, LIST_COUNT, uint32_t) && types[i] == ROW_TITLE_ID)
        return title_id_row(self, item);
    return TAI_CONTINUE(void *, build_ref, self, info, item);
}

static int av_register_patched(int a0, int a1, int a2, int a3)
{
    sceKernelSignalSema(ready, 1);
    return TAI_CONTINUE(int, av_ref, a0, a1, a2, a3);
}

static int code_matches(uint32_t off, uint16_t h0, uint16_t h1)
{
    const uint16_t *p = (const uint16_t *)(text_base + off);
    return p[0] == h0 && p[1] == h1;
}

static void install(void)
{
    if (!code_matches(OFF_LIST_CTOR, 0xE92D, 0x4FF0) ||
        !code_matches(OFF_BUILD_ROW, 0xE92D, 0x4DF0) ||
        !code_matches(OFF_ROW_NEW, 0xB510, 0x1C04) ||
        !code_matches(OFF_ROW_SET, 0xE92D, 0x4FF0)) {
        status("abort: unexpected code", 0);
        return;
    }
    if (title_id_init((const uint32_t *)(text_base + OFF_NAME_STUB)) < 0) {
        status("abort: app database check failed, name getter",
               stub_target((const uint32_t *)(text_base + OFF_NAME_STUB)));
        return;
    }

    /* Order matters: the row must be buildable before it is ever listed. */
    text_hook = taiHookFunctionImport(&text_ref, "SceShell", LIB_PAF_TOPLEVEL,
                                      NID_GET_TEXT, get_text_patched);
    status("label hook", text_hook);
    if (text_hook < 0)
        return;
    build_hook = taiHookFunctionOffset(&build_ref, shell_modid, 0, OFF_BUILD_ROW,
                                       1, build_row_patched);
    status("row hook", build_hook);
    if (build_hook < 0)
        return;
    ctor_hook = taiHookFunctionOffset(&ctor_ref, shell_modid, 0, OFF_LIST_CTOR,
                                      1, list_ctor_patched);
    status("list hook", ctor_hook);
}

static int worker_main(SceSize args, void *argp)
{
    (void)args;
    (void)argp;
    sceKernelWaitSema(ready, 1, NULL);
    if (!stopping)
        install();
    return 0;
}

int _start(SceSize args, const void *argp) __attribute__((weak, alias("module_start")));

int module_start(SceSize args, const void *argp)
{
    (void)args;
    (void)argp;

    tai_module_info_t tai = { .size = sizeof(tai) };
    if (taiGetModuleInfo("SceShell", &tai) < 0)
        return SCE_KERNEL_START_NO_RESIDENT;
    if (tai.module_nid != SHELL_NID_365) {
        status("abort: unsupported SceShell", tai.module_nid);
        return SCE_KERNEL_START_NO_RESIDENT;
    }

    SceKernelModuleInfo info = { .size = sizeof(info) };
    if (sceKernelGetModuleInfo(tai.modid, &info) < 0)
        return SCE_KERNEL_START_NO_RESIDENT;
    shell_modid = tai.modid;
    text_base = (uint32_t)info.segments[0].vaddr;

    ready = sceKernelCreateSema("gameidplus_ready", 0, 0, 1, NULL);
    worker = sceKernelCreateThread("gameidplus_install", worker_main, 0x10000100,
                                   0x2000, 0, 0, NULL);
    if (ready < 0 || worker < 0) {
        if (ready >= 0) sceKernelDeleteSema(ready);
        if (worker >= 0) sceKernelDeleteThread(worker);
        return SCE_KERNEL_START_NO_RESIDENT;
    }
    sceKernelStartThread(worker, 0, NULL);

    av_hook = taiHookFunctionImport(&av_ref, "SceShell", LIB_AVCONFIG,
                                    NID_AV_REGISTER, av_register_patched);
    status("start, ready-signal hook", av_hook);
    return SCE_KERNEL_START_SUCCESS;
}

int module_stop(SceSize args, const void *argp)
{
    (void)args;
    (void)argp;
    stopping = 1;
    if (av_hook >= 0) taiHookRelease(av_hook, av_ref);
    sceKernelSignalSema(ready, 1);
    sceKernelWaitThreadEnd(worker, NULL, NULL);
    sceKernelDeleteThread(worker);
    sceKernelDeleteSema(ready);
    if (ctor_hook >= 0) taiHookRelease(ctor_hook, ctor_ref);
    if (build_hook >= 0) taiHookRelease(build_hook, build_ref);
    if (text_hook >= 0) taiHookRelease(text_hook, text_ref);
    return SCE_KERNEL_STOP_SUCCESS;
}
