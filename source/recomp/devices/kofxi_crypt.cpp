// Cifrado de la partida en red (0.9.17): ver kofxi_crypt.h.
#ifdef _WIN32
#define _CRT_RAND_S  // rand_s: numeros del generador seguro del sistema (RtlGenRandom)
#endif
#include "kofxi_crypt.h"

#include <cstdlib>
#include <cstring>

extern "C" {
#include "monocypher.h"
}

#if defined(__APPLE__)
#include <stdlib.h>  // arc4random_buf
#elif defined(__linux__)
#include <sys/random.h>
#endif

bool kofxi_crypt_random(void* out, std::size_t n) {
    auto* p = static_cast<std::uint8_t*>(out);
#ifdef _WIN32
    while (n) {
        unsigned int v = 0;
        if (rand_s(&v) != 0) return false;
        const std::size_t k = n < sizeof v ? n : sizeof v;
        std::memcpy(p, &v, k);
        p += k;
        n -= k;
    }
    return true;
#elif defined(__APPLE__)
    arc4random_buf(p, n);
    return true;
#else
    while (n) {
        const ssize_t got = getrandom(p, n, 0);
        if (got <= 0) return false;
        p += got;
        n -= static_cast<std::size_t>(got);
    }
    return true;
#endif
}

bool kofxi_crypt_keypair(KofxiKeyPair& kp) {
    if (!kofxi_crypt_random(kp.secret, sizeof kp.secret)) return false;
    crypto_x25519_public_key(kp.pub, kp.secret);
    return true;
}

bool kofxi_crypt_session_key(const std::uint8_t my_secret[32], const std::uint8_t their_pub[32],
                             const std::uint8_t host_pub[32], const std::uint8_t guest_pub[32], const std::string& psk,
                             std::uint8_t key[32]) {
    std::uint8_t shared[32];
    crypto_x25519(shared, my_secret, their_pub);
    std::uint8_t zero[32] = {};
    if (crypto_verify32(shared, zero) == 0) {
        crypto_wipe(shared, sizeof shared);
        return false;
    }
    // BLAKE2b con la clave compartida como llave, sobre las dos publicas y el codigo.
    std::vector<std::uint8_t> msg;
    const char label[] = "kofxi-xi net 1";
    msg.insert(msg.end(), label, label + sizeof label - 1);
    msg.insert(msg.end(), host_pub, host_pub + 32);
    msg.insert(msg.end(), guest_pub, guest_pub + 32);
    msg.push_back(static_cast<std::uint8_t>(psk.size()));
    msg.insert(msg.end(), psk.begin(), psk.end());
    crypto_blake2b_keyed(key, 32, shared, sizeof shared, msg.data(), msg.size());
    crypto_wipe(shared, sizeof shared);
    return true;
}

void kofxi_crypt_tag(const std::uint8_t key[32], const char* label, std::uint8_t tag[16]) {
    crypto_blake2b_keyed(tag, 16, key, 32, reinterpret_cast<const std::uint8_t*>(label), std::strlen(label));
}

bool kofxi_crypt_tag_ok(const std::uint8_t key[32], const char* label, const std::uint8_t tag[16]) {
    std::uint8_t want[16];
    kofxi_crypt_tag(key, label, want);
    return crypto_verify16(want, tag) == 0;
}

std::string kofxi_crypt_hex(const std::uint8_t* p, std::size_t n) {
    static const char* const d = "0123456789abcdef";
    std::string s;
    s.reserve(n * 2);
    for (std::size_t i = 0; i < n; ++i) {
        s += d[p[i] >> 4];
        s += d[p[i] & 15];
    }
    return s;
}

bool kofxi_crypt_unhex(const std::string& text, std::uint8_t* out, std::size_t n) {
    if (text.size() != n * 2) return false;
    auto val = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    };
    for (std::size_t i = 0; i < n; ++i) {
        const int hi = val(text[2 * i]), lo = val(text[2 * i + 1]);
        if (hi < 0 || lo < 0) return false;
        out[i] = static_cast<std::uint8_t>(hi << 4 | lo);
    }
    return true;
}

