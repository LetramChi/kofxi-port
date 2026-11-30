/* libc.c — hojas de la librería estática de KOF XI. */

#include "libc.h"

#include "hal_mem.h"

#define LIBC_RNG_STATE_ADDR 0x8C1327ECu

/*
 * Global de error/estado compartido por las rutinas de división y de FPU
 * (ver docs/decomp/kofxi/libc.md). En Ghidra aparece como
 * `g_dwLibcLastError` (el linter exige prefijo húngaro); el nombre
 * canónico según CONVENTIONS.md es `g_libc_last_error`.
 */
#define LIBC_LAST_ERROR_ADDR   0x8C38DC58u
#define LIBC_ERR_DIV_BY_ZERO   0x0000044Eu

static void libc_set_last_error(uint32_t code)
{
    hal_mem_write32(LIBC_LAST_ERROR_ADDR, code);
}

/* 0x8C0FC8A0 | libc_memset | lifted
 *
 * ABI original: r4 = dst, r5 = value, r6 = len, retorna r0 = dst.
 *
 * Un `mov.b` por byte: no hay optimización por palabras y se conserva tal
 * cual. La guarda de entrada es `cmp/hs r6,r3` con r3 = 0, así que len == 0
 * no escribe nada.
 */
uint32_t libc_memset(uint32_t dst, int32_t value, uint32_t len)
{
    uint32_t addr = dst;
    uint32_t written = 0u;

    /* 0x8C0FC8A4–0x8C0FC8A6: la comparación es sin signo (cmp/hs). */
    if (written >= len) {
        return dst;
    }

    do {
        written++;
        hal_mem_write8(addr, (uint8_t)((uint32_t)value & 0xFFu));
        addr++;
    } while (written < len);

    return dst;
}

/* 0x8C0FC8B8 | libc_rand | lifted
 *
 * El estado vive en una palabra de memoria del guest. La multiplicación y la
 * suma son unsigned de 32 bits, así que el overflow define el wrap al estado
 * bajo de 32 bits antes de calcular el valor devuelto.
 */
int32_t libc_rand(void)
{
    uint32_t state = hal_mem_read32(LIBC_RNG_STATE_ADDR);

    state = state * 0x41C64E6Du + 0x00003039u;
    hal_mem_write32(LIBC_RNG_STATE_ADDR, state);
    return (int32_t)((state >> 16) & 0x7FFFu);
}

/* 0x8C0FC970 | libc_srand | lifted
 *
 * La rutina original solo almacena la semilla; no lee el estado anterior.
 */
void libc_srand(uint32_t seed)
{
    hal_mem_write32(LIBC_RNG_STATE_ADDR, seed);
}

/* 0x8C0FC4F4 | libc_movmem_words | lifted
 *
 * Helper de copia de bloque generado por el compilador (familia
 * __movmem/__movstr de SH), con ABI NO ESTÁNDAR: r1 = dst, r2 = src,
 * r0 = nbytes. El original es una escalera desenrollada (0x8C0FC510–
 * 0x8C0FC552) a la que se entra por la tabla de saltos de 0x8C0FC554, así que
 * `nbytes` tiene que ser múltiplo de 4 y como máximo 0x24 (10 entradas).
 *
 * La escalera copia con offsets DESCENDENTES: para nbytes = 0x20 escribe
 * dst+0x1C, 0x18, 0x14, 0x10, 0x0C, 0x08, 0x04 y por último dst+0x00.
 *
 * Además está SEGMENTADA (software pipelining): alterna r0/r3 y lee una
 * palabra por adelantado, así que antes de escribir dst+k ya leyó src+k y
 * src+(k-4). La primera lectura va en el delay slot del `jmp`. Se conserva
 * ese entrelazado porque es observable si dst y src se solapan: con
 * dst == src - 4, el original lee el valor viejo donde una copia ingenua
 * leería el que acaba de escribir.
 *
 * Precondiciones del original (no las comprueba, las garantiza el
 * compilador porque el tamaño es constante): nbytes múltiplo de 4 y
 * <= 0x24. Fuera de rango salta por una entrada inexistente de la tabla.
 *
 * Diferencia consciente con el original en nbytes == 0: la entrada 0 de la
 * tabla apunta directo al `rts`, pero el delay slot ya calculó r0 = -4 y lee
 * src-4 igual, descartando el valor. No se replica esa lectura perdida
 * porque en un host podría caer fuera del mapa; el único caller usa 0x20.
 */
