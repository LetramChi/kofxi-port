// Preparacion del juego sin Python (fase 10.5). Ver kofxi_prepare.h.
//
// El descifrado de los cartuchos Atomiswave sigue awcartridge.cpp de Flycast, que viene de MAME
// (BSD-3-Clause, Olivier Galibert y Andreas Naive). Las tablas son las del antiguo aw_crypto.py.
#include "kofxi_prepare.h"

#include "miniz.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <memory>

namespace fs = std::filesystem;

const KofxiChip kKofxiChips[8] = {
    {"ax3201p01.fmem1", 8388608u, 0u,
     "4131ec97f94f5311f40888342436b8aec59ee98e9359d971cf0f8a4a2543db39",
     "6374d8cf90ff81c6c93475b1a24a27fa1e1be6460ba21337bd4f182de5cc9657"},
    {"ax3201m01.mrom1", 33554432u, 33554432u,
     "2dffe80f337b51ddc1e7fde402e05415a4f840f1ccf785a293fbb176edcc0c59",
     "b01f6c9aa008857e8ec61d3946e3381f6d061d76f5981b202daff834f531abbc"},
    {"ax3202m01.mrom2", 33554432u, 67108864u,
     "85c262d9d531f54c8bbd9b22057c0e3cd1a3911ad6b60546021be154344d0f53",
     "e35fa0be1be86bae932d8c97e035e27b9940dd9e7305284666e167d1f1ad7abd"},
    {"ax3203m01.mrom3", 33554432u, 100663296u,
     "cc3547f1001f87858069ccf4f37ec1909feaf5d29cdc6d645fec57250253120a",
     "a757f2673f36da7ee1b5a9ab5437d4e998b6b4108811df5f7cf958bd29a11696"},
    {"ax3204m01.mrom4", 33554432u, 167772160u,
     "9359c6af59ae5b0bbecc0d63f37934baa9d1eb29c4cd59792809c571708477b8",
     "0e0d7dd02d1582faf277f9446197b9f748145aec3f783d061d3d65a4e41dc03f"},
    {"ax3205m01.mrom5", 33554432u, 201326592u,
     "e7c6289c9c0f19dc31479b97a023eb6f2ab51b8201dbb81d619ee64ca4dd8749",
     "aea526fb086e863674908e6a2cc16d61b537f71395f8203ebd5ef210584b698e"},
    {"ax3206m01.mrom6", 33554432u, 234881024u,
     "dcef894f4de4728bcda786a28af72326d3b619cb804e9643bae055f92a091862",
     "8564eefe87826b31fb5c683daeadca9664f356e9ea21bfd3c2cec34d026d7497"},
    {"ax3207m01.mrom7", 33554432u, 301989888u,
     "9fdb926d069b7d13b1e82a3e0ea1a11a2000a65c4bb0b2792f3c4e65444be702",
     "12f4d36453fb73acb80bdc9dedf8a7bdb113ec449c8605d50c786ed09e1e1f92"},
};

