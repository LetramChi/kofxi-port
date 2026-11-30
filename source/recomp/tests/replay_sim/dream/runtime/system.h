#pragma once
#include <cstdint>
#include <vector>
namespace dream {
struct FakeMemory {
    std::vector<unsigned char> r = std::vector<unsigned char>(16u << 20);
    std::vector<std::uint8_t> f = std::vector<std::uint8_t>(128u << 10);
    unsigned char* ram() { return r.data(); }
    const unsigned char* ram() const { return r.data(); }
    std::uint8_t* flash() { return f.data(); }
};
class System {
public:
    FakeMemory memory;
    unsigned nesting = 0;
};
}
