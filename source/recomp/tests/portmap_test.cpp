// 0.9.21: apertura del puerto contra un router simulado (recomp/tests/fake_router.py).
#include <cstdio>
#include <cstdlib>

#include "kofxi_portmap.h"

int main(int argc, char** argv) {
    const unsigned short port = static_cast<unsigned short>(argc > 1 ? std::atoi(argv[1]) : 7000);
    const KofxiPortmap m = kofxi_portmap_open(port, "192.168.1.50");
    std::printf("%s|%s|%s|%u|%s\n", m.ok ? "ok" : "no", m.method.c_str(), m.external_ip.c_str(), m.external_port, m.detail.c_str());
    kofxi_portmap_close();
    return m.ok ? 0 : 1;
}