namespace {

// Texto UTF-8 de una ruta. En Windows, path::string() falla con caracteres fuera del idioma del sistema.
std::string utf8(const fs::path& p) {
    const auto u = p.u8string();
    return std::string(u.begin(), u.end());
}

constexpr std::uint8_t kKey = 0xD3;                 // clave de KOF XI
constexpr std::uint32_t kPayloadOffset = 0x100;      // el programa dentro del primer chip
constexpr std::uint32_t kPayloadSize = 0x122820;
constexpr std::uint32_t kBiosCrc = 0x719B2B0Bu;      // bios0.ic23 de la Atomiswave
constexpr std::size_t kSram = 131072, kMedia = 65536;

// ---------------------------------------------------------------- SHA-256 (FIPS 180-4)
struct Sha256 {
    std::uint32_t h[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
                          0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    std::uint8_t buf[64]{};
    std::size_t used = 0;
    std::uint64_t bits = 0;
    static std::uint32_t rotr(std::uint32_t x, int n) { return (x >> n) | (x << (32 - n)); }
    void block(const std::uint8_t* p) {
        static constexpr std::uint32_t k[64] = {
            0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
            0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
            0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
            0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
            0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
            0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
            0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
            0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};
        std::uint32_t w[64];
        for (int i = 0; i < 16; ++i)
            w[i] = (std::uint32_t(p[i * 4]) << 24) | (std::uint32_t(p[i * 4 + 1]) << 16) |
                   (std::uint32_t(p[i * 4 + 2]) << 8) | std::uint32_t(p[i * 4 + 3]);
        for (int i = 16; i < 64; ++i) {
            const std::uint32_t s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
            const std::uint32_t s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
            w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        }
        std::uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], hh = h[7];
        for (int i = 0; i < 64; ++i) {
            const std::uint32_t t1 = hh + (rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25)) + ((e & f) ^ (~e & g)) + k[i] + w[i];
            const std::uint32_t t2 = (rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22)) + ((a & b) ^ (a & c) ^ (b & c));
            hh = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
        }
        h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
    }
    void update(const std::uint8_t* p, std::size_t n) {
        bits += std::uint64_t(n) * 8;
        if (used) {
            const std::size_t take = std::min(n, 64 - used);
            std::memcpy(buf + used, p, take);
            used += take; p += take; n -= take;
            if (used < 64) return;
            block(buf);
            used = 0;
        }
        for (; n >= 64; p += 64, n -= 64) block(p);
        std::memcpy(buf, p, n);
        used = n;
    }
    std::string hex() {
        const std::uint64_t total = bits;
        const std::uint8_t one = 0x80, zero = 0;
        update(&one, 1);
        while (used != 56) update(&zero, 1);
        std::uint8_t len[8];
        for (int i = 0; i < 8; ++i) len[i] = std::uint8_t(total >> (56 - 8 * i));
        update(len, 8);
        static const char* digits = "0123456789abcdef";
        std::string out;
        for (std::uint32_t v : h)
            for (int i = 28; i >= 0; i -= 4) out += digits[(v >> i) & 15];
        return out;
    }
};

// ---------------------------------------------------------------- descifrado Atomiswave
class AwCrypto {
public:
    explicit AwCrypto(std::uint8_t key) {
        static constexpr std::uint8_t kPerm[4][16] = {
            {14, 1, 11, 15, 7, 3, 8, 13, 0, 4, 2, 12, 6, 10, 5, 9},
            {8, 10, 1, 3, 7, 4, 11, 2, 5, 15, 6, 0, 12, 13, 9, 14},
            {4, 5, 9, 6, 1, 13, 7, 11, 10, 0, 14, 12, 8, 15, 2, 3},
            {12, 7, 11, 2, 0, 5, 15, 6, 1, 8, 14, 4, 9, 13, 3, 10}};
        static constexpr std::uint8_t kS0[4][32] = {
            {11,8,6,25,2,7,23,28,5,10,21,20,1,26,17,19,14,27,22,30,15,4,9,24,31,3,16,12,0,18,29,13},
            {9,15,28,7,13,24,2,23,21,1,22,16,18,8,17,31,27,6,30,12,4,20,5,19,0,25,3,29,10,14,11,26},
            {17,25,29,27,5,11,10,21,2,8,13,0,30,3,14,16,22,1,7,15,31,18,4,20,9,19,26,24,23,28,12,6},
            {7,21,9,20,10,28,31,11,16,15,14,30,27,23,5,25,0,22,24,2,6,17,3,18,4,12,13,19,26,1,29,8}};
        static constexpr std::uint8_t kS1[4][16] = {
            {13,5,9,6,4,2,11,10,12,0,8,1,3,14,15,7}, {5,2,13,11,8,6,12,1,4,3,0,10,14,15,7,9},
            {15,3,2,11,7,14,6,12,1,13,0,8,9,4,10,5}, {10,6,5,1,13,0,9,2,15,14,7,11,8,3,12,4}};
        static constexpr std::uint8_t kS2[4][16] = {
            {1,13,11,3,8,7,9,10,12,15,4,14,0,5,6,2}, {11,6,10,0,12,1,8,14,2,9,13,3,7,4,15,5},
            {6,12,5,7,4,8,2,3,1,14,13,11,9,10,0,15}, {8,6,15,13,2,7,1,3,11,0,14,10,4,5,12,9}};
        static constexpr std::uint8_t kS3[4][8] = {
            {3,0,5,6,2,4,1,7}, {1,5,6,2,4,7,3,0}, {5,1,0,3,4,6,2,7}, {6,5,4,1,0,2,3,7}};
        static constexpr std::uint16_t kXor[16] = {0x0000, 0x0000, 0x97CF, 0x4BE3, 0x2255, 0x8DD6, 0x0000, 0xC6A2,
                                                   0xA1E8, 0xB3BF, 0x3B1A, 0x547A, 0x0000, 0x935F, 0x0000, 0x0000};
        static constexpr std::uint8_t kAddrSwap[16] = {13, 5, 2, 14, 10, 9, 4, 15, 11, 6, 1, 12, 8, 7, 3, 0};
        const auto& pbox = kPerm[key >> 6];
        const int set = (key >> 4) & 3;
        xor_ = kXor[key & 15];
        std::memcpy(s0_, kS0[set], 32);
        std::memcpy(s1_, kS1[set], 16);
        std::memcpy(s2_, kS2[set], 16);
        std::memcpy(s3_, kS3[set], 8);
        std::uint8_t text_vec[16];
        for (int i = 0; i < 16; ++i) text_vec[i] = pbox[15 - i];
        text_.resize(65536);
        addr_.resize(65536);
        for (std::uint32_t v = 0; v < 65536; ++v) {
            text_[v] = bitswap(v, text_vec);
            addr_[v] = bitswap(v, kAddrSwap);
        }
    }
    void decrypt(const std::uint8_t* in, std::uint8_t* out, std::size_t bytes, std::uint32_t base_word) const {
        const std::size_t words = bytes / 2;
        for (std::size_t i = 0; i < words; ++i) {
            const std::uint16_t c = std::uint16_t(in[i * 2] | (in[i * 2 + 1] << 8));  // palabras little-endian
            const std::uint16_t aux = text_[c] ^ addr_[(base_word + i) & 0xFFFF];
            const std::uint16_t p = std::uint16_t(((s3_[aux >> 13] << 13) | (s2_[(aux >> 9) & 0xF] << 9) |
                                                   (s1_[(aux >> 5) & 0xF] << 5) | s0_[aux & 0x1F]) ^ xor_);
            out[i * 2] = std::uint8_t(p);
            out[i * 2 + 1] = std::uint8_t(p >> 8);
        }
    }

private:
    static std::uint16_t bitswap(std::uint32_t v, const std::uint8_t* vec) {
        std::uint32_t r = 0;
        for (int i = 0; i < 16; ++i) r |= ((v >> vec[i]) & 1u) << (15 - i);
        return std::uint16_t(r);
    }
    std::vector<std::uint16_t> text_, addr_;
    std::uint8_t s0_[32]{}, s1_[16]{}, s2_[16]{}, s3_[8]{};
    std::uint16_t xor_ = 0;
};

