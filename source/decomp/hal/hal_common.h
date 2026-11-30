/*
 * hal_common.h — utilidades de compilador compartidas por toda la HAL y por
 * los dos targets (bios y kofxi). Ver decomp/CONVENTIONS.md.
 *
 * Solo macros de compilador: nada específico de Atomiswave ni de un target.
 */
#ifndef HAL_COMMON_H
#define HAL_COMMON_H

/*
 * NORETURN — el código SH-4 original encadena bloques con jmp/bra puro, sin
 * rts; en C cada unidad termina en un tail call a la siguiente y nunca
 * vuelve. Marcarlas noreturn deja que el compilador (y el lector) sepan que
 * no hay `return` real, igual que el original.
 */
#if defined(_MSC_VER)
#define NORETURN __declspec(noreturn)
#elif defined(__GNUC__) || defined(__clang__)
#define NORETURN __attribute__((noreturn))
#else
#define NORETURN
#endif

#endif /* HAL_COMMON_H */
