/*
 * bios_common.h — utilidades compartidas por todas las unidades de la BIOS
 * Atomiswave (bios0.ic23). Ver decomp/CONVENTIONS.md.
 */
#ifndef BIOS_COMMON_H
#define BIOS_COMMON_H

/*
 * NORETURN vive en hal_common.h desde que kofxi empezó a usar la misma HAL.
 * Se sigue exponiendo desde aquí para no tocar las unidades de la BIOS ya
 * verificadas, que lo incluyen por este header.
 */
#include "hal_common.h"

#endif /* BIOS_COMMON_H */
