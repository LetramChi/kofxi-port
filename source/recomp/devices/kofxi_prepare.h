#pragma once
// Preparacion del juego desde la ROM del usuario, sin Python (fase 10.5).
//
// Hace lo mismo que el antiguo packaging/windows/tools/prepare.py: lee los ocho chips del set de
// Atomiswave (kofxi.zip o una carpeta con los chips), comprueba su SHA-256, los descifra, comprueba el
// SHA-256 del resultado, escribe data/*.dec y config/extracted/kofxi_payload.bin, e importa los
// guardados de Flycast si los encuentra. Nada de esto depende de Windows: la ventana para elegir el
// archivo y el aviso de progreso viven en recomp/windows_ui/portable_win.cpp.
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

struct KofxiChip {
    const char* name;
    std::uint32_t size;
    std::uint32_t offset;     // posicion del chip en el cartucho (la clave depende de la direccion)
    const char* sha256;       // del chip tal como viene en la ROM
    const char* sha256_dec;   // del chip ya descifrado
};

// Los ocho chips de KOF XI (AX3201). Solo nombres, tamanos y huellas: ningun dato del juego.
extern const KofxiChip kKofxiChips[8];

// Faltan los datos preparados (los ocho .dec o el payload) en la carpeta del juego.
bool kofxi_prepare_needed(const std::filesystem::path& root);

// Busca kofxi.zip (o la carpeta con los chips) en roms/ y en la raiz. Vacio si no hay.
std::filesystem::path kofxi_prepare_find_rom(const std::filesystem::path& root);

// Progreso: paso actual, total de pasos y una linea para mostrar.
using KofxiPrepareProgress = std::function<void(int step, int total, const std::string& line)>;

// Prepara desde `source` (kofxi.zip, la carpeta con los chips o el archivo ax3201p01.fmem1) hacia
// `root`. Si algo no cuadra no se escribe ningun .dec: todo va a temporales y se publica al final.
// `log` recibe lineas informativas (guardados importados, etc.). `chips`/`count` existen para las
// pruebas; el juego usa la tabla de arriba.
bool kofxi_prepare(const std::filesystem::path& source, const std::filesystem::path& root,
                   std::string& error, std::vector<std::string>* log = nullptr,
                   const KofxiPrepareProgress& progress = {},
                   const KofxiChip* chips = kKofxiChips, std::size_t count = 8);

// SHA-256 en hexadecimal (expuesto para las pruebas).
std::string kofxi_sha256_hex(const std::uint8_t* data, std::size_t size);
