#include "aw_rom.h"

#include <cstdio>
#include <fstream>
#include <iterator>

#if !defined(_WIN32)
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace kofxi {

void SegmentRomImage::add(std::uint32_t offset, const std::uint8_t* data, std::uint32_t len,
                          std::string name) {
    segs_.push_back({offset, len, data, std::move(name)});
}

std::uint16_t SegmentRomImage::read16(std::uint32_t off) const {
    for (const Seg& s : segs_) {
        if (off >= s.off && off - s.off + 1u < s.len) {
            const std::uint8_t* p = s.data + (off - s.off);
            return static_cast<std::uint16_t>(p[0] | (p[1] << 8));
        }
    }
    return 0;
}

std::string SegmentRomImage::locate(std::uint32_t off, std::uint32_t* local) const {
    for (const Seg& s : segs_) {
        if (off >= s.off && off - s.off < s.len) {
            if (local)
                *local = off - s.off;
            return s.name;
        }
    }
    return {};
}

FileRomImage::~FileRomImage() {
#if !defined(_WIN32)
    for (Mapping& m : maps_)
        if (m.addr)
            munmap(m.addr, m.len);
#endif
}

bool FileRomImage::map_file(const std::string& path, std::uint32_t offset, std::string* err) {
    auto fail = [&](const char* what) {
        if (err)
            *err = path + ": " + what;
        return false;
    };
    std::string base = path.substr(path.find_last_of('/') + 1);
#if !defined(_WIN32)
    const int fd = ::open(path.c_str(), O_RDONLY);
    if (fd < 0)
        return fail("no se puede abrir");
    struct stat st {};
    if (::fstat(fd, &st) != 0 || st.st_size <= 0) {
        ::close(fd);
        return fail("vacio o ilegible");
    }
    void* addr = ::mmap(nullptr, static_cast<std::size_t>(st.st_size), PROT_READ, MAP_PRIVATE, fd, 0);
    ::close(fd);
    if (addr == MAP_FAILED)
        return fail("mmap fallo");
    maps_.push_back({addr, static_cast<std::size_t>(st.st_size), {}});
    add(offset, static_cast<const std::uint8_t*>(addr), static_cast<std::uint32_t>(st.st_size), base);
#else
    std::ifstream f(path, std::ios::binary);
    if (!f)
        return fail("no se puede abrir");
    Mapping m{nullptr, 0, std::vector<std::uint8_t>((std::istreambuf_iterator<char>(f)),
                                                    std::istreambuf_iterator<char>())};
    if (m.owned.empty())
        return fail("vacio o ilegible");
    maps_.push_back(std::move(m));
    add(offset, maps_.back().owned.data(), static_cast<std::uint32_t>(maps_.back().owned.size()), base);
#endif
    return true;
}

}  // namespace kofxi
