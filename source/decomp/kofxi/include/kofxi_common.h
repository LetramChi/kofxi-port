/*
 * kofxi_common.h — utilidades compartidas por las unidades de KOF XI
 * (ax3201p01.fmem1.dec). Ver decomp/CONVENTIONS.md.
 */
#ifndef KOFXI_COMMON_H
#define KOFXI_COMMON_H

#include <stdint.h>

#include "hal_common.h"

/*
 * Alias de memoria del SH-4. El original elige el alias a propósito: P2 no
 * pasa por caché, y el arranque lo usa para la pila temporal y para llamar a
 * las rutinas que tocan CCR.
 */
#define SH4_P2_ALIAS_BIT   0xA0000000u

/*
 * Pila y vectores que fija el arranque (ver docs/decomp/kofxi/startup.md).
 */
#define KOFXI_STACK_TEMP_P2   0xAC00F400u  /* pila temporal sin caché */
#define KOFXI_STACK_EARLY     0x8C00F400u  /* pila y VBR del paso 3 */
#define KOFXI_SP_INITIAL_PTR  0x8C1164B4u  /* *este = pila definitiva */

#endif /* KOFXI_COMMON_H */