// ---------------------------------------------------------------- lector minimo de ZIP
std::string lower(std::string s) {
    for (auto& c : s) c = char(std::tolower(static_cast<unsigned char>(c)));
    return s;
}
std::uint16_t rd16(const std::uint8_t* p) { return std::uint16_t(p[0] | (p[1] << 8)); }
std::uint32_t rd32(const std::uint8_t* p) {
    return std::uint32_t(p[0]) | (std::uint32_t(p[1]) << 8) | (std::uint32_t(p[2]) << 16) | (std::uint32_t(p[3]) << 24);
}

struct ZipEntry {
    std::string name;  // solo el nombre del archivo, en minusculas
    std::uint16_t method = 0;
    std::uint32_t crc = 0, csize = 0, usize = 0, local = 0;
};

class Zip {
public:
    bool open(const fs::path& path, std::string& error) {
        f_.open(path, std::ios::binary);
        if (!f_) { error = "No se pudo abrir " + utf8(path.filename()) + "."; return false; }
        f_.seekg(0, std::ios::end);
        const std::uint64_t size = std::uint64_t(f_.tellg());
        const std::uint64_t tail = std::min<std::uint64_t>(size, 65557);
        std::vector<std::uint8_t> t(tail);
        f_.seekg(std::streamoff(size - tail));
        f_.read(reinterpret_cast<char*>(t.data()), std::streamsize(tail));
        std::int64_t eocd = -1;
        for (std::int64_t i = std::int64_t(tail) - 22; i >= 0; --i)
            if (rd32(&t[std::size_t(i)]) == 0x06054b50u) { eocd = i; break; }
        if (eocd < 0) { error = utf8(path.filename()) + " no es un archivo ZIP válido."; return false; }
        const std::uint8_t* e = &t[std::size_t(eocd)];
        const std::uint16_t count = rd16(e + 10);
        const std::uint32_t cd_size = rd32(e + 12), cd_off = rd32(e + 16);
        if (count == 0xFFFF || cd_off == 0xFFFFFFFFu) {
            error = utf8(path.filename()) + " usa ZIP64. Vuelve a comprimirlo como ZIP normal.";
            return false;
        }
        std::vector<std::uint8_t> cd(cd_size);
        f_.seekg(cd_off);
        f_.read(reinterpret_cast<char*>(cd.data()), std::streamsize(cd_size));
        if (!f_) { error = utf8(path.filename()) + " está incompleto (¿se terminó de descargar?)."; return false; }
        std::size_t p = 0;
        for (unsigned i = 0; i < count; ++i) {
            if (p + 46 > cd.size() || rd32(&cd[p]) != 0x02014b50u) { error = utf8(path.filename()) + " está dañado."; return false; }
            ZipEntry z;
            z.method = rd16(&cd[p + 10]);
            z.crc = rd32(&cd[p + 16]);
            z.csize = rd32(&cd[p + 20]);
            z.usize = rd32(&cd[p + 24]);
            const std::uint16_t n = rd16(&cd[p + 28]), m = rd16(&cd[p + 30]), k = rd16(&cd[p + 32]);
            z.local = rd32(&cd[p + 42]);
            if (p + 46 + n > cd.size()) { error = utf8(path.filename()) + " está dañado."; return false; }
            std::string full(reinterpret_cast<const char*>(&cd[p + 46]), n);
            const auto slash = full.find_last_of("/\\");
            z.name = lower(slash == std::string::npos ? full : full.substr(slash + 1));
            if (!z.name.empty()) entries_.push_back(z);
            p += 46u + n + m + k;
        }
        return true;
    }
    const std::vector<ZipEntry>& entries() const { return entries_; }
    bool read(const ZipEntry& z, std::vector<std::uint8_t>& out, std::string& error) {
        std::uint8_t h[30];
        f_.clear();
        f_.seekg(z.local);
        f_.read(reinterpret_cast<char*>(h), 30);
        if (!f_ || rd32(h) != 0x04034b50u) { error = "El ZIP está dañado (" + z.name + ")."; return false; }
        f_.seekg(std::streamoff(z.local) + 30 + rd16(h + 26) + rd16(h + 28));
        std::vector<std::uint8_t> packed(z.csize);
        f_.read(reinterpret_cast<char*>(packed.data()), std::streamsize(z.csize));
        if (!f_) { error = "El ZIP está incompleto (" + z.name + ")."; return false; }
        if (z.method == 0) {
            out = std::move(packed);
        } else if (z.method == 8) {
            out.assign(z.usize, 0);
            const std::size_t got = tinfl_decompress_mem_to_mem(out.data(), out.size(), packed.data(), packed.size(), 0);
            if (got != z.usize) { error = "No se pudo descomprimir " + z.name + ": el ZIP parece dañado."; return false; }
        } else {
            error = z.name + " usa una compresión no soportada (método " + std::to_string(z.method) + "). Vuelve a comprimirlo como ZIP normal.";
            return false;
        }
        if (out.size() != z.usize) { error = z.name + " tiene un tamaño inesperado."; return false; }
        return true;
    }

private:
    std::ifstream f_;
    std::vector<ZipEntry> entries_;
};

