// Flash AMD de la BIOS AW: maquina de comandos, sectores, proteccion, estado de sondeo, persistencia
// y su integracion en el bus (parche 0003: MMIO sobre la ventana de la BIOS).
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <random>
#include <stdexcept>
#include <string>

#include "aw_flash.h"
#include "doctest.h"
#include "dream/runtime/system.h"

using kofxi::AmdFlash;
using kofxi::AwFlashDevice;

namespace {
void unlock(AmdFlash& f) {
    f.write8(0x555, 0xAA);
    f.write8(0x2AA, 0x55);
}
void program(AmdFlash& f, std::uint32_t a, std::uint8_t v) {
    unlock(f);
    f.write8(0x555, 0xA0);
    f.write8(a, v);
    for (int i = 0; i < 200 && f.busy(); ++i) (void)f.read8(a);
}
void sector_erase(AmdFlash& f, std::uint32_t a) {
    unlock(f);
    f.write8(0x555, 0x80);
    f.write8(0x555, 0xAA);
    f.write8(0x2AA, 0x55);
    f.write8(a, 0x30);
    for (int i = 0; i < 200 && f.busy(); ++i) (void)f.read8(a);
}
std::string tmp_path(const char* name) {
    struct TemporaryDirectory {
        std::filesystem::path path;
        TemporaryDirectory() {
            std::random_device random;
            for (unsigned attempt = 0; attempt < 100; ++attempt) {
                auto candidate = std::filesystem::temp_directory_path() /
                    ("kofxi-awflash-" + std::to_string(random()));
                if (std::filesystem::create_directory(candidate)) {
                    path = std::move(candidate);
                    return;
                }
            }
            throw std::runtime_error("cannot create flash test directory");
        }
        ~TemporaryDirectory() {
            std::error_code ignored;
            std::filesystem::remove_all(path, ignored);
        }
    };
    static const TemporaryDirectory directory;
    return (directory.path / name).string();
}
}  // namespace

TEST_CASE("awflash: parte borrada y programar solo baja bits") {
    AmdFlash f;
    CHECK(f.read8(0x10) == 0xFF);
    program(f, 0x10, 0xA5);
    CHECK(f.read8(0x10) == 0xA5);
    program(f, 0x10, 0x0F);  // AND con lo que habia
    CHECK(f.read8(0x10) == 0x05);
    CHECK(f.stats.programs == 2);
    CHECK(f.read8(0x11) == 0xFF);
}

TEST_CASE("awflash: borrado de sector respeta los limites 64K/32K/8K/16K") {
    struct Case { std::uint32_t addr, start, len; } cases[] = {
        {0x00000, 0x00000, 0x10000}, {0x0FFFF, 0x00000, 0x10000}, {0x10000, 0x10000, 0x8000},
        {0x17FFF, 0x10000, 0x8000}, {0x18000, 0x18000, 0x2000}, {0x1C000, 0x1C000, 0x4000},
        {0x1FFFF, 0x1C000, 0x4000},
    };
    for (const auto& c : cases) {
        AmdFlash f;
        for (std::uint32_t a = 0; a < AmdFlash::kSize; ++a) f.data()[a] = 0x00;
        sector_erase(f, c.addr);
        for (std::uint32_t a = 0; a < AmdFlash::kSize; ++a) {
            const bool inside = a >= c.start && a < c.start + c.len;
            REQUIRE(f.data()[a] == (inside ? 0xFF : 0x00));
        }
    }
}

TEST_CASE("awflash: SA3 (0x1A000) esta protegido contra programar y borrar") {
    AmdFlash f;
    f.data()[0x1A000] = 0x11;
    program(f, 0x1A000, 0x00);
    CHECK(f.data()[0x1A000] == 0x11);
    sector_erase(f, 0x1A123);
    CHECK(f.data()[0x1A000] == 0x11);
    CHECK(f.stats.protected_ops == 2);
    CHECK(f.state() == AmdFlash::State::Read);
}

TEST_CASE("awflash: SA3 abarca exactamente 0x1A000..0x1BFFF") {
    AmdFlash f;
    program(f, 0x19FFF, 0x00);
    program(f, 0x1C000, 0x00);
    CHECK(f.data()[0x19FFF] == 0x00);
    CHECK(f.data()[0x1C000] == 0x00);
    program(f, 0x1A000, 0x00);
    program(f, 0x1B000, 0x00);
    program(f, 0x1BFFF, 0x00);
    CHECK(f.data()[0x1A000] == 0xFF);
    CHECK(f.data()[0x1B000] == 0xFF);
    CHECK(f.data()[0x1BFFF] == 0xFF);
    CHECK(f.stats.protected_ops == 3);
}

