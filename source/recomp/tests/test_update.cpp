// Prueba de la actualizacion automatica (9.9.1) sin red: lectura del JSON de GitHub y la instalacion
// desde un zip con la forma del kit. Uso: test_update <kit.zip> <sha256 del zip>
#include "kofxi_update.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

namespace fs = std::filesystem;

static int fails = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FALLA %s:%d: %s\n", __FILE__, __LINE__, #x); ++fails; } } while (0)

static std::string slurp(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
}
static void put(const fs::path& p, const std::string& s) {
    fs::create_directories(p.parent_path());
    std::ofstream(p, std::ios::binary) << s;
}

int main(int argc, char** argv) {
    if (argc < 3) return 2;
    // 1) JSON: un release y una lista (el primero manda); adjuntos de otro sitio no cuentan.
    const std::string one =
        R"({"url":"x","html_url":"https://github.com/LetramChi/kofxi-port/releases/tag/v9.9.2","author":{"html_url":"https://github.com/LetramChi"},)"
        R"("tag_name":"v9.9.2","assets":[{"browser_download_url":"https://evil.example/KOFXI_9.9.2_Windows_x64.zip"},)"
        R"({"browser_download_url":"https://github.com/LetramChi/kofxi-port/releases/download/v9.9.2/KOFXI_9.9.2_Windows_x64.zip"},)"
        R"({"browser_download_url":"https://github.com/LetramChi/kofxi-port/releases/download/v9.9.2/SHA256.txt"}]})";
    KofxiUpdateInfo i;
    CHECK(kofxi_update_parse_release(one, i));
    CHECK(i.version == "9.9.2");
    CHECK(i.zip_url == "https://github.com/LetramChi/kofxi-port/releases/download/v9.9.2/KOFXI_9.9.2_Windows_x64.zip");
    CHECK(i.sha_url == "https://github.com/LetramChi/kofxi-port/releases/download/v9.9.2/SHA256.txt");
    CHECK(i.page_url == "https://github.com/LetramChi/kofxi-port/releases/tag/v9.9.2");
    const std::string list = "[" +
        std::string(R"({"html_url":"https://github.com/LetramChi/kofxi-port/releases/tag/v9.9.3-test","tag_name":"v9.9.3-test","assets":[]},)") +
        one + "]";
    CHECK(kofxi_update_parse_release(list, i));
    CHECK(i.version == "9.9.3-test");
    CHECK(!i.installable());  // el primero no trae adjuntos: solo se puede abrir la pagina
    CHECK(i.page_url == "https://github.com/LetramChi/kofxi-port/releases/tag/v9.9.3-test");

    // 2) Instalacion en una carpeta con cosas del usuario.
    const std::string zip = slurp(argv[1]);
    const fs::path root = fs::absolute("upd_root");
    fs::remove_all(root);
    put(root / "kofxi_boot.exe", "VIEJO");
    put(root / "README.md", "readme viejo");
    put(root / "config/kofxi.toml", "MIS AJUSTES");
    put(root / "overlays/kofxi.png", "MI OVERLAY");
    put(root / "replays/a.kxr", "REPETICION");
    std::string err;
    CHECK(!kofxi_update_apply_zip(zip, std::string(64, '0'), root, err));  // SHA que no coincide
    CHECK(slurp(root / "kofxi_boot.exe") == "VIEJO");
    CHECK(!fs::exists(root / "kofxi_boot.exe.new"));
    CHECK(kofxi_update_apply_zip(zip, argv[2], root, err));
    std::printf("error: %s\n", err.c_str());
    CHECK(slurp(root / "kofxi_boot.exe") == "EXE NUEVO");
    CHECK(slurp(root / "kofxi_boot.exe.old") == "VIEJO");
    CHECK(slurp(root / "README.md") == "readme nuevo");
    CHECK(slurp(root / "licenses/nueva.txt") == "licencia");
    CHECK(slurp(root / "config/kofxi.toml") == "MIS AJUSTES");   // nunca
    CHECK(slurp(root / "overlays/kofxi.png") == "MI OVERLAY");   // ya existia
    CHECK(slurp(root / "replays/a.kxr") == "REPETICION");
    CHECK(!fs::exists(root / "saves/console.bin"));              // el zip la trae, no se copia
    // 3) Arranque siguiente: los .old pasan a backup/ con su nombre normal (9.13).
    put(root / "backup/de_antes.txt", "BACKUP MAS VIEJO");
    put(root / "kofxi_boot.exe.new", "A MEDIAS");
    kofxi_update_cleanup(root);
    CHECK(!fs::exists(root / "kofxi_boot.exe.old"));
    CHECK(!fs::exists(root / "README.md.old"));
    CHECK(!fs::exists(root / "kofxi_boot.exe.new"));
    CHECK(slurp(root / "kofxi_boot.exe") == "EXE NUEVO");
    CHECK(slurp(root / "backup/kofxi_boot.exe") == "VIEJO");
    CHECK(slurp(root / "backup/README.md") == "readme viejo");
    CHECK(fs::exists(root / "backup/LEEME.txt"));
    CHECK(!fs::exists(root / "backup/de_antes.txt"));  // solo una version
    // 4) Sin .old nuevos, el backup se queda como esta.
    kofxi_update_cleanup(root);
    CHECK(slurp(root / "backup/kofxi_boot.exe") == "VIEJO");
    // 5) Otra actualizacion: el backup pasa a ser la version que se reemplazo ahora.
    put(root / "kofxi_boot.exe.old", "INTERMEDIO");
    kofxi_update_cleanup(root);
    CHECK(slurp(root / "backup/kofxi_boot.exe") == "INTERMEDIO");
    CHECK(!fs::exists(root / "backup/README.md"));
    // 6) 0.9.15: con KOFXI.exe, la copia kofxi_boot.exe que dejo una version anterior pasa a backup.
    put(root / "KOFXI.exe", "EXE NUEVO");
    put(root / "kofxi_boot.exe", "COPIA VIEJA");
    kofxi_update_cleanup(root);
    CHECK(!fs::exists(root / "kofxi_boot.exe"));
    CHECK(slurp(root / "backup/kofxi_boot.exe") == "COPIA VIEJA");
    CHECK(slurp(root / "KOFXI.exe") == "EXE NUEVO");
    std::printf("resultado: %s\n", fails ? "FALLA" : "ok");
    return fails ? 1 : 0;
}
