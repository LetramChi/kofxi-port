/*
 * startup.h — entry del cartucho y CRT de KOF XI (0x8C010000–0x8C01049B).
 * Nota de análisis: docs/decomp/kofxi/startup.md.
 */
#ifndef KOFXI_STARTUP_H
#define KOFXI_STARTUP_H

#include <stdint.h>

#include "kofxi_common.h"

/* 0x8C010000 | kofxi_start | lifted */
void kofxi_start(void) NORETURN;

/* 0x8C0100E4 | startup_disable_cache | lifted */
void startup_disable_cache(void);

/* 0x8C0100F0 | startup_configure_cache | lifted */
void startup_configure_cache(void);

/* 0x8C010200 | startup_vector_entry | lifted */
void startup_vector_entry(void) NORETURN;

/* 0x8C010268 | crt_entry | lifted */
void crt_entry(void) NORETURN;

/* 0x8C0102A0 | crt_init_sections | lifted */
void crt_init_sections(void);

/* 0x8C0102FA | startup_install_vectors | lifted */
void startup_install_vectors(void);

/* 0x8C010344 | crt_run_init_array_0 | lifted */
void crt_run_init_array_0(void);

/* 0x8C010374 | crt_run_init_arrays | lifted */
void crt_run_init_arrays(void);

/* 0x8C0103A8 | crt_run_fini_array_0 | lifted */
void crt_run_fini_array_0(void);

/* 0x8C0103D8 | crt_run_fini_arrays | lifted */
void crt_run_fini_arrays(void);

/*
 * 0x8C05AA44 — coordinador principal, la última llamada de crt_entry. Todavía
 * no está levantado (docs/decomp/kofxi/README.md lo tiene con confianza A/M
 * por su caller directo). Se declara para que crt_entry conserve la llamada.
 */
void kofxi_main_coordinator(void);

#endif /* KOFXI_STARTUP_H */