TEST_CASE("awflash: la secuencia exige direcciones y datos exactos") {
    AmdFlash f;
    f.data()[0x100] = 0x00;
    // AA en direccion incorrecta: se ignora, no entra en la secuencia
    f.write8(0x123, 0xAA);
    CHECK(f.state() == AmdFlash::State::Read);
    // segundo ciclo incorrecto: aborta
    f.write8(0x555, 0xAA);
    CHECK(f.state() == AmdFlash::State::Unlock1);
    f.write8(0x2AB, 0x55);
    CHECK(f.state() == AmdFlash::State::Read);
    CHECK(f.stats.bad_sequences == 1);
    // comando erroneo tras el desbloqueo
    unlock(f);
    f.write8(0x555, 0x77);
    CHECK(f.state() == AmdFlash::State::Read);
    // un 0x30 suelto no borra nada
    f.write8(0x100, 0x30);
    CHECK(f.data()[0x100] == 0x00);
    // borrado a medias (falta el segundo desbloqueo) no borra
    unlock(f);
    f.write8(0x555, 0x80);
    f.write8(0x555, 0xAA);
    f.write8(0x100, 0x30);
    CHECK(f.data()[0x100] == 0x00);
}

TEST_CASE("awflash: reset F0 aborta la secuencia y devuelve al modo lectura") {
    AmdFlash f;
    f.data()[0x100] = 0x00;
    unlock(f);
    f.write8(0x555, 0x80);
    f.write8(0x555, 0xAA);
    f.write8(0x2AA, 0x55);
    f.write8(0x123, 0xF0);
    CHECK(f.state() == AmdFlash::State::Read);
    f.write8(0x100, 0x30);
    CHECK(f.data()[0x100] == 0x00);
    CHECK(f.stats.resets == 1);
}

TEST_CASE("awflash: borrado de chip conserva SA3") {
    AmdFlash f;
    for (std::uint32_t a = 0; a < AmdFlash::kSize; ++a) f.data()[a] = 0x00;
    unlock(f);
    f.write8(0x555, 0x80);
    f.write8(0x555, 0xAA);
    f.write8(0x2AA, 0x55);
    f.write8(0x555, 0x10);
    while (f.busy()) (void)f.read8(0);
    CHECK(f.data()[0] == 0xFF);
    CHECK(f.data()[0x19FFF] == 0xFF);
    CHECK(f.data()[0x1A000] == 0x00);
    CHECK(f.data()[0x1BFFF] == 0x00);
    CHECK(f.data()[0x1C000] == 0xFF);
    CHECK(f.stats.chip_erases == 1);
}

TEST_CASE("awflash: autoselect da fabricante/dispositivo/proteccion y persiste hasta F0") {
    AmdFlash f;
    unlock(f);
    f.write8(0x555, 0x90);
    CHECK(f.read8(0x00000) == AmdFlash::kManufacturer);
    CHECK(f.read8(0x00001) == AmdFlash::kDeviceId);
    CHECK(f.read8(0x1A002) == 1);  // SA3 protegido
    CHECK(f.read8(0x00002) == 0);
    CHECK(f.read8(0x00000) == AmdFlash::kManufacturer);  // sigue en autoselect
    f.write8(0x000, 0xF0);
    CHECK(f.read8(0x00000) == 0xFF);  // datos otra vez
}

TEST_CASE("awflash: sondeo durante el programa: DQ7 complemento, DQ6 alterna, luego dato") {
    AmdFlash f(3);
    unlock(f);
    f.write8(0x555, 0xA0);
    f.write8(0x40, 0x3C);  // bit7 = 0 -> DQ7 = 1 mientras trabaja
    CHECK(f.busy());
    const std::uint8_t r1 = f.read8(0x40), r2 = f.read8(0x40), r3 = f.read8(0x40);
    CHECK((r1 & 0x80) == 0x80);
    CHECK((r1 & 0x40) != (r2 & 0x40));
    CHECK((r2 & 0x40) != (r3 & 0x40));
    CHECK((r1 & 0x20) == 0);
    CHECK(f.read8(0x40) == 0x3C);  // ya termino
    CHECK_FALSE(f.busy());
    // dato con bit7 = 1 -> DQ7 = 0
    unlock(f);
    f.write8(0x555, 0xA0);
    f.write8(0x41, 0xC3);
    CHECK((f.read8(0x41) & 0x80) == 0);
}

TEST_CASE("awflash: sondeo durante el borrado: DQ7 = 0, DQ6 alterna, termina en 0xFF") {
    AmdFlash f(3);
    f.data()[0x10000] = 0x00;
    unlock(f);
    f.write8(0x555, 0x80);
    f.write8(0x555, 0xAA);
    f.write8(0x2AA, 0x55);
    f.write8(0x10000, 0x30);
    std::uint8_t last = 0xFF;
    int reads = 0;
    while (true) {
        const std::uint8_t v = f.read8(0x10000);
        ++reads;
        if (v == 0xFF) break;
        REQUIRE(reads < 20);
        CHECK((v & 0x80) == 0);
        CHECK((v & 0x08) == 0x08);  // DQ3: temporizador de borrado vencido
        CHECK((v & 0x20) == 0);     // DQ5: sin timeout
        if (reads > 1) CHECK((v & 0x40) != (last & 0x40));
        last = v;
    }
    CHECK(reads == 4);  // 3 lecturas de estado + la del dato
    CHECK(f.stats.sector_erases == 1);
}

