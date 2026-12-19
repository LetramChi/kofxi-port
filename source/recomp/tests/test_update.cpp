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
    // 3) 0.9.26: AppImage (Linux).
    {
        const std::string rel =
            R"({"html_url":"https://github.com/LetramChi/kofxi-port/releases/tag/v0.9.26","tag_name":"v0.9.26","assets":[)"
            R"({"browser_download_url":"https://github.com/LetramChi/kofxi-port/releases/download/v0.9.26/KOFXI_0.9.26_Linux_x86_64.AppImage"},)"
            R"({"browser_download_url":"https://github.com/LetramChi/kofxi-port/releases/download/v0.9.26/SHA256_Linux.txt"},)"
            R"({"browser_download_url":"https://github.com/LetramChi/kofxi-port/releases/download/v0.9.26/SHA256.txt"}]})";
        KofxiUpdateInfo li;
        CHECK(kofxi_update_parse_release(rel, li));
        CHECK(li.installable_appimage());
        CHECK(!li.installable());  // sin el zip de Windows
        CHECK(li.sha_linux_url.find("SHA256_Linux.txt") != std::string::npos);
        const std::string img = std::string("\x7f" "ELF") + std::string(1000, 'n');
        // sha256 de img, calculado con la misma funcion que usa la instalacion (via una pasada fallida no sirve):
        const std::string txt = "0000000000000000000000000000000000000000000000000000000000000000  other.zip\r\n"
                                "ABCDEF0000000000000000000000000000000000000000000000000000000000  KOFXI_0.9.26_Linux_x86_64.AppImage\n";
        CHECK(kofxi_update_sha_for(txt, "kofxi_0.9.26_linux_x86_64.appimage") ==
              "abcdef0000000000000000000000000000000000000000000000000000000000");
        CHECK(kofxi_update_sha_for(txt, "missing.appimage").empty());
        const fs::path dir = fs::absolute("upd_appimage");
        fs::remove_all(dir);
        const fs::path app = dir / "KOFXI_0.9.25_Linux_x86_64.AppImage";
        put(app, "\x7f" "ELF VIEJO");
        std::string e2;
        CHECK(!kofxi_update_apply_appimage(img, std::string(64, '0'), app, e2));  // SHA que no coincide
        CHECK(slurp(app) == "\x7f" "ELF VIEJO");
        CHECK(!fs::exists(fs::path(app.string() + ".new")));
        CHECK(argc >= 4);
        if (argc >= 4) {
            CHECK(kofxi_update_apply_appimage(img, argv[3], app, e2));
            CHECK(slurp(app) == img);
            CHECK(slurp(fs::path(app.string() + ".old")) == "\x7f" "ELF VIEJO");
            CHECK((fs::status(app).permissions() & fs::perms::owner_exec) != fs::perms::none);
        }
    }
    return fails ? 1 : 0;
}
