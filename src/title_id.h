#ifndef TITLE_ID_H
#define TITLE_ID_H
#include <stdint.h>

/* Finds SceLsdb's title ID getter, and checks that the app record the
 * information screen holds is an SceLsdb one. getter_stub is SceShell's own
 * import stub for the getter its Name row uses. Returns 0 on success. */
int title_id_init(const uint32_t *getter_stub);

/* app_info is the screen's SceLsdbAppInfo pointer. Returns the length. */
uint32_t title_id_get(const void *app_info, uint16_t *dst, uint32_t cap);

#endif