void kofxi_crypt_wipe(void* p, std::size_t n) { crypto_wipe(p, n); }

namespace {
constexpr std::uint8_t kMagic[4] = {'K', 'X', 'E', '1'};

void nonce_of(std::uint64_t ctr, std::uint8_t nonce[24]) {
    std::memset(nonce, 0, 24);
    for (int i = 0; i < 8; ++i) nonce[i] = static_cast<std::uint8_t>(ctr >> (8 * i));
}
}  // namespace

void KofxiChannel::set(const std::uint8_t key[32], bool host) {
    // Una llave por sentido: el mismo contador en los dos lados nunca usa la misma llave.
    std::uint8_t h2g[32], g2h[32];
    crypto_blake2b_keyed(h2g, 32, key, 32, reinterpret_cast<const std::uint8_t*>("host to guest"), 13);
    crypto_blake2b_keyed(g2h, 32, key, 32, reinterpret_cast<const std::uint8_t*>("guest to host"), 13);
    std::memcpy(tx_, host ? h2g : g2h, 32);
    std::memcpy(rx_, host ? g2h : h2g, 32);
    crypto_wipe(h2g, sizeof h2g);
    crypto_wipe(g2h, sizeof g2h);
    tx_ctr_ = 1;
    rx_max_ = rx_bits_ = 0;
    rx_any_ = false;
    on_ = true;
}

bool KofxiChannel::looks_sealed(const std::uint8_t* in, std::size_t n) {
    return n >= kOverhead && std::memcmp(in, kMagic, 4) == 0;
}

void KofxiChannel::seal(const void* in, std::size_t n, std::vector<std::uint8_t>& out) {
    const std::uint64_t ctr = tx_ctr_.fetch_add(1);
    out.resize(n + kOverhead);
    std::memcpy(out.data(), kMagic, 4);
    for (int i = 0; i < 8; ++i) out[4 + i] = static_cast<std::uint8_t>(ctr >> (8 * i));
    std::uint8_t nonce[24];
    nonce_of(ctr, nonce);
    // La cabecera (marca y contador) va autenticada como dato asociado.
    crypto_aead_lock(out.data() + 12, out.data() + 12 + n, tx_, nonce, out.data(), 12,
                     static_cast<const std::uint8_t*>(in), n);
}

bool KofxiChannel::open(const std::uint8_t* in, std::size_t n, std::vector<std::uint8_t>& out) {
    out.clear();
    if (!looks_sealed(in, n)) {
        ++rejected_;
        return false;
    }
    std::uint64_t ctr = 0;
    for (int i = 0; i < 8; ++i) ctr |= static_cast<std::uint64_t>(in[4 + i]) << (8 * i);
    // Repetido o demasiado viejo (mas de 64 atras del mayor recibido).
    if (rx_any_ && ctr <= rx_max_) {
        const std::uint64_t back = rx_max_ - ctr;
        if (back >= 64 || (rx_bits_ >> back & 1u)) {
            ++replayed_;
            return false;
        }
    }
    const std::size_t len = n - kOverhead;
    out.resize(len);
    std::uint8_t nonce[24];
    nonce_of(ctr, nonce);
    if (crypto_aead_unlock(out.data(), in + 12 + len, rx_, nonce, in, 12, in + 12, len) != 0) {
        out.clear();
        ++rejected_;
        return false;
    }
    if (!rx_any_ || ctr > rx_max_) {
        const std::uint64_t shift = rx_any_ ? ctr - rx_max_ : 64;
        rx_bits_ = shift >= 64 ? 0 : rx_bits_ << shift;
        rx_bits_ |= 1u;
        rx_max_ = ctr;
        rx_any_ = true;
    } else {
        rx_bits_ |= std::uint64_t{1} << (rx_max_ - ctr);
    }
    return true;
}