bool read_file(const fs::path& p, std::vector<std::uint8_t>& out) {
    std::ifstream f(p, std::ios::binary);
    if (!f) return false;
    f.seekg(0, std::ios::end);
    out.resize(std::size_t(f.tellg()));
    f.seekg(0);
    f.read(reinterpret_cast<char*>(out.data()), std::streamsize(out.size()));
    return bool(f);
}
bool write_file(const fs::path& p, const std::uint8_t* data, std::size_t size) {
    std::ofstream f(p, std::ios::binary | std::ios::trunc);
    f.write(reinterpret_cast<const char*>(data), std::streamsize(size));
    f.close();
    return bool(f);
}
// Busca un archivo por nombre sin importar mayusculas (las carpetas de Linux y macOS si distinguen).
fs::path find_in(const fs::path& dir, const std::string& name) {
    std::error_code ec;
    if (fs::is_regular_file(dir / name, ec)) return dir / name;
    const std::string want = lower(name);
    for (const auto& e : fs::directory_iterator(dir, ec))
        if (e.is_regular_file(ec) && lower(utf8(e.path().filename())) == want) return e.path();
    return {};
}

// La BIOS de la Atomiswave (bios0.ic23, CRC 719B2B0B) para completar el guardado .nvmem2 de Flycast.
bool find_bios(const std::vector<fs::path>& dirs, std::vector<std::uint8_t>& bios) {
    for (const auto& d : dirs) {
        for (const char* n : {"bios0.ic23", "awbios.zip", "kofxi.zip"}) {
            const fs::path p = find_in(d, n);
            if (p.empty()) continue;
            std::string err;
            if (lower(utf8(p.extension())) == ".zip") {
                Zip z;
                if (!z.open(p, err)) continue;
                for (const auto& e : z.entries())
                    if (e.usize == kSram && e.crc == kBiosCrc && z.read(e, bios, err) &&
                        mz_crc32(MZ_CRC32_INIT, bios.data(), bios.size()) == kBiosCrc)
                        return true;
            } else if (read_file(p, bios) && bios.size() == kSram &&
                       mz_crc32(MZ_CRC32_INIT, bios.data(), bios.size()) == kBiosCrc) {
                return true;
            }
        }
    }
    return false;
}

