#pragma once
// Actualizacion automatica desde GitHub (9.9.1).
//
// El aviso de version nueva ya leia el ultimo release. Ahora, si el usuario lo pide en el menu
// (F2 > UPDATE, con confirmacion), se descarga el zip del kit desde los adjuntos de ese release,
// se comprueba con el SHA256.txt adjunto al mismo release, y se reemplazan los archivos del programa
// (exe, dll, README, licencias...). Nunca se tocan config/, saves/, replays/, logs/, data/ ni
// overlays/ (si ya existen). Windows no deja escribir sobre un exe en uso pero si renombrarlo: cada
// archivo reemplazado queda como <nombre>.old y en el siguiente arranque pasa a backup/ (9.13; antes se
// borraba). Si algo falla a
// mitad, se deshacen los cambios y el juego sigue como estaba.
#include <cstddef>
#include <filesystem>
#include <functional>
#include <string>

struct KofxiUpdateInfo {
    std::string version;  // "9.9.2" (sin la v)
    std::string zip_url;  // adjunto KOFXI_<ver>_Windows_x64.zip
    std::string sha_url;  // adjunto SHA256.txt
    std::string page_url; // pagina del release (para descargar a mano)
    bool installable() const { return !zip_url.empty() && !sha_url.empty(); }
    // El kit del release es de Windows: en macOS y Linux el menu ofrece solo la pagina (se compila a mano).
#ifdef _WIN32
    bool installable_here() const { return installable(); }
#else
    bool installable_here() const { return false; }
#endif
};

// Lee la respuesta de la API de GitHub (un release, o la lista de releases: se usa el primero).
// Solo acepta adjuntos de https://github.com/LetramChi/kofxi-port/releases/download/.
bool kofxi_update_parse_release(const std::string& json, KofxiUpdateInfo& out);

// Progreso: porcentaje (0-100, -1 si no se sabe) y una linea corta en ingles para el menu.
using KofxiUpdateProgress = std::function<void(int percent, const std::string& line)>;

// Descarga, comprueba e instala en `root` (la carpeta del juego). Bloquea: llamarla en otro hilo.
// error_en: motivo para el menu (ingles); el detalle en castellano va al log.
bool kofxi_update_install(const KofxiUpdateInfo& info, const std::filesystem::path& root,
                          const KofxiUpdateProgress& progress, std::string& error_en);

// Instala desde un zip ya descargado (las pruebas usan esto; kofxi_update_install lo llama).
// expected_sha: SHA-256 del zip en hexadecimal (vacio: no se comprueba, solo pruebas).
bool kofxi_update_apply_zip(const std::string& zip_bytes, const std::string& expected_sha,
                            const std::filesystem::path& root, std::string& error_en);

// Al arrancar: mueve a backup/ los *.old que dejo una actualizacion (reemplaza el backup anterior) y borra los *.new.
void kofxi_update_cleanup(const std::filesystem::path& root);

// Abre la pagina del release en el navegador (si la actualizacion automatica no se pudo hacer).
void kofxi_update_open_page(const std::string& url);
