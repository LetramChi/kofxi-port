#include <doctest.h>

#include <cstdlib>
#ifndef _WIN32
#include <fcntl.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

#include "kofxi_restart.h"

TEST_CASE("the command line is remembered as given") {
    char a0[] = "kofxi_boot";
    char a1[] = "--config";
    char a2[] = "ruta con espacio/kofxi.toml";
    char* argv[] = {a0, a1, a2};
    kofxi::remember_command_line(3, argv);
    const auto& cmd = kofxi::restart_command();
    REQUIRE(cmd.size() == 3);
    CHECK(cmd[0] == "kofxi_boot");
    CHECK(cmd[2] == "ruta con espacio/kofxi.toml");
    kofxi::remember_command_line(0, nullptr);
    CHECK(kofxi::restart_command().empty());
    CHECK_FALSE(kofxi::restart_process());  // sin linea de comandos no relanza nada
}

TEST_CASE("windows argument quoting follows the CRT rules") {
    CHECK(kofxi::quote_windows_arg("simple") == "simple");
    CHECK(kofxi::quote_windows_arg("") == "\"\"");
    CHECK(kofxi::quote_windows_arg("con espacio") == "\"con espacio\"");
    CHECK(kofxi::quote_windows_arg("C:\\Games\\kof xi\\") == "\"C:\\Games\\kof xi\\\\\"");
    CHECK(kofxi::quote_windows_arg("dice \"hola\"") == "\"dice \\\"hola\\\"\"");
}

TEST_CASE("restart runs the before-hook and refuses after too many consecutive restarts") {
    char a0[] = "kofxi_boot_inexistente";
    char* argv[] = {a0};
    kofxi::remember_command_line(1, argv);
    int hooked = 0;
    kofxi::set_before_restart([&] { ++hooked; });
#ifdef _WIN32
    _putenv_s("KOFXI_RESTART_COUNT", "10");
#else
    setenv("KOFXI_RESTART_COUNT", "10", 1);
#endif
    CHECK_FALSE(kofxi::restart_process());  // tope alcanzado: no hace exec ni llama al gancho
    CHECK(hooked == 0);
#ifdef _WIN32
    _putenv_s("KOFXI_RESTART_COUNT", "0");
#else
    setenv("KOFXI_RESTART_COUNT", "0", 1);
#endif
#ifndef _WIN32
    // 0.9.18: al relanzar se cierran los sockets (el puerto de la partida) pero no los pipes: el del
    // AppImage mantiene montado el juego.
    int pipe_fds[2];
    REQUIRE(::pipe(pipe_fds) == 0);
    const int sock = ::socket(AF_INET, SOCK_DGRAM, 0);
    REQUIRE(sock >= 0);
#endif
    CHECK_FALSE(kofxi::restart_process());  // ejecutable inexistente: exec falla y vuelve false
    CHECK(hooked == 1);
#ifndef _WIN32
    CHECK((::fcntl(sock, F_GETFD) & FD_CLOEXEC) != 0);
    CHECK((::fcntl(pipe_fds[1], F_GETFD) & FD_CLOEXEC) == 0);
    ::close(pipe_fds[0]);
    ::close(pipe_fds[1]);
    ::close(sock);
#endif
    kofxi::set_before_restart(nullptr);
    kofxi::remember_command_line(0, nullptr);
}

TEST_CASE("restart_game raises RestartRequested in process and stops after 10 quick restarts") {
#ifdef _WIN32
    _putenv_s("KOFXI_RESTART_EXEC", "");
#else
    unsetenv("KOFXI_RESTART_EXEC");
#endif
    int hooked = 0;
    kofxi::set_before_restart([&] { ++hooked; });
    CHECK_FALSE(kofxi::take_restart_request());
    CHECK_THROWS_AS(kofxi::restart_game(5000), kofxi::RestartRequested);  // sesion larga: reinicia
    CHECK(kofxi::take_restart_request());
    CHECK_FALSE(kofxi::take_restart_request());  // se consume una vez
    CHECK(hooked == 1);
    for (int i = 0; i < 9; ++i) CHECK_THROWS_AS(kofxi::restart_game(10), kofxi::RestartRequested);
    CHECK_FALSE(kofxi::restart_game(10));  // la decima vez seguida con sesiones cortas se rechaza
    kofxi::take_restart_request();
    kofxi::set_before_restart(nullptr);
}