void libc_movmem_words(uint32_t dst, uint32_t src, uint32_t nbytes)
{
    uint32_t offset;
    uint32_t ahead;

    if (nbytes < 4u) {
        return;
    }

    offset = nbytes - 4u;
    ahead = hal_mem_read32(src + offset);

    while (offset >= 4u) {
        uint32_t next = hal_mem_read32(src + offset - 4u);

        hal_mem_write32(dst + offset, ahead);
        ahead = next;
        offset -= 4u;
    }

    hal_mem_write32(dst, ahead);
}

/* 0x8C0FC9A4 | libc_strlen | lifted
 *
 * Cuenta los bytes de la cadena guest hasta el primer NUL. La dirección es
 * siempre un uint32_t y cada byte pasa por la HAL, igual que en el original.
 */
uint32_t libc_strlen(uint32_t str)
{
    uint32_t length = 0u;

    while (hal_mem_read8(str + length) != 0u) {
        length++;
    }

    return length;
}

/* 0x8C0FC9B4 | libc_strncmp | lifted
 *
 * Compara como bytes sin signo. El original devuelve la diferencia del
 * último par comparado, termina ante un desacuerdo o ante un NUL de lhs
 * después de un par igual, y no accede a memoria cuando len == 0.
 *
 * El ASM vuelve a leer lhs para comprobar el NUL de cada par igual y, al
 * salir, vuelve a leer ambos bytes para calcular la resta. Esas lecturas son
 * observables a través de la HAL y se conservan aunque parezcan redundantes.
 */
int32_t libc_strncmp(uint32_t lhs, uint32_t rhs, uint32_t len)
{
    uint32_t i = 0u;
    uint8_t lhs_byte;
    uint8_t rhs_byte;

    if (len == 0u) {
        return 0;
    }

    do {
        rhs_byte = hal_mem_read8(rhs + i);
        lhs_byte = hal_mem_read8(lhs + i);
        i++;

        if (lhs_byte != rhs_byte) {
            break;
        }
        if (hal_mem_read8(lhs + i - 1u) == 0u) {
            break;
        }
    } while (i < len);

    rhs_byte = hal_mem_read8(rhs + i - 1u);
    lhs_byte = hal_mem_read8(lhs + i - 1u);
    return (int32_t)lhs_byte - (int32_t)rhs_byte;
}

/* 0x8C0FC9F4 | libc_strncpy | lifted
 *
 * Copia como máximo len bytes desde la cadena guest y, después de copiar su
 * NUL, rellena con ceros hasta completar len. El ASM hace un peek para
 * comprobar el NUL y vuelve a leer cada byte no NUL antes de escribirlo; el
 * NUL se lee una vez y el padding no vuelve a leer la fuente. Devuelve dst.
 */
uint32_t libc_strncpy(uint32_t dst, uint32_t src, uint32_t len)
{
    uint32_t i;

    for (i = 0u; i < len; i++) {
        uint8_t peek = hal_mem_read8(src + i);

        if (peek == 0u) {
            hal_mem_write8(dst + i, 0u);
            i++;
            while (i < len) {
                hal_mem_write8(dst + i, 0u);
                i++;
            }
            return dst;
        }

        {
            uint8_t byte = hal_mem_read8(src + i);

            hal_mem_write8(dst + i, byte);
        }
    }

    return dst;
}

