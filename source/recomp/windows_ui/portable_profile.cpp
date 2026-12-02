#include "portable_profile.h"
#include "player_display.h"
#include <toml.hpp>

#include <algorithm>
#include <charconv>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <map>
#include <mutex>
#include <sstream>
#include <vector>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace kofxi::desktop {
namespace fs = std::filesystem;
namespace {
using Sections = std::map<std::string, toml::table>;
constexpr std::pair<const char*, const char*> pads[] = {
    {"keyboard", "teclado_p1"}, {"gamepad", "mando_p1"},
    {"keyboard2", "teclado_p2"}, {"gamepad2", "mando_p2"}};

std::string read_file(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), {}};
}
std::string trim(const std::string& text) {
    const auto first = text.find_first_not_of(" \r\t\n");
    if (first == text.npos) return {};
    return text.substr(first, text.find_last_not_of(" \r\t\n") - first + 1);
}
bool parse_integer(const std::string& text, std::int64_t& value) {
    auto [end, ec] = std::from_chars(text.data(), text.data() + text.size(), value);
    return !text.empty() && ec == std::errc{} && end == text.data() + text.size();
}
Sections decode_menu_text(ProfilePart part, const std::string& text) {
    Sections out;
    const bool system = part == ProfilePart::system;
    std::string section = system ? "jugador" : "mandos";
    std::istringstream stream(text);
    std::string line;
    while (std::getline(stream, line)) {
        line = trim(line);
        if (line.empty() || line.front() == '#') continue;
        if (!system && line.front() == '[' && line.back() == ']') {
            section.clear();
            for (const auto& [key, name] : pads)
                if (line.substr(1, line.size()-2) == key) section = name;
            continue;
        }
        const auto eq = line.find('=');
        if (eq == line.npos || section.empty()) continue;
        const auto key = trim(line.substr(0, eq)), value = trim(line.substr(eq + 1));
        std::int64_t number = 0;
        if (system && (value == "on" || value == "off"))
            out[section].insert_or_assign(key, value == "on");
        else if ((system || section == "mandos") && parse_integer(value, number))
            out[section].insert_or_assign(key, number);
        else
            out[section].insert_or_assign(key, value);
    }
    return out;
}
void emit_section(std::ostream& out, const toml::table* table, bool system) {
    if (!table) return;
    for (auto&& [key, val] : *table) {
        if (auto s = val.value_exact<std::string>()) out << key.str() << '=' << *s << '\n';
        else if (auto b = val.value_exact<bool>())
            out << key.str() << '=' << (system ? (*b ? "on" : "off") : (*b ? "1" : "0")) << '\n';
        else if (auto n = val.value_exact<std::int64_t>()) out << key.str() << '=' << *n << '\n';
    }
}

