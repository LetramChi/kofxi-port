// Prueba de la sala (0.9.17): dos procesos se saludan por UDP local y acuerdan la clave de la partida.
//   lobby_test host <puerto> | lobby_test join <IP:PUERTO> <puerto>     (KOFXI_NET_BAD_PSK=1: invitado con otro codigo)
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <string>

#include "kofxi_net_lobby.h"

int main(int argc, char** argv) {
    if (argc < 3) return 2;
    const bool host = std::strcmp(argv[1], "host") == 0;
    std::string net = host ? "host,port=" + std::string(argv[2]) + ",delay=2,timeout=20,ft=5"
                           : "join=" + std::string(argv[2]) + ",port=" + std::string(argv[3]) + ",delay=2,timeout=20";
    if (const char* extra = std::getenv("KOFXI_LOBBY_EXTRA")) net += std::string(",") + extra;  // 0.9.22: reconexion
#ifdef _WIN32
    _putenv_s("KOFXI_NET", net.c_str());
    if (!std::getenv("KOFXI_MATCH_SERVER")) _putenv_s("KOFXI_MATCH_SERVER", "off");
#else
    setenv("KOFXI_NET", net.c_str(), 1);
    setenv("KOFXI_MATCH_SERVER", "off", 0);  // con KOFXI_MATCH_SERVER definido: por codigo (join code:XXXXXX)
#endif
    const std::string side = host ? "host" : "guest";
    std::filesystem::create_directories("saves-" + side);
    std::string error;
    if (!kofxi_net_lobby("saves-" + side, "session-" + side, error)) {
        std::printf("%s: ERROR %s | %s\n", side.c_str(), error.c_str(), kofxi_net_lobby_error_ui().c_str());
        return 1;
    }
    const std::string out = std::getenv("KOFXI_NET");
    const auto at = out.find(",key=");
    std::printf("%s: set %s\n", side.c_str(), out.find(",ft=5") != std::string::npos ? "FT5" : "casual");  // 0.9.20
    if (const auto at = out.find(",carry="); at != std::string::npos)
        std::printf("%s: carry %s\n", side.c_str(), out.substr(at + 7, out.find(',', at + 1) - at - 7).c_str());
    std::printf("%s: OK %s\n", side.c_str(), at == std::string::npos ? "(sin clave)" : out.substr(at + 1, 4 + 64).c_str());
    return 0;
}