/* 0x8C0FC218 | libc_sdiv | lifted
 *
 * Equivalente a `__sdivsi3` de libgcc para SH (sin el prólogo de copia de
 * argumentos). ABI NO estándar: r0 = divisor, r1 = dividendo, retorna en
 * r0. División truncada hacia cero (semántica de `/` en C99 para tipos
 * con signo).
 *
 * División por cero: el original no dispara trampa; escribe
 * 0x0000044E en g_libc_last_error y devuelve 0.
 *
 * INT_MIN / -1: el ASM no tiene caso especial (algoritmo puramente
 * bit-serial de 32 bits), así que el resultado matemático 2^31 hace
 * wraparound de complemento a dos a INT_MIN. `INT32_MIN / -1` con
 * operador `/` con signo es UB en C, así que la división se hace
 * calculando magnitud y signo por separado en `uint32_t` (incluida la
 * negación de INT_MIN, que en unsigned da exactamente 0x80000000 = su
 * propia magnitud) y sólo se vuelve a interpretar como con signo al
 * final. Eso reproduce el wraparound sin pasar por UB.
 */
int32_t libc_sdiv(int32_t divisor, int32_t dividend)
{
    uint32_t abs_dividend;
    uint32_t abs_divisor;
    uint32_t uquot;
    int negative;

    if (divisor == 0) {
        libc_set_last_error(LIBC_ERR_DIV_BY_ZERO);
        return 0;
    }

    negative = (dividend < 0) != (divisor < 0);
    abs_dividend = (dividend < 0) ? (0u - (uint32_t)dividend)
                                   : (uint32_t)dividend;
    abs_divisor = (divisor < 0) ? (0u - (uint32_t)divisor)
                                 : (uint32_t)divisor;
    uquot = abs_dividend / abs_divisor;

    return (int32_t)(negative ? (0u - uquot) : uquot);
}

/* 0x8C0FC2CC | libc_udiv | lifted
 *
 * Igual estructura que libc_sdiv con `div0u` (sin signo que extraer) y sin
 * el paso `addc` final. ABI NO estándar: r0 = divisor, r1 = dividendo.
 *
 * División por cero: mismo patrón, mismo valor de error, devuelve 0.
 */
uint32_t libc_udiv(uint32_t divisor, uint32_t dividend)
{
    if (divisor == 0u) {
        libc_set_last_error(LIBC_ERR_DIV_BY_ZERO);
        return 0u;
    }

    return dividend / divisor;
}

/* 0x8C0FC374 | libc_smod | lifted
 *
 * Comparte el prólogo bit-serial de libc_sdiv pero, en vez del cierre de
 * cociente estándar, corrige el signo del resto para que coincida con el
 * signo del dividendo (semántica de `%` en C99 con división truncada
 * hacia cero). ABI NO estándar: r0 = divisor, r1 = dividendo, resto en r0.
 *
 * TODO(quotient): el decompilado de Ghidra reconstruye también el
 * cociente completo en el registro alto de un retorno de 64 bits
 * (subproducto inevitable del algoritmo bit-serial), pero de 5 call sites
 * inspeccionados (de ~168 totales) ninguno lee ese valor. Se levanta sólo
 * el resto; si aparece un caller que sí use el cociente, revisar esta
 * función y docs/decomp/kofxi/libc.md.
 *
 * División/módulo por cero: mismo valor de error que las divisiones
 * puras, devuelve 0 (el original deja en r1 la dirección del global, no
 * un cociente válido; no se expone porque no hay contrato confirmado).
 *
 * INT_MIN % -1: sin caso especial en el ASM; se hace la aritmética de
 * magnitud en uint32_t por la misma razón que en libc_sdiv (evitar UB de
 * `INT32_MIN / -1` implícito al calcular el resto), y da 0 por
 * wraparound normal.
 */
int32_t libc_smod(int32_t divisor, int32_t dividend)
{
    uint32_t abs_dividend;
    uint32_t abs_divisor;
    uint32_t urem;

    if (divisor == 0) {
        libc_set_last_error(LIBC_ERR_DIV_BY_ZERO);
        return 0;
    }

    abs_dividend = (dividend < 0) ? (0u - (uint32_t)dividend)
                                   : (uint32_t)dividend;
    abs_divisor = (divisor < 0) ? (0u - (uint32_t)divisor)
                                 : (uint32_t)divisor;
    urem = abs_dividend % abs_divisor;

    return (int32_t)((dividend < 0) ? (0u - urem) : urem);
}

