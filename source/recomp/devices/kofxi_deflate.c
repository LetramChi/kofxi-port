/* Compresion deflate para las repeticiones (fase 11). libchdr compila miniz sin compresor
 * (MINIZ_NO_DEFLATE_APIS); aqui se usa una copia propia con los nombres prefijados (kmz_, ktdefl_,
 * ktinfl_; recomp/third_party/miniz_kofxi), asi no choca con la de libchdr. */
#undef MINIZ_NO_DEFLATE_APIS
#undef MINIZ_NO_INFLATE_APIS
#ifndef MINIZ_NO_ARCHIVE_APIS
#define MINIZ_NO_ARCHIVE_APIS
#endif
#ifndef MINIZ_NO_STDIO
#define MINIZ_NO_STDIO
#endif
#ifndef MINIZ_NO_TIME
#define MINIZ_NO_TIME
#endif
#ifndef MINIZ_NO_ZLIB_COMPATIBLE_NAMES
#define MINIZ_NO_ZLIB_COMPATIBLE_NAMES
#endif
#include "kminiz.c"

#include "kofxi_deflate.h"

/* Deflate crudo (sin cabecera zlib), nivel 1: rapido; la memoria del juego comprime bien igual. */
size_t kofxi_deflate(const void* src, size_t src_len, void* dst, size_t dst_cap) {
    return ktdefl_compress_mem_to_mem(dst, dst_cap, src, src_len, 1);  /* 0: no cupo o fallo */
}

size_t kofxi_deflate_bound(size_t src_len) { return src_len + src_len / 1000 + 4096; }

size_t kofxi_inflate(const void* src, size_t src_len, void* dst, size_t dst_len) {
    const size_t n = ktinfl_decompress_mem_to_mem(dst, dst_len, src, src_len, 0);
    return n == TINFL_DECOMPRESS_MEM_TO_MEM_FAILED ? 0 : n;
}
