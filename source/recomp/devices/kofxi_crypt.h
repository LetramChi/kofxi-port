// Cifrado de la partida en red (0.9.17), con Monocypher (third_party/monocypher, BSD-2 / CC0).
//
// La sala intercambia claves publicas X25519 nuevas en cada sesion (en HELLO y WELCOME). De la clave
// compartida, las dos publicas y, si el invitado entro con el codigo de internet, el codigo, sale la
// clave de la sesion; cada lado prueba que llego a la misma (DONE y GO llevan una etiqueta). Despues
// todo lo que va entre los dos jugadores (GekkoNet, avisos y despedidas) viaja cifrado y autenticado
// con XChaCha20-Poly1305: un paquete falso, danado o repetido se descarta. Solo toca la red: la
// simulacion, el estado y las repeticiones no cambian.
#pragma once
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// Bytes al azar del sistema (BCryptGenRandom, getrandom o arc4random). false si no hay.
bool kofxi_crypt_random(void* out, std::size_t n);

struct KofxiKeyPair {
    std::uint8_t secret[32];
    std::uint8_t pub[32];
};
bool kofxi_crypt_keypair(KofxiKeyPair& kp);
// Clave de la sesion. psk: el codigo de internet si el invitado entro con el (vacio por la red local o
// por IP). false si la publica del otro lado no sirve (punto de orden bajo: clave compartida en cero).
bool kofxi_crypt_session_key(const std::uint8_t my_secret[32], const std::uint8_t their_pub[32],
                             const std::uint8_t host_pub[32], const std::uint8_t guest_pub[32], const std::string& psk,
                             std::uint8_t key[32]);
// Etiqueta de confirmacion: cada lado demuestra que tiene la misma clave sin mostrarla.
void kofxi_crypt_tag(const std::uint8_t key[32], const char* label, std::uint8_t tag[16]);
bool kofxi_crypt_tag_ok(const std::uint8_t key[32], const char* label, const std::uint8_t tag[16]);
std::string kofxi_crypt_hex(const std::uint8_t* p, std::size_t n);
bool kofxi_crypt_unhex(const std::string& text, std::uint8_t* out, std::size_t n);
void kofxi_crypt_wipe(void* p, std::size_t n);

// Canal cifrado entre los dos jugadores. Paquete: "KXE1", contador (8, little endian), texto cifrado y
// MAC (16): 28 bytes mas que el original. El contador es el nonce: nunca se repite en una sesion.
class KofxiChannel {
public:
    static constexpr std::size_t kOverhead = 28;
    void set(const std::uint8_t key[32], bool host);
    bool on() const { return on_; }
    // Seguro desde varios hilos (el contador es atomico).
    void seal(const void* in, std::size_t n, std::vector<std::uint8_t>& out);
    // false: no es de la sesion (otra clave, danado o repetido); out queda vacio.
    bool open(const std::uint8_t* in, std::size_t n, std::vector<std::uint8_t>& out);
    static bool looks_sealed(const std::uint8_t* in, std::size_t n);
    std::uint64_t rejected() const { return rejected_; }
    std::uint64_t replayed() const { return replayed_; }

private:
    bool on_ = false;
    std::uint8_t tx_[32] = {}, rx_[32] = {};
    std::atomic<std::uint64_t> tx_ctr_{0};
    // Ventana contra repeticiones: el mayor contador recibido y cuales de los 64 anteriores llegaron.
    std::uint64_t rx_max_ = 0, rx_bits_ = 0;
    bool rx_any_ = false;
    std::uint64_t rejected_ = 0, replayed_ = 0;
};
