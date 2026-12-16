// Cifrado de la partida en red (0.9.17): clave acordada, paquetes, repeticiones y codigo equivocado.
#include <doctest.h>

#include <cstring>
#include <string>
#include <vector>

#include "kofxi_crypt.h"

namespace {
struct Pair {
    KofxiKeyPair host{}, guest{};
    std::uint8_t kh[32] = {}, kg[32] = {};
    bool ok_h = false, ok_g = false;
    Pair(const std::string& psk_host, const std::string& psk_guest) {
        REQUIRE(kofxi_crypt_keypair(host));
        REQUIRE(kofxi_crypt_keypair(guest));
        ok_h = kofxi_crypt_session_key(host.secret, guest.pub, host.pub, guest.pub, psk_host, kh);
        ok_g = kofxi_crypt_session_key(guest.secret, host.pub, host.pub, guest.pub, psk_guest, kg);
    }
};
}  // namespace

TEST_CASE("crypt: the two sides agree on the key, and the code is part of it") {
    Pair same("QKEFYS", "QKEFYS");
    CHECK(same.ok_h);
    CHECK(same.ok_g);
    CHECK(std::memcmp(same.kh, same.kg, 32) == 0);
    std::uint8_t tag[16];
    kofxi_crypt_tag(same.kg, "kofxi guest", tag);
    CHECK(kofxi_crypt_tag_ok(same.kh, "kofxi guest", tag));
    CHECK_FALSE(kofxi_crypt_tag_ok(same.kh, "kofxi host", tag));

    Pair wrong("QKEFYS", "QKEFYT");  // el invitado no tiene el codigo
    CHECK(std::memcmp(wrong.kh, wrong.kg, 32) != 0);
    kofxi_crypt_tag(wrong.kg, "kofxi guest", tag);
    CHECK_FALSE(kofxi_crypt_tag_ok(wrong.kh, "kofxi guest", tag));

    // Una publica de orden bajo (todo ceros) no da una clave.
    KofxiKeyPair kp{};
    REQUIRE(kofxi_crypt_keypair(kp));
    std::uint8_t zero[32] = {}, key[32];
    CHECK_FALSE(kofxi_crypt_session_key(kp.secret, zero, kp.pub, zero, "", key));
}

TEST_CASE("crypt: packets go through, forged, damaged and repeated ones do not") {
    Pair p("", "");
    REQUIRE(std::memcmp(p.kh, p.kg, 32) == 0);
    KofxiChannel host, guest;
    host.set(p.kh, true);
    guest.set(p.kg, false);
    const char msg[] = "inputs of frame 120";
    std::vector<std::uint8_t> sealed, opened;
    host.seal(msg, sizeof msg, sealed);
    CHECK(sealed.size() == sizeof msg + KofxiChannel::kOverhead);
    CHECK(std::memcmp(sealed.data() + 12, msg, sizeof msg) != 0);  // no viaja en claro
    REQUIRE(guest.open(sealed.data(), sealed.size(), opened));
    CHECK(opened.size() == sizeof msg);
    CHECK(std::memcmp(opened.data(), msg, sizeof msg) == 0);

    // Repetido: se descarta.
    CHECK_FALSE(guest.open(sealed.data(), sealed.size(), opened));
    CHECK(guest.replayed() == 1);
    // El mismo lado no puede abrir lo suyo (una llave por sentido).
    std::vector<std::uint8_t> again;
    host.seal(msg, sizeof msg, again);
    CHECK_FALSE(host.open(again.data(), again.size(), opened));
    // Danado (un bit del texto, del contador o del MAC).
    for (std::size_t at : {std::size_t{5}, std::size_t{14}, again.size() - 1}) {
        std::vector<std::uint8_t> bad = again;
        bad[at] ^= 1;
        CHECK_FALSE(guest.open(bad.data(), bad.size(), opened));
    }
    CHECK(guest.open(again.data(), again.size(), opened));
    // Sin la marca, o en claro, no es de la sesion.
    CHECK_FALSE(guest.open(reinterpret_cast<const std::uint8_t*>(msg), sizeof msg, opened));

    // Fuera de orden dentro de la ventana: llega; mas de 64 atras: no.
    std::vector<std::vector<std::uint8_t>> many(80);
    for (auto& m : many) host.seal(msg, sizeof msg, m);
    CHECK(guest.open(many[79].data(), many[79].size(), opened));
    CHECK(guest.open(many[40].data(), many[40].size(), opened));
    CHECK_FALSE(guest.open(many[40].data(), many[40].size(), opened));
    CHECK_FALSE(guest.open(many[5].data(), many[5].size(), opened));

    // Otra sesion (otra clave) no abre.
    Pair other("", "");
    KofxiChannel stranger;
    stranger.set(other.kh, true);
    std::vector<std::uint8_t> fake;
    stranger.seal(msg, sizeof msg, fake);
    CHECK_FALSE(guest.open(fake.data(), fake.size(), opened));
}

TEST_CASE("crypt: hex round trip") {
    std::uint8_t k[32], back[32];
    REQUIRE(kofxi_crypt_random(k, sizeof k));
    const std::string h = kofxi_crypt_hex(k, sizeof k);
    CHECK(h.size() == 64);
    REQUIRE(kofxi_crypt_unhex(h, back, sizeof back));
    CHECK(std::memcmp(k, back, 32) == 0);
    CHECK_FALSE(kofxi_crypt_unhex("zz", back, 1));
}
