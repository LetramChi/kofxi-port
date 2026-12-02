/*
 * libc.h — hojas de la librería estática enlazada en KOF XI
 * (0x8C0FC000–0x8C0FD000). Ver docs/decomp/kofxi/startup.md.
 *
 * Todas operan sobre memoria del guest, así que las direcciones son
 * `uint32_t` y los accesos pasan por hal_mem.h.
 */
#ifndef KOFXI_LIBC_H
#define KOFXI_LIBC_H

#include <stdint.h>

/* 0x8C0FC4F4 | libc_movmem_words | lifted */
void libc_movmem_words(uint32_t dst, uint32_t src, uint32_t nbytes);

/* 0x8C0FC8A0 | libc_memset | lifted */
uint32_t libc_memset(uint32_t dst, int32_t value, uint32_t len);

/* 0x8C0FC8B8 | libc_rand | lifted */
int32_t libc_rand(void);

/* 0x8C0FC970 | libc_srand | lifted */
void libc_srand(uint32_t seed);

/* 0x8C0FC9A4 | libc_strlen | lifted */
uint32_t libc_strlen(uint32_t str);

/* 0x8C0FC9B4 | libc_strncmp | lifted */
int32_t libc_strncmp(uint32_t lhs, uint32_t rhs, uint32_t len);

/* 0x8C0FC9F4 | libc_strncpy | lifted */
uint32_t libc_strncpy(uint32_t dst, uint32_t src, uint32_t len);

/*
 * 0x8C0FC218/0x8C0FC2CC/0x8C0FC374/0x8C0FC43C — división bit-serial de
 * SH-4 (no hay divisor de 32 bits en hardware). ABI NO estándar y
 * compartida por las cuatro: r0 = divisor, r1 = dividendo. División o
 * módulo por cero escribe 0x0000044E en `g_libc_last_error`
 * (0x8C38DC58) y devuelve 0.
 */

/* 0x8C0FC218 | libc_sdiv | lifted */
int32_t libc_sdiv(int32_t divisor, int32_t dividend);

/* 0x8C0FC2CC | libc_udiv | lifted */
uint32_t libc_udiv(uint32_t divisor, uint32_t dividend);

/* 0x8C0FC374 | libc_smod | lifted */
int32_t libc_smod(int32_t divisor, int32_t dividend);

/* 0x8C0FC43C | libc_umod | lifted */
uint32_t libc_umod(uint32_t divisor, uint32_t dividend);

/* 0x8C0FC658 | libc_movmem_bytes | lifted */
void libc_movmem_bytes(uint32_t len, uint32_t dst, uint32_t src);

/* 0x8C0FC7E0 | libc_memmove | lifted */
uint32_t libc_memmove(uint32_t dst, uint32_t src, uint32_t len);

/*
 * 0x8C03F05C | libc_strncasecmp | lifted
 *
 * Físicamente vive dentro del rango de cart_io (docs/decomp/kofxi/cart_io.md
 * § Lote 1), pero es una hoja de libc: no toca globals ni hardware y tiene
 * callers fuera de cart_io. No es el strcasecmp de POSIX: solo devuelve 0 o
 * -1, nunca el signo de la diferencia.
 */
/* 0x8C03F05C | libc_strncasecmp | lifted */
int32_t libc_strncasecmp(uint32_t s1, uint32_t s2, uint32_t n);

#endif /* KOFXI_LIBC_H */
