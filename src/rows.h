/* Pure logic, no Vita calls, so it can be tested on a PC. */
#ifndef ROWS_H
#define ROWS_H
#include <stdint.h>

#define ROW_NAME      0      /* builder case 0 is the Name row */
#define ROW_TITLE_ID  0xF0   /* ours; Sony's row types are 0..10 */
#define ROWS_MAX      16

/* Copies src into dst with ROW_TITLE_ID placed after Name (else at the end).
 * Returns the new count, or 0 if the list is not what we expect. */
uint32_t rows_add_title_id(uint8_t *dst, const uint8_t *src, uint32_t n);

/* Reads the target of an ARM "movw ip; movt ip; bx ip" import stub, else 0. */
uint32_t stub_target(const uint32_t *stub);

/* Title ID to UTF-16. Returns its length, or 0 if missing or malformed. */
uint32_t title_id_to_utf16(uint16_t *dst, uint32_t cap, const char *src);

#endif
