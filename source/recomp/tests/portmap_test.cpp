// 0.9.21: apertura del puerto contra un router simulado (recomp/tests/fake_router.py).
#include <cstdio>
#include <cstdlib>
#include <string>

#include "kofxi_portmap.h"

int main(int argc, char** argv) {
    if (argc > 1 && std::string(argv[1]) == "close") {
        kofxi_portmap_close();
        return 0;
    }
    const unsigned short port = static_cast<unsigned short>(argc > 1 ? std::atoi(argv[1]) : 7000);
    const KofxiPortmap m = kofxi_portmap_open(port, "192.168.1.50");
    std::printf("%s|%s|%s|%u|%s\n", m.ok ? "ok" : "no", m.method.c_str(), m.external_ip.c_str(), m.external_port, m.detail.c_str());
    // 0.9.22: "keep" deja la apertura y muestra el estado que hereda el proceso de la partida; "close" (otro
    // proceso, con KOFXI_PORTMAP_STATE) la quita.
    if (argc > 2 && std::string(argv[2]) == "keep") {
        const char* st = std::getenv("KOFXI_PORTMAP_STATE");
        std::printf("state=%s\n", st ? st : "");
        return m.ok ? 0 : 1;
    }
    kofxi_portmap_close();
    return m.ok ? 0 : 1;
}