TEST_CASE("awflash: un comando que llega con la operacion pendiente la termina antes") {
    AmdFlash f(100);
    f.data()[0x10000] = 0x00;
    unlock(f);
    f.write8(0x555, 0x80);
    f.write8(0x555, 0xAA);
    f.write8(0x2AA, 0x55);
    f.write8(0x10000, 0x30);
    CHECK(f.busy());
    program(f, 0x20, 0x55);  // sin sondear el borrado
    CHECK(f.data()[0x10000] == 0xFF);
    CHECK(f.read8(0x20) == 0x55);
}

TEST_CASE("awflash: persistencia a archivo (round trip, tamano erroneo, borrado sincrono)") {
    const std::string p = tmp_path("awflash_test.bin");
    std::remove(p.c_str());
    {
        AmdFlash f;
        f.set_path(p);
        CHECK_FALSE(f.load());  // no existe
        program(f, 0x123, 0x42);
        sector_erase(f, 0x1C000);  // el borrado vuelca a disco
        program(f, 0x124, 0x43);
    }  // el destructor vuelca lo pendiente
    {
        AmdFlash g;
        g.set_path(p);
        REQUIRE(g.load());
        CHECK(g.read8(0x123) == 0x42);
        CHECK(g.read8(0x124) == 0x43);
        CHECK(g.read8(0x125) == 0xFF);
    }
    {  // archivo de otro tamano: se rechaza y no se toca el contenido
        std::FILE* f = std::fopen(p.c_str(), "wb");
        std::fputs("corto", f);
        std::fclose(f);
        AmdFlash g;
        g.set_path(p);
        g.data()[5] = 0x77;
        CHECK_FALSE(g.load());
        CHECK(g.data()[5] == 0x77);
    }
    std::remove(p.c_str());
}

TEST_CASE("awflash: flush sin cambios no reescribe el archivo") {
    const std::string p = tmp_path("awflash_test3.bin");
    std::remove(p.c_str());
    AmdFlash f;
    f.set_path(p);
    f.flush();
    CHECK(f.stats.flushes == 0);
    program(f, 0x40, 0x00);
    f.flush();
    CHECK(f.stats.flushes == 1);
    f.flush();
    CHECK(f.stats.flushes == 1);
    AmdFlash g;
    g.set_path(p);
    REQUIRE(g.load());
    g.flush();  // recien cargado: nada pendiente
    CHECK(g.stats.flushes == 0);
    std::remove(p.c_str());
}

TEST_CASE("awflash: el borrado se persiste sin esperar al destructor") {
    const std::string p = tmp_path("awflash_test2.bin");
    std::remove(p.c_str());
    AmdFlash f;
    f.set_path(p);
    program(f, 0x30, 0x00);
    sector_erase(f, 0x100);  // SA0: pone 0xFF en 0x30 y vuelca
    AmdFlash g;
    g.set_path(p);
    REQUIRE(g.load());
    CHECK(g.read8(0x30) == 0xFF);
    std::remove(p.c_str());
}

TEST_CASE("awflash: en el bus, la ventana 0xA0000000 llega al chip (borrar + sondear + leer)") {
    dream::System sys;
    AmdFlash chip;
    AwFlashDevice dev(chip);
    sys.memory.map_mmio(AwFlashDevice::kBase, AwFlashDevice::kEnd, &dev);
    auto& m = sys.memory;
    // el mismo trafico que el juego (0x8C0FBC5E): AA/55/80/AA/55/30 y sondeo hasta 0xFF
    m.write8(0xA0000555u, 0xAA);
    m.write8(0xA00002AAu, 0x55);
    m.write8(0xA0000555u, 0xA0);
    m.write8(0xA0010010u, 0x12);
    int n = 0;
    while (m.read8(0xA0010010u) != 0x12 && n < 20) ++n;
    CHECK(n == 3);
    m.write8(0xA0000555u, 0xAA);
    m.write8(0xA00002AAu, 0x55);
    m.write8(0xA0000555u, 0x80);
    m.write8(0xA0000555u, 0xAA);
    m.write8(0xA00002AAu, 0x55);
    m.write8(0xA0010000u, 0x30);
    n = 0;
    while (m.read8(0xA0010010u) != 0xFF && n < 20) ++n;
    CHECK(n == 3);
    // lecturas anchas se componen; escrituras anchas se ignoran
    chip.data()[0x200] = 0x11;
    chip.data()[0x201] = 0x22;
    chip.data()[0x202] = 0x33;
    chip.data()[0x203] = 0x44;
    CHECK(m.read32(0xA0000200u) == 0x44332211u);
    CHECK(m.read16(0xA0000200u) == 0x2211u);
    m.write32(0xA0000200u, 0);
    CHECK(chip.stats.wide_writes == 1);
    CHECK(chip.data()[0x200] == 0x11);
    // fuera de la ventana (0x20000..) sigue siendo la ROM de bytes planos
    m.write8(0xA0020000u, 0x99);
    CHECK(m.read8(0xA0020000u) == 0x99);
    CHECK(chip.stats.wide_writes == 1);
}
