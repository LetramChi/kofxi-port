/*
 * dbgmenu.c — menú de debug de desarrollo de KOF XI.
 *
 * Nota de análisis: docs/research/kofxi_debug_menu.md.
 */

#include "dbgmenu.h"

#include "hal_mem.h"

/*
 * Pool de pares (puntero a entrada, puntero al nombre) que consume
 * dbgmenu_init_labels. Son literales de la imagen, así que se leen de la
 * memoria del guest en vez de duplicarlos acá: si algún día se parchea la
 * imagen, el C sigue el cambio igual que el original.
 *
 * El pool NO es contiguo: hay dos tramos con un hueco de 0xE0 bytes.
 */
#define DBGMENU_POOL_A_FIRST  0x8C05D170u
#define DBGMENU_POOL_A_LAST   0x8C05D238u   /* inclusive, paso 8 */
#define DBGMENU_POOL_B_FIRST  0x8C05D324u
#define DBGMENU_POOL_B_LAST   0x8C05D444u   /* inclusive, paso 8 */

static void dbgmenu_install_range(uint32_t first_pair, uint32_t last_pair)
{
    uint32_t pair;

    for (pair = first_pair; pair <= last_pair; pair += 8u) {
        uint32_t entry = hal_mem_read32(pair);
        uint32_t name = hal_mem_read32(pair + 4u);

        hal_mem_write32(entry + DBGMENU_ENTRY_OFF_NAME, name);
    }
}

/* 0x8C05D0D0 | dbgmenu_init_labels | lifted
 *
 * Instala el puntero al nombre en el campo +0x8 de las 63 entradas del menú
 * de debug. Es el único constructor de la tabla de init 1 del CRT
 * (`*0x8C132800 = 0x8C05D0D0`), así que corre una vez en el arranque.
 *
 * El original son 63 tríos desenrollados
 * `mov.l <A>,r3 ; mov.l <B>,r2 ; mov.l r2,@(0x8,r3)`, o sea `*(A+8) = B`.
 * Acá se recorre el pool con dos bucles en vez de desenrollar: el orden de
 * escritura es el mismo y no hay solape entre destinos, así que el efecto
 * observable es idéntico. Se documenta como desviación consciente.
 */
void dbgmenu_init_labels(void)
{
    dbgmenu_install_range(DBGMENU_POOL_A_FIRST, DBGMENU_POOL_A_LAST);
    dbgmenu_install_range(DBGMENU_POOL_B_FIRST, DBGMENU_POOL_B_LAST);
}