// toml++ reports UTF-8 code-point columns. Edits are applied in reverse byte order so
// comments, hexadecimal translation addresses and every unrelated table remain byte-for-byte.
std::size_t byte_offset(const std::string& raw, const std::vector<std::size_t>& starts,
                        toml::source_position pos) {
    if (!pos.line || pos.line > starts.size()) return raw.size();
    std::size_t at = starts[pos.line - 1];
    if (at == 0 && raw.starts_with("\xEF\xBB\xBF")) at = 3;
    for (unsigned col = 1; col < pos.column && at < raw.size(); ++col) {
        ++at;
        while (at < raw.size() && (static_cast<unsigned char>(raw[at]) & 0xc0) == 0x80) ++at;
    }
    return at;
}
struct Edit { std::size_t begin, end; std::string text; };
bool update_text(std::string& raw, const Sections& values) {
    auto doc = toml::parse(raw);
    if (!doc || raw.empty()) return false;
    std::vector<std::size_t> starts{0};
    for (std::size_t i=0; i<raw.size(); ++i) if (raw[i]=='\n') starts.push_back(i+1);
    auto offset = [&](toml::source_position pos) { return byte_offset(raw, starts, pos); };
    const std::string nl = raw.find("\r\n") == raw.npos ? "\n" : "\r\n";
    std::vector<Edit> edits;
    std::string extra;
    for (const auto& [name, fields] : values) {
        const auto* node = doc.table().get(name);
        const auto* current = node ? node->as_table() : nullptr;
        if (node && (!current || current->is_inline())) return false;
        std::string missing;
        for (const auto& [key, value] : fields) {
            const auto* prior = current ? current->get(key) : nullptr;
            std::ostringstream formatted;
            formatted << toml::toml_formatter{value};
            if (prior) {
                if ((prior->is_string() && value.is_string() && *prior->as_string() == *value.as_string()) ||
                    (prior->is_boolean() && value.is_boolean() && *prior->as_boolean() == *value.as_boolean()) ||
                    (prior->is_integer() && value.is_integer() && *prior->as_integer() == *value.as_integer()))
                    continue;
                edits.push_back({offset(prior->source().begin), offset(prior->source().end), formatted.str()});
            } else {
                missing += std::string(key.str()) + " = " + formatted.str() + nl;
            }
        }
        if (missing.empty()) continue;
        if (!current) { extra += nl + '[' + name + ']' + nl + missing; continue; }
        const auto newline = raw.find('\n', offset(current->source().begin));
        if (newline == raw.npos) extra += nl + missing;
        else edits.push_back({newline+1, newline+1, missing});
    }
    std::stable_sort(edits.begin(), edits.end(), [](const Edit& a, const Edit& b) {
        return a.begin != b.begin ? a.begin > b.begin : a.end > b.end;
    });
    for (const auto& e : edits) raw.replace(e.begin, e.end-e.begin, e.text);
    raw += extra;
    return bool(toml::parse(raw));
}
#ifdef _WIN32
struct ProfileLock {
    HANDLE mutex = CreateMutexW(nullptr, FALSE, L"Local\\KOFXI_Portable_Profile_Write");
    DWORD status = mutex ? WaitForSingleObject(mutex, 5000) : WAIT_FAILED;
    bool acquired() const { return status == WAIT_OBJECT_0 || status == WAIT_ABANDONED; }
    ~ProfileLock() {
        if (acquired()) ReleaseMutex(mutex);
        if (mutex) CloseHandle(mutex);
    }
};
#endif
} // namespace

PlayerDisplay read_display(const fs::path& path) {
    PlayerDisplay result;
    const auto root = fs::absolute(path).parent_path().parent_path();
    const auto doc = toml::parse(read_file(path));
    result.png = root / "overlays" / "kofxi.png";
    if (!doc) return result;
    const auto options = doc.table()["escritorio"];
    result.fullscreen = options["pantalla_completa"].value_or(false);
    result.overlay_enabled = options["mostrar_overlay"].value_or(true);
    result.show_console = options["mostrar_consola"].value_or(false);
    if (const auto name = options["archivo_overlay"].value<std::string>())
        result.png = name->empty() ? fs::path{} : root / fs::u8path(*name);
    return result;
}
std::string profile_text(const fs::path& path, ProfilePart part) {
    const auto doc = toml::parse(read_file(path));
    if (!doc) return {};
    std::ostringstream out;
    const bool system = part == ProfilePart::system;
    emit_section(out, doc.table()[system ? "jugador" : "mandos"].as_table(), system);
    if (!system) for (const auto& [key,name] : pads) {
        out << '\n' << '[' << key << "]\n";
        emit_section(out, doc.table()[name].as_table(), false);
    }
    return out.str();
}
namespace {
bool store_sections(const fs::path& path, const Sections& sections) {
#ifdef _WIN32
    ProfileLock lock;
    if (!lock.acquired()) return false;
    const auto pid = GetCurrentProcessId();
#else
    static std::mutex guard;
    std::lock_guard lock(guard);
    const auto pid = getpid();
#endif
    const auto original = read_file(path);
    auto updated = original;
    if (!update_text(updated, sections)) return false;
    if (original == updated) return true;
    auto temp = path;
    temp += ".tmp-" + std::to_string(pid);
    std::ofstream out(temp, std::ios::binary | std::ios::trunc);
    out.write(updated.data(), static_cast<std::streamsize>(updated.size()));
    out.close();
    bool ok = bool(out);
#ifdef _WIN32
    if (ok) ok = MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
    std::error_code rename_error;
    if (ok) { fs::rename(temp,path,rename_error); ok = !rename_error; }
#endif
    if (!ok) { std::error_code ec; fs::remove(temp,ec); }
    return ok;
}
} // namespace

bool store_profile(const fs::path& path, ProfilePart part, const std::string& text) {
    return store_sections(path, decode_menu_text(part, text));
}

bool store_fullscreen(const fs::path& path, bool enabled) {
    Sections sections;
    sections["escritorio"].insert("pantalla_completa", enabled);
    return store_sections(path, sections);
}
} // namespace kofxi::desktop