// Copia los guardados de Flycast (kofxi.zip.nvmem y .nvmem2) si el perfil del port aun no los tiene.
void import_saves(const fs::path& root, const fs::path& rom_dir, std::vector<std::string>* log) {
    auto note = [&](const std::string& s) { if (log) log->push_back(s); };
    std::vector<fs::path> dirs = {rom_dir, root / "roms", root, rom_dir / "nvram"};
    if (lower(utf8(rom_dir.filename())) == "roms") dirs.push_back(rom_dir.parent_path() / "nvram");
    dirs.push_back(root / "nvram");
    std::error_code ec;
    fs::create_directories(root / "saves", ec);
    struct Item { const char* suffix; const char* dest; std::size_t size; };
    for (const Item it : {Item{"kofxi.zip.nvmem", "console.bin", kSram}, Item{"kofxi.zip.nvmem2", "aw_bios_flash.bin", kMedia}}) {
        const fs::path dest = root / "saves" / it.dest;
        if (fs::exists(dest, ec)) { note(std::string("guardado existente: se conserva ") + it.dest); continue; }
        fs::path src;
        for (const auto& d : dirs) if (src.empty()) src = find_in(d, it.suffix);
        if (src.empty()) continue;
        std::vector<std::uint8_t> data;
        if (!read_file(src, data) || data.size() != it.size) { note(std::string("se ignora ") + it.suffix + ": tamano inesperado"); continue; }
        if (it.size == kMedia) {
            std::vector<std::uint8_t> bios;
            if (!find_bios(dirs, bios)) { note("se ignora kofxi.zip.nvmem2: falta awbios.zip (bios0.ic23) junto a la ROM"); continue; }
            data.insert(data.begin(), bios.begin(), bios.begin() + kMedia);
        }
        if (write_file(dest, data.data(), data.size())) note(std::string("guardado de Flycast importado: ") + it.dest);
    }
}

}  // namespace

std::string kofxi_sha256_hex(const std::uint8_t* data, std::size_t size) {
    Sha256 s;
    s.update(data, size);
    return s.hex();
}

bool kofxi_prepare_needed(const fs::path& root) {
    std::error_code ec;
    if (!fs::is_regular_file(root / "config/extracted/kofxi_payload.bin", ec)) return true;
    for (const auto& c : kKofxiChips)
        if (fs::file_size(root / "data" / (std::string(c.name) + ".dec"), ec) != c.size || ec) return true;
    return false;
}

fs::path kofxi_prepare_find_rom(const fs::path& root) {
    for (const fs::path& d : {root / "roms", root}) {
        if (const auto z = find_in(d, "kofxi.zip"); !z.empty()) return z;
        if (!find_in(d, kKofxiChips[0].name).empty()) return d;
    }
    return {};
}

