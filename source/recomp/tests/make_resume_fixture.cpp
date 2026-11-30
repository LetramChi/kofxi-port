// Synthetic SH-4: push r8; branch to a resumable block; increment r0; return.
#include <fstream>
#include "dream/translator/emit.h"
int main(int argc, char** argv) {
    if (argc != 2) return 2;
    dream::translator::Image image;
    image.base = 0x8C010000;
    for (unsigned word : {0x2F86u, 0xA001u, 0x0009u, 0x0009u, 0x7001u, 0x000Bu, 0x0009u}) {
        image.bytes.push_back(static_cast<unsigned char>(word));
        image.bytes.push_back(static_cast<unsigned char>(word >> 8));
    }
    dream::translator::FunctionSpec fn;
    fn.entry = image.base;
    fn.end = image.base + static_cast<unsigned>(image.bytes.size());
    auto result = dream::translator::emit_unit(image, {fn}, {});
    std::ofstream out(argv[1]);
    out << result.source;
    return out ? 0 : 1;
}