/* 0x8C0FC43C | libc_umod | lifted
 *
 * Comparte el prólogo bit-serial de libc_udiv; tras el último `div1`
 * corrige sumando el divisor si la resta de prueba se pasó de rango
 * (patrón estándar de `__udivmodsi4`). Sin signo que corregir, el
 * resultado es directamente el resto sin signo. ABI NO estándar:
 * r0 = divisor, r1 = dividendo, resto en r0.
 *
 * TODO(quotient): mismo punto abierto que libc_smod — ver ese comentario.
 *
 * División/módulo por cero: mismo patrón, devuelve 0.
 */
uint32_t libc_umod(uint32_t divisor, uint32_t dividend)
{
    if (divisor == 0u) {
        libc_set_last_error(LIBC_ERR_DIV_BY_ZERO);
        return 0u;
    }

    return dividend % divisor;
}

/* 0x8C0FC658 | libc_movmem_bytes | lifted
 *
 * Hermano de libc_movmem_words para longitudes que no son múltiplo de 4.
 * ABI NO estándar: r0 = len (bytes), r1 = dst, r2 = src; sin retorno útil.
 *
 * El ASM está desenrollado ×4 con un chequeo de límite (`cmp/hi r2,r4`,
 * r4 = src+len) después de CADA byte, no sólo cada grupo de 4: puede
 * cortar a mitad de un grupo cuando len no es múltiplo de 4. El puntero
 * dst sólo avanza +4 al cerrar un grupo completo, pero como la salida
 * anticipada implica que no hay más escrituras, el efecto neto sobre la
 * dirección de destino de cada byte i es siempre dst+i (mismo álgebra que
 * un memcpy hacia adelante de un byte por iteración) y se levanta así.
 */
void libc_movmem_bytes(uint32_t len, uint32_t dst, uint32_t src)
{
    uint32_t i;

    for (i = 0u; i < len; i++) {
        uint8_t byte = hal_mem_read8(src + i);

        hal_mem_write8(dst + i, byte);
    }
}

/* 0x8C0FC7E0 | libc_memmove | lifted
 *
 * ABI estándar SH: r4 = dst, r5 = src, r6 = len, retorna r0 = dst.
 * memmove real: dst == src o len == 0 devuelve sin tocar memoria.
 *
 * Dirección de copia por comparación SIN signo (`cmp/hs`) de dst contra
 * src: si dst >= src copia de atrás hacia adelante (para no pisar src
 * antes de leerlo cuando se solapan); si no, de adelante hacia atrás.
 *
 * En cada dirección clasifica la alineación combinada de (dst|src|len) y
 * elige granularidad byte/halfword/word, igual que el patrón estándar de
 * un memmove de libc de host. El ASM siempre hace lectura-luego-escritura
 * de cada elemento en el orden de recorrido (creciente hacia adelante,
 * decreciente hacia atrás); ese orden se conserva porque es observable a
 * través de la HAL en regiones solapadas.
 */
