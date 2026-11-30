#pragma once
/* Compresion para las repeticiones (fase 11). Ver kofxi_deflate.c. */
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif
size_t kofxi_deflate_bound(size_t src_len);
/* Devuelve los bytes escritos en dst, o 0 si fallo. */
size_t kofxi_deflate(const void* src, size_t src_len, void* dst, size_t dst_cap);
/* dst_len es el tamano original exacto. Devuelve los bytes escritos, o 0 si fallo. */
size_t kofxi_inflate(const void* src, size_t src_len, void* dst, size_t dst_len);
#ifdef __cplusplus
}
#endif
