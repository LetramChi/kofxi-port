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
#include <cstdlib>
#include <filesystem>
#include <functional>
#include <string>

struct KofxiUpdateInfo {
    std::string version;  // "9.9.2" (sin la v)
    std::string zip_url;  // adjunto KOFXI_<ver>_Windows_x64.zip
    std::string sha_url;  // adjunto SHA256.txt
    std::string page_url; // pagina del release (para descargar a mano)
    std::string appimage_url;    // 0.9.26: adjunto KOFXI_<ver>_Linux_x86_64.AppImage
    std::string sha_linux_url;   // 0.9.26: adjunto SHA256_Linux.txt
    bool installable() const { return !zip_url.empty() && !sha_url.empty(); }
    bool installable_appimage() const { return !appimage_url.empty() && !sha_linux_url.empty(); }
    // Windows: el kit. Linux (0.9.26): solo si el juego corre como AppImage (APPIMAGE la pone su arranque); se
    // reemplaza ese archivo. macOS: solo la pagina (el paquete lo arma otra persona y macOS bloquea apps cambiadas).
#ifdef _WIN32
    bool installable_here() const { return installable(); }
#elif defined(__linux__)
    bool installable_here() const {
        const char* a = std::getenv("APPIMAGE");
        return installable_appimage() && a && *a;
    }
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
// 0.9.26 (Linux): reemplaza el AppImage `target` por `image` si su SHA-256 es `expected_sha`. El nuevo se escribe al lado
// (.new, ejecutable), el actual pasa a <nombre>.old y el nuevo toma su nombre (el acceso directo de Steam sigue
// valiendo). Si algo falla, todo queda como estaba.
bool kofxi_update_apply_appimage(const std::string& image, const std::string& expected_sha,
                                 const std::filesystem::path& target, std::string& error_en);

// 0.9.26: el SHA-256 del archivo cuyo nombre termina en `suffix` (sin distinguir mayusculas) en un SHA256*.txt
// ("<64 hex>  <nombre>" por linea); vacio si no esta.
std::string kofxi_update_sha_for(const std::string& sha_txt, const std::string& suffix);

bool kofxi_update_apply_zip(const std::string& zip_bytes, const std::string& expected_sha,
                            const std::filesystem::path& root, std::string& error_en);

// Al arrancar: mueve a backup/ los *.old que dejo una actualizacion (reemplaza el backup anterior) y borra los *.new.
void kofxi_update_cleanup(const std::filesystem::path& root);

// Abre la pagina del release en el navegador (si la actualizacion automatica no se pudo hacer).
void kofxi_update_open_page(const std::string& url);

// 0.9.28: REPORT A PROBLEM. El procesador y la RAM (para el reporte y startup.log), abrir un issue nuevo en GitHub con
// titulo y texto ya puestos, y abrir una carpeta en el explorador de archivos.
std::string kofxi_cpu_name();
unsigned kofxi_ram_mb();
void kofxi_open_issue_page(const std::string& title, const std::string& body);
void kofxi_open_folder(const std::filesystem::path& folder);