uint32_t libc_memmove(uint32_t dst, uint32_t src, uint32_t len)
{
    uint32_t combined;
    uint32_t i;

    if (dst == src || len == 0u) {
        return dst;
    }

    combined = dst | src | len;

    if (dst >= src) {
        /* Copia hacia atrás: del último elemento al primero. */
        if ((combined & 1u) != 0u) {
            for (i = len; i > 0u; i--) {
                uint8_t v = hal_mem_read8(src + i - 1u);

                hal_mem_write8(dst + i - 1u, v);
            }
        } else if ((combined & 3u) != 0u) {
            uint32_t count = len >> 1;

            for (i = count; i > 0u; i--) {
                uint32_t off = (i - 1u) * 2u;
                uint16_t v = hal_mem_read16(src + off);

                hal_mem_write16(dst + off, v);
            }
        } else {
            uint32_t count = len >> 2;

            for (i = count; i > 0u; i--) {
                uint32_t off = (i - 1u) * 4u;
                uint32_t v = hal_mem_read32(src + off);

                hal_mem_write32(dst + off, v);
            }
        }
    } else {
        /* Copia hacia adelante: del primer elemento al último. */
        if ((combined & 1u) != 0u) {
            for (i = 0u; i < len; i++) {
                uint8_t v = hal_mem_read8(src + i);

                hal_mem_write8(dst + i, v);
            }
        } else if ((combined & 3u) != 0u) {
            uint32_t count = len >> 1;

            for (i = 0u; i < count; i++) {
                uint32_t off = i * 2u;
                uint16_t v = hal_mem_read16(src + off);

                hal_mem_write16(dst + off, v);
            }
        } else {
            uint32_t count = len >> 2;

            for (i = 0u; i < count; i++) {
                uint32_t off = i * 4u;
                uint32_t v = hal_mem_read32(src + off);

                hal_mem_write32(dst + off, v);
            }
        }
    }

    return dst;
}

/* 0x8C03F05C | libc_strncasecmp | lifted
 *
 * Físicamente vive en el rango de cart_io (ver docs/decomp/kofxi/cart_io.md
 * § Lote 1) pero es una hoja genérica de libc: no toca globals ni hardware.
 *
 * Compara hasta n bytes de s1/s2 pasando a-z a A-Z antes de comparar. Si
 * alguno de los dos bytes de un par es 0, la comparación de ESE par se hace
 * SIN pasar a mayúsculas: ambos 0 -> iguales, sigue (y si n se agota antes
 * de encontrar una diferencia real devuelve 0 igual); si uno es 0 y el otro
 * no -> difieren, devuelve -1 inmediatamente. Si se agotan los n bytes sin
 * encontrar una diferencia, devuelve 0.
 *
 * NO ES POSIX: nunca devuelve el signo de la diferencia como el strncasecmp
 * estándar, solo 0 o -1. No es un bug, es un contrato más pobre a propósito
 * (a sus callers les basta "igual / distinto"); el nombre se lo pusimos
 * nosotros por parecido, no viene del original. No se "arregla": los callers
 * podrían depender de que el valor sea exactamente -1.
 *
 * (Deliberadamente sin el marcador de bug del original que define
 * CONVENTIONS.md: ese se reserva para defectos reales, para que siga siendo
 * grepeable con ese significado.)
 */
int32_t libc_strncasecmp(uint32_t s1, uint32_t s2, uint32_t n)
{
    uint32_t i = 0u;
    uint32_t remaining = n;

    /*
     * Es un do-while, NO un for. El ASM pone i=0 en 0x8C03F064 y cae directo
     * al cuerpo (LAB_8c03f068) sin comprobar n; el contador se decrementa y
     * se comprueba con `cmp/pl` recién al final de cada vuelta (0x8C03F0E8).
     *
     * Consecuencia observable con n == 0: el original igual lee s1[0] y s2[0],
     * y devuelve -1 si difieren. Un `for (i = 0; i < n; i++)` no ejecutaría el
     * cuerpo ni una vez y devolvería 0 sin tocar memoria. Se replica el
     * original, no se "arregla".
     *
     * `cmp/pl` es comparación CON SIGNO contra 0, de ahí el cast: un n con el
     * bit 31 puesto sale del bucle tras una sola vuelta.
     */
    do {
        uint8_t a = hal_mem_read8(s1 + i);
        uint8_t b = hal_mem_read8(s2 + i);

        if (a == 0u || b == 0u) {
            return (a == b) ? 0 : -1;
        }

        if (a >= (uint8_t)'a' && a <= (uint8_t)'z') {
            a = (uint8_t)(a - 0x20u);
        }
        if (b >= (uint8_t)'a' && b <= (uint8_t)'z') {
            b = (uint8_t)(b - 0x20u);
        }

        if (a != b) {
            return -1;
        }

        i++;
        remaining--;
    } while ((int32_t)remaining > 0);

    return 0;
}
