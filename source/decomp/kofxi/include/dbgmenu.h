/*
 * dbgmenu.h — menú de debug de desarrollo de KOF XI.
 *
 * Nota de análisis: docs/research/kofxi_debug_menu.md.
 */
#ifndef KOFXI_DBGMENU_H
#define KOFXI_DBGMENU_H

#include <stdint.h>

/*
 * Entrada del menú, 16 bytes. El array vive en 0x8C126DF8 con paso 0x10.
 * Los offsets se conservan porque el original indexa por dirección.
 */
#define DBGMENU_ENTRY_SIZE        0x10u
#define DBGMENU_ENTRY_OFF_VALUE   0x00u  /* 0 = apagada, 1 = encendida */
#define DBGMENU_ENTRY_OFF_BIT     0x04u  /* potencia de dos; cicla por grupos */
#define DBGMENU_ENTRY_OFF_NAME    0x08u  /* lo instala dbgmenu_init_labels */
#define DBGMENU_ENTRY_OFF_UNK_C   0x0Cu  /* -1 en toda la imagen */

#define DBGMENU_ENTRIES_BASE      0x8C126DF8u
#define DBGMENU_NAMES_BASE        0x8C10FF50u

/* 0x8C05D0D0 | dbgmenu_init_labels | lifted */
void dbgmenu_init_labels(void);

#endif /* KOFXI_DBGMENU_H */
