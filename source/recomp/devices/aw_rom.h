// Imagen de la placa de ROM Atomiswave, ya DESCIFRADA, direccionada como el espacio "RomPtr" de
// Flycast (core/hw/naomi/naomi_roms.cpp): cada fichero .dec vive en el offset donde Flycast lo
// carga (fmem1 en 0, mrom1 en 0x02000000, ..., mrom7 en 0x12000000). El cifrado de la placa
// depende solo de (clave, indice de palabra de 16 bits), asi que dec[byte i] == decrypt16(i/2) del
// espacio completo y no hace falta portarlo (docs/plans/plan_dream_recomp.md, fase 1).
#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace kofxi {

class RomImage {
public:
    virtual ~RomImage() = default;
    // Tamano del espacio direccionable (Flycast: RomSize; KOF XI = 0x14000000).
    virtual std::uint32_t size() const = 0;
    // Palabra de 16 bits little-endian en un offset de bytes (par, < size()). Fuera de cualquier
    // segmento devuelve 0.
    virtual std::uint16_t read16(std::uint32_t byte_off) const = 0;
    // Nombre del segmento que contiene el offset y su offset local; "" si ninguno.
    virtual std::string locate(std::uint32_t /*byte_off*/, std::uint32_t* /*local*/) const {
        return {};
    }
};

// Segmentos (offset, puntero, longitud) sobre memoria que el llamador conserva viva.
class SegmentRomImage : public RomImage {
public:
    explicit SegmentRomImage(std::uint32_t total_size) : total_(total_size) {}
    void add(std::uint32_t offset, const std::uint8_t* data, std::uint32_t len,
             std::string name = {});
    std::uint32_t size() const override { return total_; }
    std::uint16_t read16(std::uint32_t byte_off) const override;
    std::string locate(std::uint32_t byte_off, std::uint32_t* local) const override;

private:
    struct Seg {
        std::uint32_t off, len;
        const std::uint8_t* data;
        std::string name;
    };
    std::uint32_t total_;
    std::vector<Seg> segs_;
};

// Segmentos respaldados por ficheros mapeados en memoria (mmap; en Windows, leidos enteros).
class FileRomImage final : public SegmentRomImage {
public:
    explicit FileRomImage(std::uint32_t total_size) : SegmentRomImage(total_size) {}
    ~FileRomImage() override;
    // Devuelve false (y rellena err) si el fichero no existe o esta vacio.
    bool map_file(const std::string& path, std::uint32_t offset, std::string* err);

private:
    struct Mapping {
        void* addr;
        std::size_t len;
        std::vector<std::uint8_t> owned;  // solo en plataformas sin mmap
    };
    std::vector<Mapping> maps_;
};

}  // namespace kofxi