bool kofxi_prepare(const fs::path& source_in, const fs::path& root, std::string& error,
                   std::vector<std::string>* log, const KofxiPrepareProgress& progress,
                   const KofxiChip* chips, std::size_t count) {
    std::error_code ec;
    fs::path source = source_in;
    if (fs::is_regular_file(source, ec) && lower(utf8(source.extension())) != ".zip") source = source.parent_path();
    const bool is_zip = fs::is_regular_file(source, ec);
    Zip zip;
    if (is_zip && !zip.open(source, error)) return false;
    if (!is_zip && !fs::is_directory(source, ec)) { error = "No se encontró " + utf8(source) + "."; return false; }

    const fs::path data_dir = root / "data", ext_dir = root / "config" / "extracted";
    fs::create_directories(data_dir, ec);
    fs::create_directories(ext_dir, ec);
    if (ec) { error = "No se pudo crear la carpeta data o config\\extracted."; return false; }

    const int total = int(count) + 1;
    std::vector<std::pair<fs::path, fs::path>> ready;  // temporal -> destino
    auto discard = [&] { for (auto& r : ready) fs::remove(r.first, ec); };
    std::unique_ptr<AwCrypto> crypto;
    std::vector<std::uint8_t> raw, dec;
    for (std::size_t i = 0; i < count; ++i) {
        const KofxiChip& c = chips[i];
        if (progress) progress(int(i), total, std::string("Verificando ") + c.name);
        if (is_zip) {
            const ZipEntry* hit = nullptr;
            int hits = 0;
            for (const auto& e : zip.entries())
                if (e.name == lower(c.name) && e.usize == c.size) { hit = &e; ++hits; }
            if (hits != 1) {
                const std::string zip_name = utf8(source.filename());
                if (hits) error = zip_name + " trae " + c.name + " repetido.";
                else if (i == 0) error = zip_name + " no es la ROM de KOF XI (no tiene " + c.name + ").";
                else error = zip_name + " está incompleto: le falta " + c.name + ".";
                discard();
                return false;
            }
            if (!zip.read(*hit, raw, error)) { discard(); return false; }
        } else {
            const fs::path p = find_in(source, c.name);
            if (p.empty() || !read_file(p, raw) || raw.size() != c.size) {
                error = std::string("En la carpeta ") + utf8(source) + " falta " + c.name + " (" +
                        std::to_string(c.size) + " bytes).";
                discard();
                return false;
            }
        }
        if (kofxi_sha256_hex(raw.data(), raw.size()) != c.sha256) {
            error = std::string(c.name) + " no coincide con la ROM de KOF XI que usa este juego (es otra versión o está dañado).";
            discard();
            return false;
        }
        if (!crypto) crypto = std::make_unique<AwCrypto>(kKey);
        dec.resize(raw.size());
        crypto->decrypt(raw.data(), dec.data(), raw.size(), c.offset / 2);
        if (kofxi_sha256_hex(dec.data(), dec.size()) != c.sha256_dec) {
            error = std::string(c.name) + ": el resultado no coincide con la referencia.";
            discard();
            return false;
        }
        const fs::path tmp = data_dir / (std::string(c.name) + ".dec.tmp");
        if (!write_file(tmp, dec.data(), dec.size())) { error = "No se pudo escribir en la carpeta data (¿falta espacio en el disco?)."; discard(); return false; }
        ready.emplace_back(tmp, data_dir / (std::string(c.name) + ".dec"));
        if (i == 0) {
            if (dec.size() < kPayloadOffset + kPayloadSize) { error = "El primer chip es demasiado corto."; discard(); return false; }
            const fs::path ptmp = ext_dir / "kofxi_payload.bin.tmp";
            if (!write_file(ptmp, dec.data() + kPayloadOffset, kPayloadSize)) { error = "No se pudo escribir en config\\extracted."; discard(); return false; }
            ready.emplace_back(ptmp, ext_dir / "kofxi_payload.bin");
        }
    }
    if (progress) progress(int(count), total, "Guardando");
    for (auto& r : ready) {
        fs::remove(r.second, ec);  // en Windows, rename no siempre reemplaza un archivo existente
        fs::rename(r.first, r.second, ec);
        if (ec) { error = "No se pudo guardar " + utf8(r.second.filename()) + " (¿hay otra copia del juego abierta?)."; discard(); return false; }
    }
    import_saves(root, is_zip ? source.parent_path() : source, log);
    const std::string flag = "KOF XI Atomiswave AX3201. Ocho chips verificados.\n";
    write_file(data_dir / "prepared.flag", reinterpret_cast<const std::uint8_t*>(flag.data()), flag.size());
    if (log) log->push_back("ocho chips verificados y preparados");
    if (progress) progress(total, total, "Listo");
    return true;
}
