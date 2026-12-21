// Actualizacion automatica desde GitHub (9.9.1). Ver kofxi_update.h.
#include "kofxi_update.h"

#include "kofxi_http.h"
#include "kofxi_prepare.h"  // kofxi_sha256_hex
#include "miniz.h"          // tinfl_decompress_mem_to_mem (libchdr)

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <system_error>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#include <shellapi.h>
#else
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#endif
#ifdef __APPLE__
#include <sys/sysctl.h>
#endif

namespace fs = std::filesystem;

namespace {

constexpr const char* kAssetPrefix = "https://github.com/LetramChi/kofxi-port/releases/download/";
constexpr const char* kPagePrefix = "https://github.com/LetramChi/kofxi-port/releases/";
constexpr std::size_t kMaxZip = 64u << 20;  // el kit pesa ~5 MB

std::string lower(std::string s) {
    for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

// Valor de texto de "key": "..." a partir de `from` (sin escapes: las URL y versiones no los llevan).
std::string json_str(const std::string& j, const char* key, std::size_t from, std::size_t until,
                     std::size_t* at_out = nullptr) {
    const std::string k = std::string("\"") + key + "\"";
    const auto at = j.find(k, from);
    if (at == std::string::npos || at >= until) return {};
    const auto colon = j.find(':', at + k.size());
    const auto q1 = colon == std::string::npos ? colon : j.find('"', colon + 1);
    const auto q2 = q1 == std::string::npos ? q1 : j.find('"', q1 + 1);
    if (q2 == std::string::npos || q2 >= until) return {};
    if (at_out) *at_out = q2;
    return j.substr(q1 + 1, q2 - q1 - 1);
}

std::uint16_t rd16(const std::uint8_t* p) { return static_cast<std::uint16_t>(p[0] | (p[1] << 8)); }
std::uint32_t rd32(const std::uint8_t* p) {
    return std::uint32_t(p[0]) | (std::uint32_t(p[1]) << 8) | (std::uint32_t(p[2]) << 16) | (std::uint32_t(p[3]) << 24);
}

struct Entry {
    std::string path;  // relativa a la carpeta del kit, con '/'
    std::uint16_t method = 0;
    std::uint32_t csize = 0, usize = 0, local = 0;
};

// Lee el directorio central del zip (en memoria). La carpeta de primer nivel del kit
// (KOFXI_x_Windows_x64/) se quita de las rutas.
bool zip_entries(const std::string& z, std::vector<Entry>& out, std::string& why) {
    const auto* d = reinterpret_cast<const std::uint8_t*>(z.data());
    const std::size_t n = z.size();
    if (n < 22) { why = "zip demasiado corto"; return false; }
    std::size_t eocd = std::string::npos;
    for (std::size_t i = n - 22 + 1; i-- > (n > 65557 ? n - 65557 : 0);)
        if (rd32(d + i) == 0x06054b50u) { eocd = i; break; }
    if (eocd == std::string::npos) { why = "no es un zip"; return false; }
    const std::uint16_t count = rd16(d + eocd + 10);
    const std::uint32_t cd_size = rd32(d + eocd + 12), cd_off = rd32(d + eocd + 16);
    if (std::size_t(cd_off) + cd_size > n) { why = "zip danado"; return false; }
    std::size_t p = cd_off;
    std::string top;
    for (unsigned i = 0; i < count; ++i) {
        if (p + 46 > n || rd32(d + p) != 0x02014b50u) { why = "zip danado"; return false; }
        Entry e;
        e.method = rd16(d + p + 10);
        e.csize = rd32(d + p + 20);
        e.usize = rd32(d + p + 24);
        const std::uint16_t ln = rd16(d + p + 28), lm = rd16(d + p + 30), lk = rd16(d + p + 32);
        e.local = rd32(d + p + 42);
        if (p + 46 + ln > n) { why = "zip danado"; return false; }
        std::string name(reinterpret_cast<const char*>(d + p + 46), ln);
        std::replace(name.begin(), name.end(), '\\', '/');
        p += 46u + ln + lm + lk;
        const auto slash = name.find('/');
        if (slash == std::string::npos) continue;  // archivos sueltos fuera de la carpeta del kit
        if (top.empty()) top = name.substr(0, slash);
        if (name.compare(0, slash, top) != 0) continue;
        e.path = name.substr(slash + 1);
        if (e.path.empty() || e.path.back() == '/') continue;  // carpetas
        if (e.path.find("..") != std::string::npos || e.path[0] == '/' || e.path.find(':') != std::string::npos) {
            why = "ruta no valida en el zip: " + e.path;
            return false;
        }
        out.push_back(std::move(e));
    }
    if (out.empty()) { why = "zip sin archivos"; return false; }
    return true;
}

bool zip_read(const std::string& z, const Entry& e, std::vector<std::uint8_t>& out, std::string& why) {
    const auto* d = reinterpret_cast<const std::uint8_t*>(z.data());
    if (std::size_t(e.local) + 30 > z.size() || rd32(d + e.local) != 0x04034b50u) { why = "zip danado (" + e.path + ")"; return false; }
    const std::size_t data = std::size_t(e.local) + 30 + rd16(d + e.local + 26) + rd16(d + e.local + 28);
    if (data + e.csize > z.size()) { why = "zip incompleto (" + e.path + ")"; return false; }
    if (e.method == 0) {
        out.assign(d + data, d + data + e.csize);
    } else if (e.method == 8) {
        out.assign(e.usize, 0);
        const std::size_t got = tinfl_decompress_mem_to_mem(out.data(), out.size(), d + data, e.csize, 0);
        if (got != e.usize) { why = "no se pudo descomprimir " + e.path; return false; }
    } else {
        why = "compresion no soportada en " + e.path;
        return false;
    }
    if (out.size() != e.usize) { why = "tamano inesperado en " + e.path; return false; }
    return true;
}

// Que se reemplaza: programa, librerias, textos del kit. Lo del usuario nunca (config, partidas,
// repeticiones, logs, datos del juego); overlays solo si no existe.
enum class Policy { Replace, OnlyIfMissing, Skip };
Policy policy_for(const std::string& rel) {
    const std::string l = lower(rel);
    for (const char* dir : {"config/", "saves/", "saves_red/", "replays/", "logs/", "data/", "roms/", "backup/"})
        if (l.rfind(dir, 0) == 0) return Policy::Skip;
    if (l.rfind("overlays/", 0) == 0) return Policy::OnlyIfMissing;
    return Policy::Replace;
}

bool read_all(const fs::path& p, std::vector<std::uint8_t>& out) {
    std::ifstream f(p, std::ios::binary);
    if (!f) return false;
    out.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
    return true;
}

bool write_all(const fs::path& p, const std::vector<std::uint8_t>& data) {
    std::ofstream f(p, std::ios::binary | std::ios::trunc);
    f.write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
    f.close();
    return static_cast<bool>(f);
}

bool rename_over(const fs::path& from, const fs::path& to) {
#ifdef _WIN32
    return MoveFileExW(from.c_str(), to.c_str(), MOVEFILE_REPLACE_EXISTING) != 0;
#else
    std::error_code ec;
    fs::rename(from, to, ec);
    return !ec;
#endif
}

fs::path with_suffix(const fs::path& p, const char* suffix) {
    fs::path q = p;
    q += suffix;
    return q;
}

}  // namespace

bool kofxi_update_parse_release(const std::string& json, KofxiUpdateInfo& out) {
    out = KofxiUpdateInfo{};
    std::size_t tag_end = 0;
    std::string tag = json_str(json, "tag_name", 0, json.size(), &tag_end);
    if (tag.empty()) return false;
    // Lista de releases: lo que pertenece al primero termina donde empieza el segundo.
    std::size_t until = json.find("\"tag_name\"", tag_end);
    if (until == std::string::npos) until = json.size();
    out.version = (tag[0] == 'v' || tag[0] == 'V') ? tag.substr(1) : tag;
    // Adjuntos: "browser_download_url" dentro del primer release.
    std::size_t at = 0, pos = 0;
    while (true) {
        const std::string url = json_str(json, "browser_download_url", pos, until, &at);
        if (url.empty()) break;
        pos = at;
        if (url.rfind(kAssetPrefix, 0) != 0) continue;
        const std::string file = lower(url.substr(url.find_last_of('/') + 1));
        if (file.size() > 16 && file.compare(file.size() - 16, 16, "_windows_x64.zip") == 0) out.zip_url = url;
        else if (file == "sha256.txt") out.sha_url = url;
        else if (file.size() > 22 && file.compare(file.size() - 22, 22, "_linux_x86_64.appimage") == 0) out.appimage_url = url;
        else if (file == "sha256_linux.txt") out.sha_linux_url = url;
    }
    // Pagina del release (html_url del release, no la de un adjunto).
    std::size_t h = 0;
    for (std::size_t from = 0;;) {
        const std::string u = json_str(json, "html_url", from, until, &h);
        if (u.empty()) break;
        from = h;
        if (u.rfind(kPagePrefix, 0) == 0 && u.find("/releases/tag/") != std::string::npos) {
            out.page_url = u;
            break;
        }
    }
    if (out.page_url.empty()) out.page_url = "https://github.com/LetramChi/kofxi-port/releases/latest";
    return true;
}

bool kofxi_update_apply_zip(const std::string& zip, const std::string& expected_sha, const fs::path& root,
                            std::string& error_en) {
    if (!expected_sha.empty()) {
        const std::string got = kofxi_sha256_hex(reinterpret_cast<const std::uint8_t*>(zip.data()), zip.size());
        if (lower(got) != lower(expected_sha)) {
            std::fprintf(stderr, "actualizacion: el SHA-256 no coincide (%s, se esperaba %s)\n", got.c_str(),
                         expected_sha.c_str());
            error_en = "THE DOWNLOAD IS DAMAGED (SHA-256 DOES NOT MATCH)";
            return false;
        }
    }
    std::vector<Entry> entries;
    std::string why;
    if (!zip_entries(zip, entries, why)) {
        std::fprintf(stderr, "actualizacion: %s\n", why.c_str());
        error_en = "THE DOWNLOADED ZIP IS NOT VALID";
        return false;
    }
    bool has_exe = false;
    // 9.13: el programa se llama KOFXI.exe; hasta 0.9.14 el kit traia tambien kofxi_boot.exe (la misma copia).
    auto is_exe = [](const std::string& name) { return name == "kofxi.exe" || name == "kofxi_boot.exe"; };
    for (const auto& e : entries) has_exe |= is_exe(lower(e.path));
    if (!has_exe) {
        std::fprintf(stderr, "actualizacion: el zip no trae KOFXI.exe\n");
        error_en = "THE DOWNLOADED ZIP HAS NO KOFXI.EXE";
        return false;
    }
    // 1) Todo a *.new (nada cambia todavia). 2) Cambiar uno por uno; si algo falla, deshacer.
    struct Swap { fs::path target, fresh, old; bool existed = false, done = false; };
    std::vector<Swap> swaps;
    std::error_code ec;
    auto undo_new = [&] {
        for (auto& s : swaps) fs::remove(s.fresh, ec);
    };
    for (const auto& e : entries) {
        const Policy pol = policy_for(e.path);
        if (pol == Policy::Skip) continue;
        const fs::path target = root / fs::path(e.path);  // rutas ASCII del kit
        const bool exists = fs::exists(target, ec);
        if (pol == Policy::OnlyIfMissing && exists) continue;
        std::vector<std::uint8_t> data;
        if (!zip_read(zip, e, data, why)) {
            std::fprintf(stderr, "actualizacion: %s\n", why.c_str());
            undo_new();
            error_en = "THE DOWNLOADED ZIP IS DAMAGED";
            return false;
        }
        if (exists) {
            std::vector<std::uint8_t> cur;
            if (read_all(target, cur) && cur == data) continue;  // igual: no se toca
        }
        fs::create_directories(target.parent_path(), ec);
        Swap s{target, with_suffix(target, ".new"), with_suffix(target, ".old"), exists, false};
        if (!write_all(s.fresh, data)) {
            std::fprintf(stderr, "actualizacion: no se pudo escribir %s\n", s.fresh.string().c_str());
            undo_new();
            error_en = "COULD NOT WRITE IN THE GAME FOLDER (CHECK PERMISSIONS OR ANTIVIRUS)";
            return false;
        }
        swaps.push_back(std::move(s));
    }
    // El exe al final: si algo falla antes, el juego actual queda intacto.
    std::stable_partition(swaps.begin(), swaps.end(),
                          [&](const Swap& s) { return !is_exe(lower(s.target.filename().string())); });
    for (auto& s : swaps) {
        const bool moved_old = !s.existed || rename_over(s.target, s.old);
        if (!moved_old || !rename_over(s.fresh, s.target)) {
            if (moved_old && s.existed) rename_over(s.old, s.target);
            std::fprintf(stderr, "actualizacion: no se pudo reemplazar %s; se deshace\n", s.target.string().c_str());
            for (auto& u : swaps) {
                if (!u.done) continue;
                if (u.existed) rename_over(u.old, u.target);
                else fs::remove(u.target, ec);
            }
            undo_new();
            error_en = "COULD NOT REPLACE THE GAME FILES (AN ANTIVIRUS MAY BE BLOCKING IT)";
            return false;
        }
        s.done = true;
        std::fprintf(stderr, "actualizacion: %s\n", s.target.filename().string().c_str());
    }
    std::fprintf(stderr, "actualizacion: %zu archivos reemplazados\n", swaps.size());
    return true;
}

std::string kofxi_update_sha_for(const std::string& sha_txt, const std::string& suffix) {
    const std::string want = lower(suffix);
    std::size_t a = 0;
    while (a < sha_txt.size()) {
        std::size_t b = sha_txt.find('\n', a);
        if (b == std::string::npos) b = sha_txt.size();
        std::string line = sha_txt.substr(a, b - a);
        a = b + 1;
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
        if (line.size() < 66) continue;
        const std::string hash = line.substr(0, 64);
        if (!std::all_of(hash.begin(), hash.end(), [](char c) { return std::isxdigit(static_cast<unsigned char>(c)) != 0; }))
            continue;
        const std::string name = lower(line);
        if (name.size() >= want.size() && name.compare(name.size() - want.size(), want.size(), want) == 0) return lower(hash);
    }
    return {};
}

bool kofxi_update_apply_appimage(const std::string& image, const std::string& expected_sha, const fs::path& target,
                                 std::string& error_en) {
    const std::string got = kofxi_sha256_hex(reinterpret_cast<const std::uint8_t*>(image.data()), image.size());
    if (lower(got) != lower(expected_sha)) {
        std::fprintf(stderr, "actualizacion: el SHA-256 del AppImage no coincide (%s, se esperaba %s)\n", got.c_str(),
                     expected_sha.c_str());
        error_en = "THE DOWNLOAD IS DAMAGED (SHA-256 DOES NOT MATCH)";
        return false;
    }
    if (image.size() < 4 || image.compare(1, 3, "ELF") != 0) {
        error_en = "THE DOWNLOAD IS NOT AN APPIMAGE";
        return false;
    }
    const fs::path fresh = with_suffix(target, ".new"), old = with_suffix(target, ".old");
    std::error_code ec;
    {
        std::ofstream f(fresh, std::ios::binary | std::ios::trunc);
        f.write(image.data(), static_cast<std::streamsize>(image.size()));
        f.close();
        if (!f) {
            fs::remove(fresh, ec);
            std::fprintf(stderr, "actualizacion: no se pudo escribir %s\n", fresh.string().c_str());
            error_en = "CANNOT WRITE NEXT TO THE APPIMAGE (NO PERMISSION OR NO SPACE)";
            return false;
        }
    }
#ifndef _WIN32
    ::chmod(fresh.c_str(), 0755);
#endif
    fs::remove(old, ec);
    if (!rename_over(target, old)) {
        fs::remove(fresh, ec);
        error_en = "CANNOT REPLACE THE APPIMAGE";
        return false;
    }
    if (!rename_over(fresh, target)) {
        rename_over(old, target);  // se deja como estaba
        fs::remove(fresh, ec);
        error_en = "CANNOT REPLACE THE APPIMAGE";
        return false;
    }
    std::fprintf(stderr, "actualizacion: AppImage reemplazado (%s; el anterior queda como %s)\n", target.string().c_str(),
                 old.filename().string().c_str());
    return true;
}

namespace {
// 0.9.26: Linux con AppImage: baja SHA256_Linux.txt y el AppImage nuevo, y reemplaza el que corre.
bool install_appimage(const KofxiUpdateInfo& info, const fs::path& target, const KofxiUpdateProgress& progress,
                      std::string& error_en) {
    std::fprintf(stderr, "actualizacion: a la %s desde %s\n", info.version.c_str(), info.appimage_url.c_str());
    if (progress) progress(-1, "CHECKING THE DOWNLOAD...");
    KofxiHttpResult sha;
    if (!kofxi_http_download(info.sha_linux_url, sha, 4096, {}, 15000) || sha.status != 200) {
        std::fprintf(stderr, "actualizacion: SHA256_Linux.txt: %s %d\n", sha.error.c_str(), sha.status);
        error_en = "COULD NOT DOWNLOAD SHA256_LINUX.TXT";
        return false;
    }
    const std::string file = info.appimage_url.substr(info.appimage_url.find_last_of('/') + 1);
    std::string expected = kofxi_update_sha_for(sha.body, file);
    if (expected.empty()) expected = kofxi_update_sha_for(sha.body, "_linux_x86_64.appimage");
    if (expected.size() != 64) {
        error_en = "SHA256_LINUX.TXT IS NOT VALID";
        return false;
    }
    KofxiHttpResult img;
    int last = -2;
    const bool ok = kofxi_http_download(info.appimage_url, img, kMaxZip, [&](std::size_t done, std::size_t total) {
        const int pct = total ? static_cast<int>(done * 100 / total) : -1;
        if (pct != last && progress) {
            last = pct;
            progress(pct, pct >= 0 ? "DOWNLOADING V" + info.version + "... " + std::to_string(pct) + "%"
                                   : "DOWNLOADING V" + info.version + "...");
        }
    }, 60000);
    if (!ok || img.status != 200) {
        std::fprintf(stderr, "actualizacion: descarga: %s %d\n", img.error.c_str(), img.status);
        error_en = "THE DOWNLOAD FAILED (CHECK THE INTERNET CONNECTION)";
        return false;
    }
    if (progress) progress(100, "INSTALLING...");
    return kofxi_update_apply_appimage(img.body, expected, target, error_en);
}
}  // namespace

bool kofxi_update_install(const KofxiUpdateInfo& info, const fs::path& root, const KofxiUpdateProgress& progress,
                          std::string& error_en) {
#if defined(__linux__)
    if (const char* app = std::getenv("APPIMAGE"); app && *app) {
        if (!info.installable_appimage()) {
            error_en = "THIS RELEASE HAS NO APPIMAGE OR SHA256_LINUX.TXT";
            return false;
        }
        if (!install_appimage(info, fs::path(app), progress, error_en)) return false;
        // El relanzamiento tiene que abrir el AppImage nuevo, no el programa del montaje viejo (kofxi_restart).
        ::setenv("KOFXI_RESTART_APPIMAGE", app, 1);
        return true;
    }
#endif
    if (!info.installable()) {
        error_en = "THIS RELEASE HAS NO WINDOWS ZIP OR SHA256.TXT";
        return false;
    }
    std::fprintf(stderr, "actualizacion: a la %s desde %s\n", info.version.c_str(), info.zip_url.c_str());
    if (progress) progress(-1, "CHECKING THE DOWNLOAD...");
    KofxiHttpResult sha;
    if (!kofxi_http_download(info.sha_url, sha, 4096, {}, 15000) || sha.status != 200) {
        std::fprintf(stderr, "actualizacion: SHA256.txt: %s %d\n", sha.error.c_str(), sha.status);
        error_en = "COULD NOT DOWNLOAD SHA256.TXT";
        return false;
    }
    // "<64 hex>  KOFXI_x_Windows_x64.zip" (o solo el hash).
    std::string expected;
    for (char c : sha.body) {
        if (std::isxdigit(static_cast<unsigned char>(c))) expected += c;
        else if (!expected.empty()) break;
    }
    if (expected.size() != 64) {
        error_en = "SHA256.TXT IS NOT VALID";
        return false;
    }
    KofxiHttpResult zip;
    int last = -2;
    const bool ok = kofxi_http_download(info.zip_url, zip, kMaxZip, [&](std::size_t done, std::size_t total) {
        const int pct = total ? static_cast<int>(done * 100 / total) : -1;
        if (pct != last && progress) {
            last = pct;
            progress(pct, pct >= 0 ? "DOWNLOADING V" + info.version + "... " + std::to_string(pct) + "%"
                                   : "DOWNLOADING V" + info.version + "...");
        }
    }, 60000);
    if (!ok || zip.status != 200) {
        std::fprintf(stderr, "actualizacion: descarga: %s %d\n", zip.error.c_str(), zip.status);
        error_en = "THE DOWNLOAD FAILED (CHECK THE INTERNET CONNECTION)";
        return false;
    }
    if (progress) progress(100, "INSTALLING...");
    return kofxi_update_apply_zip(zip.body, expected, root, error_en);
}

void kofxi_update_cleanup(const fs::path& root) {
    // 9.13: los *.old (la version anterior) ya no se borran: pasan a backup/ con su nombre normal,
    // para poder volver atras copiandolos a la carpeta del juego. Solo se guarda una version: la
    // actualizacion siguiente reemplaza la carpeta entera. Los *.new son restos de una instalacion
    // a medias y se borran.
    std::error_code ec;
    std::vector<fs::path> olds;
    std::size_t removed = 0;
    for (auto it = fs::recursive_directory_iterator(root, fs::directory_options::skip_permission_denied, ec);
         it != fs::recursive_directory_iterator(); it.increment(ec)) {
        if (ec) break;
        const std::string rel = lower(fs::relative(it->path(), root, ec).generic_string());
        if (it->is_directory(ec)) {
            if (policy_for(rel + "/") == Policy::Skip) it.disable_recursion_pending();
            continue;
        }
        const std::string ext = lower(it->path().extension().string());
        if (ext == ".old") olds.push_back(it->path());
        else if (ext == ".new" && fs::remove(it->path(), ec)) ++removed;
    }
    // 0.9.15: el kit ya no trae la copia kofxi_boot.exe (desde 9.13 el programa es KOFXI.exe). La que dejo una
    // version anterior quedaria vieja para siempre (una actualizacion solo cambia lo que trae el zip), asi que se
    // guarda en backup con el resto de la version anterior.
    if (fs::exists(root / "KOFXI.exe", ec) && fs::exists(root / "kofxi_boot.exe", ec))
        olds.push_back(root / "kofxi_boot.exe");
    if (removed) std::fprintf(stderr, "actualizacion: %zu archivos a medio instalar borrados\n", removed);
    if (olds.empty()) return;
    const fs::path backup = root / "backup";
    fs::remove_all(backup, ec);  // solo la version anterior a esta
    std::size_t moved = 0;
    for (const auto& old : olds) {
        fs::path rel = fs::relative(old, root, ec);
        if (lower(rel.extension().string()) == ".old") rel.replace_extension();  // kofxi_boot.exe.old -> kofxi_boot.exe
        const fs::path to = backup / rel;
        fs::create_directories(to.parent_path(), ec);
        if (rename_over(old, to)) ++moved;
        else fs::remove(old, ec);  // si no se puede mover, como antes
    }
    if (moved) {
        std::ofstream note(backup / "LEEME.txt", std::ios::trunc);
        note << "Version anterior del juego, guardada por la ultima actualizacion.\n"
                "Para volver a ella: cierra el juego y copia todo lo de esta carpeta a la carpeta del juego,\n"
                "reemplazando los archivos. Tus ajustes, partidas y repeticiones no se tocan.\n"
                "La proxima actualizacion reemplaza esta carpeta.\n";
    }
    std::fprintf(stderr, "actualizacion: version anterior guardada en backup (%zu archivos)\n", moved);
}

// Abre una direccion o una carpeta con el programa del sistema (navegador / explorador). Sin shell: va como argumento.
static void open_external(const std::string& target) {
#ifdef _WIN32
    ShellExecuteA(nullptr, "open", target.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
#else
    if (const pid_t pid = fork(); pid == 0) {
#ifdef __APPLE__
        execlp("open", "open", target.c_str(), static_cast<char*>(nullptr));
#else
        execlp("xdg-open", "xdg-open", target.c_str(), static_cast<char*>(nullptr));
#endif
        _exit(127);
    } else if (pid < 0) {
        std::fprintf(stderr, "abrir: %s\n", target.c_str());
    }
#endif
}

void kofxi_update_open_page(const std::string& url) {
    if (url.rfind(kPagePrefix, 0) != 0) return;
    open_external(url);
}

std::string kofxi_cpu_name() {
    std::string name;
#ifdef _WIN32
    char buf[256] = {};
    DWORD size = sizeof(buf);
    if (RegGetValueA(HKEY_LOCAL_MACHINE, "HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", "ProcessorNameString",
                     RRF_RT_REG_SZ, nullptr, buf, &size) == ERROR_SUCCESS)
        name = buf;
#elif defined(__APPLE__)
    char buf[256] = {};
    std::size_t size = sizeof(buf);
    if (sysctlbyname("machdep.cpu.brand_string", buf, &size, nullptr, 0) == 0) name = buf;
#else
    std::ifstream in("/proc/cpuinfo");
    for (std::string line; std::getline(in, line);) {
        if (line.rfind("model name", 0) != 0) continue;
        if (const auto c = line.find(':'); c != std::string::npos) name = line.substr(c + 1);
        break;
    }
#endif
    // Sin espacios repetidos ni a los lados ("Intel(R) Celeron(R) N4020 CPU @ 1.10GHz").
    std::string out;
    for (char ch : name) {
        if (ch == ' ' && (out.empty() || out.back() == ' ')) continue;
        out += ch;
    }
    while (!out.empty() && (out.back() == ' ' || out.back() == '\n' || out.back() == '\r')) out.pop_back();
    return out.empty() ? "unknown" : out;
}

unsigned kofxi_ram_mb() {
#ifdef _WIN32
    MEMORYSTATUSEX st{};
    st.dwLength = sizeof(st);
    return GlobalMemoryStatusEx(&st) ? static_cast<unsigned>(st.ullTotalPhys >> 20) : 0;
#elif defined(__APPLE__)
    std::uint64_t bytes = 0;
    std::size_t size = sizeof(bytes);
    return sysctlbyname("hw.memsize", &bytes, &size, nullptr, 0) == 0 ? static_cast<unsigned>(bytes >> 20) : 0;
#else
    const long pages = sysconf(_SC_PHYS_PAGES), page = sysconf(_SC_PAGE_SIZE);
    return pages > 0 && page > 0 ? static_cast<unsigned>((static_cast<std::uint64_t>(pages) * page) >> 20) : 0;
#endif
}

static std::string url_encode(const std::string& text) {
    static const char* const kHex = "0123456789ABCDEF";
    std::string out;
    for (unsigned char ch : text) {
        if (std::isalnum(ch) || ch == '-' || ch == '_' || ch == '.' || ch == '~') out += static_cast<char>(ch);
        else {
            out += '%';
            out += kHex[ch >> 4];
            out += kHex[ch & 15];
        }
    }
    return out;
}

void kofxi_open_issue_page(const std::string& title, const std::string& body) {
    open_external("https://github.com/LetramChi/kofxi-port/issues/new?title=" + url_encode(title) +
                  "&body=" + url_encode(body));
}

void kofxi_open_folder(const std::filesystem::path& folder) {
    std::error_code ec;
    const auto full = std::filesystem::absolute(folder, ec);
    open_external((ec ? folder : full).string());
}
