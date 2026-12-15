// Prueba del registro de cuadros con una RAM sintetica: un golpe de P1 de 4 cuadros de arranque, 2 activos
// y 10 de recuperacion; P2 queda 15 cuadros en reaccion desde el primer activo. Esperado: arranque 4,
// activo 2, recuperacion 10, rival aturdido 15 y ventaja +3 (P1 libre en el cuadro 17, P2 en el 20).
// Luego un golpe al aire con dos tramos activos y uno bloqueado con desventaja.
#include "kofxi_framedata.h"

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <vector>

static std::uint32_t g_sig = 0x0303;
std::uint32_t kofxi_match_signature(const unsigned char*) { return g_sig; }
const char* kofxi_char_name(unsigned id) { return id == 5 ? "Kyo" : ""; }

namespace {

std::vector<unsigned char> ram(16u << 20);
constexpr std::uint32_t kObj[2] = {0x500000u, 0x501000u};

void w8(std::uint32_t a, unsigned v) { ram[a] = static_cast<unsigned char>(v); }
void w16(std::uint32_t a, unsigned v) { w8(a, v & 0xFF); w8(a + 1, (v >> 8) & 0xFF); }
void w32(std::uint32_t a, std::uint32_t v) { w16(a, v & 0xFFFF); w16(a + 2, v >> 16); }

void setup() {
    std::memset(ram.data(), 0, ram.size());
    for (unsigned id = 0x20; id <= 0x60; ++id) w8(0x12C114 + id, 8);  // cajas de ataque
    for (unsigned id = 1; id <= 6; ++id) w8(0x12C114 + id, 1);        // cuerpo
    for (unsigned s = 0; s < 2; ++s) {
        w32(0x217FD0 + 4 * s, 0x8C000000u | kObj[s]);
        w32(kObj[s] + 0xDC, 0x100u | s);  // jugador, lado s, miembro 0
        w8(kObj[s] + 0xEA, s == 0 ? 5 : 7);
        w8(kObj[s] + 0x314 + 0 * 10 + 4, 0x21);  // caja 0: ataque
        w8(kObj[s] + 0x314 + 2 * 10 + 4, 0x01);  // caja 2: cuerpo
        w16(0x27CB54 + s * 0x1F8 + 0x150 + 4, 112);
    }
}

void set(unsigned side, unsigned action, bool attack_live) {
    w16(kObj[side] + 0xEC, action);
    w8(kObj[side] + 0x39E, (attack_live ? 1u : 0u) | 4u);  // la caja de cuerpo siempre viva
}

int failures = 0;
void expect(bool ok, const char* what) {
    std::printf("%s %s\n", ok ? "OK " : "MAL", what);
    if (!ok) ++failures;
}

}  // namespace

int main() {
    setup();
    // Lectura y clasificacion.
    set(0, 95, false);
    FdActor a = kofxi_fd_read_actor(ram.data(), 0);
    expect(a.valid && a.char_id == 5 && a.action == 95 && !a.attack_box, "lee el personaje de P1");
    expect(kofxi_fd_classify(a, false) == FdPhase::Startup, "golpe sin caja = arranque");
    expect(kofxi_fd_classify(a, true) == FdPhase::Recovery, "golpe sin caja despues del activo = recuperacion");
    set(0, 95, true);
    a = kofxi_fd_read_actor(ram.data(), 0);
    expect(a.attack_box && kofxi_fd_classify(a, false) == FdPhase::Active, "caja de ataque viva = activo");
    set(1, 305, false);
    expect(kofxi_fd_classify(kofxi_fd_read_actor(ram.data(), 1), false) == FdPhase::Hit, "accion 305 = golpeado");
    set(1, 48, false);
    expect(kofxi_fd_classify(kofxi_fd_read_actor(ram.data(), 1), false) == FdPhase::Guard, "accion 48 = bloqueo");
    set(1, 0, false);
    expect(kofxi_fd_classify(kofxi_fd_read_actor(ram.data(), 1), false) == FdPhase::Free, "accion 0 = neutro");
    set(1, 39, false);
    expect(kofxi_fd_classify(kofxi_fd_read_actor(ram.data(), 1), false) == FdPhase::Guard, "accion 39 = bloqueo");
    set(1, 27, false);
    expect(kofxi_fd_classify(kofxi_fd_read_actor(ram.data(), 1), false) == FdPhase::Move, "accion 27 = rodada");
    set(1, 294, false);
    expect(kofxi_fd_classify(kofxi_fd_read_actor(ram.data(), 1), false) == FdPhase::Other, "accion 294 = otra");
    set(1, 256, false);
    expect(kofxi_fd_classify(kofxi_fd_read_actor(ram.data(), 1), false) == FdPhase::None,
           "accion 256 = inicio de ronda: sin fase (0.9.15, el medidor no arranca)");

    // Seguimiento con el registro completo (archivos en una carpeta temporal).
    const std::string dir = "build_framedata_out";
    std::filesystem::remove_all(dir);
    kofxi_framedata_enable(dir);
    const std::uint16_t held[2] = {0, 0};
    std::uint64_t f = 0;
    auto frame = [&]() { kofxi_framedata_frame(ram.data(), ++f, held); };
    set(0, 0, false);
    set(1, 0, false);
    frame();  // cuadro neutro
    // Golpe 1: 4 arranque, 2 activo, 10 recuperacion; P2 15 cuadros golpeado desde el primer activo.
    for (unsigned t = 1; t <= 25; ++t) {
        if (t <= 4) set(0, 95, false);
        else if (t <= 6) set(0, 95, true);
        else if (t <= 16) set(0, 95, false);
        else set(0, 0, false);
        set(1, (t >= 5 && t <= 19) ? 305 : 0, false);
        frame();
    }
    // Golpe 2 al aire: 3 arranque, 2 activo, 2 sin caja, 1 activo, 5 recuperacion.
    const bool live2[13] = {0, 0, 0, 1, 1, 0, 0, 1, 0, 0, 0, 0, 0};
    for (unsigned t = 0; t < 13; ++t) { set(0, 98, live2[t]); frame(); }
    set(0, 0, false);
    frame();
    frame();
    // Golpe 3 bloqueado: 2 arranque, 1 activo, 12 recuperacion; P2 bloquea 8 cuadros -> ventaja -5.
    for (unsigned t = 1; t <= 20; ++t) {
        if (t <= 2) set(0, 94, false);
        else if (t == 3) set(0, 94, true);
        else if (t <= 15) set(0, 94, false);
        else set(0, 0, false);
        set(1, (t >= 3 && t <= 10) ? 48 : 0, false);
        frame();
    }
    // Golpe 4: P2 se pone en guardia ante el arranque (guardia por cercania), salta y recibe el golpe.
    // Debe contar como golpe, no como bloqueo.
    for (unsigned t = 1; t <= 30; ++t) {
        if (t <= 6) set(0, 95, false);
        else if (t <= 8) set(0, 95, true);
        else if (t <= 18) set(0, 95, false);
        else set(0, 0, false);
        set(1, t <= 3 ? 51 : t <= 6 ? 10 : (t <= 24 ? 305 : 0), false);
        frame();
    }
    // Golpe 5 con pausa por impacto (como el LK de pie de Kyo): 4 arranque, 1 activo, contacto con la cuenta
    // del atacante en 6 (7 cuadros congelados con la caja viva), 3 activos mas y 5 de recuperacion.
    set(1, 0, false);
    frame();
    for (unsigned t = 1; t <= 40; ++t) {
        unsigned hs = (t >= 6 && t <= 11) ? 12 - t : 0;  // 6,5,4,3,2,1 en los cuadros 6..11; 0 en el 12
        w8(kObj[0] + 0x57D, hs);
        if (t <= 4) set(0, 97, false);
        else if (t <= 15) set(0, 97, true);  // 1 + 7 de pausa + 3
        else if (t <= 20) set(0, 97, false);
        else set(0, 0, false);
        set(1, (t >= 6 && t <= 26) ? 305 : 0, false);
        frame();
    }
    // Golpe 6, el caso real del HP agachado de Kyo: empieza con el rival todavia aturdido por el golpe anterior
    // (4 cuadros), el rival se libera 2, el golpe conecta en el cuadro 8 con pausa 9 (atacante) y 11 (rival).
    // Atacante: 6 arranque, activo 1 + 5 tras la pausa, 20 de recuperacion, libre en el 43. Rival congelado
    // del 8 al 19, aturdido sin pausa del 20 al 38 (19 cuadros), libre en el 39: ventaja -4.
    w8(kObj[0] + 0x57D, 0);
    set(0, 0, false);
    set(1, 305, false);
    frame();
    for (unsigned t = 1; t <= 45; ++t) {
        w8(kObj[0] + 0x57D, (t >= 8 && t <= 16) ? 17 - t : 0);  // 9..1, 0 en el 17
        w8(kObj[1] + 0x57D, (t >= 8 && t <= 18) ? 19 - t : 0);  // 11..1, 0 en el 19
        if (t <= 6) set(0, 96, false);
        else if (t <= 22) set(0, 96, true);
        else if (t <= 42) set(0, 96, false);
        else set(0, 0, false);
        set(1, t <= 4 ? 305 : t <= 7 ? 0 : t <= 38 ? 305 : 0, false);
        frame();
    }
    g_sig = 0x0101;  // fin de la pelea
    frame();
    kofxi_framedata_close();

    std::string summary;
    for (const auto& e : std::filesystem::directory_iterator(dir))
        if (e.path().filename().string().rfind("resumen-", 0) == 0) {
            std::ifstream in(e.path());
            std::stringstream ss;
            ss << in.rdbuf();
            summary = ss.str();
        }
    std::printf("---- resumen ----\n%s-----------------\n", summary.c_str());
    expect(summary.find("Kyo  accion 95: arranque 5  activo 2  recuperacion 10  total 16  | golpe, rival aturdido 15  ventaja +3") != std::string::npos,
           "golpe 1: arranque 5, activo 2, recuperacion 10, aturdido 15, ventaja +3");
    expect(summary.find("accion 98: arranque 4  activo 2(2)1  recuperacion 5  total 13  | al aire") != std::string::npos,
           "golpe 2: dos tramos activos con 2 cuadros entre ellos, al aire");
    expect(summary.find("accion 94: arranque 3  activo 1  recuperacion 12  total 15  | bloqueo, rival aturdido 8  ventaja -6") != std::string::npos,
           "golpe 3: bloqueado, ventaja -6 (cuadro de solo guardia)");
    expect(summary.find("accion 95: arranque 7  activo 2  recuperacion 10  total 18  | golpe, rival aturdido 18  ventaja +6") != std::string::npos,
           "golpe 4: la guardia por cercania antes del contacto no cuenta como bloqueo");
    expect(summary.find("accion 97: arranque 5  activo 4  recuperacion 5  total 13  (pausa 7)  | golpe") != std::string::npos,
           "golpe 5: la pausa por impacto no cuenta como activo (11 con la caja viva = 4 + 7 de pausa)");
    expect(summary.find("accion 96: arranque 7  activo 6  recuperacion 20  total 32  (pausa 10)  | golpe, rival aturdido 19  ventaja -4") != std::string::npos,
           "golpe 6: el aturdimiento del golpe anterior no es el contacto; ventaja -4");
    expect(summary.find("fin de la pelea") != std::string::npos, "marca el fin de la pelea");
    for (const auto& e : std::filesystem::directory_iterator(dir))
        if (e.path().filename().string().rfind("actores-", 0) == 0) {
            const auto size = std::filesystem::file_size(e.path());
            // 1 + 25 + 15 + 20 + 30 + 1 + 40 + 1 + 45 cuadros de pelea = 61 registros de 4092 bytes y la cabecera
            expect(size == 12 + 178u * (4092u + 0x254u), "volcado binario: un registro por cuadro de pelea");
        }
    std::filesystem::remove_all(dir);
    // Visor de cajas: Kyo parado (valores reales del volcado): cuerpo en la caja 3, centro (-4, 44), medio
    // tamano 20 x 44; con el personaje en x 1240, y 672 y la camara en (900, 224) queda en x 292..372,
    // y 272..448 (los pies en el suelo, y 448 de 480). Mirando a la izquierda, el centro se refleja (x 308..388).
    {
        FdActor k[2];
        k[0].valid = true; k[0].x = 1240; k[0].y = 672; k[0].facing = 2; k[0].mask = 1u << 3;
        k[0].box_x[3] = -4; k[0].box_y[3] = 44; k[0].box_w[3] = 20; k[0].box_h[3] = 44; k[0].box_cat[3] = 1;
        k[0].box_x[0] = 64; k[0].box_y[0] = 68; k[0].box_w[0] = 32; k[0].box_h[0] = 12; k[0].box_cat[0] = 8;  // apagada
        k[0].box_x[6] = 0; k[0].box_y[6] = 40; k[0].box_w[6] = 17; k[0].box_h[6] = 40;                      // empuje
        k[1] = k[0];
        k[1].facing = 0;
        k[1].mask = (1u << 3) | 1u;  // con la caja de ataque viva
        const FdBoxView v = kofxi_fd_boxes(k, 900, 224);
        const FdBox& b = v.box[0][0];
        expect(v.count[0] == 2 && b.kind == FdBoxKind::Hurt && b.x0 == 292 && b.x1 == 372 && b.y0 == 272 && b.y1 == 448,
               "cajas: cuerpo de Kyo en pantalla");
        expect(v.box[0][1].kind == FdBoxKind::Push && v.box[0][1].y1 == 448, "cajas: empuje desde el suelo");
        expect(v.count[1] == 3 && v.box[1][0].kind == FdBoxKind::Attack && v.box[1][0].x1 == 340 - 128 + 64 &&
               v.box[1][1].x0 == 308 && v.box[1][1].x1 == 388, "cajas: mirando a la izquierda se reflejan");
        expect(v.pivot[0] && v.pivot_x[0] == 340 && v.pivot_y[0] == 448, "cajas: origen del personaje");
    }
    // 0.9.15: un proyectil de P2 (plaza 3 del registro en equipo + 0x100): la tarea de control apunta en +16 al
    // objeto, con una caja de ataque viva (caja 1, id 0x30) de centro (10, 8) y medio tamano 12 x 6, mirando a la
    // izquierda; objeto en (1100, 600) con la camara en (900, 224): origen en (200, 376), caja en x 156..204, y 348..372.
    {
        setup();
        const std::uint32_t team2 = 0x27CB54u + 0x1F8u, ctl = 0x600000u, obj = 0x601000u;
        w32(team2 + 0x100u + 3 * 4, 0x8C000000u | ctl);
        w32(ctl + 16, 0x8C000000u | obj);
        w16(obj, 1100); w16(obj + 2, 600); w8(obj + 0x8C, 0);
        w8(obj + 0x39E, 1u << 1);
        const std::uint32_t bo = obj + 0x314 + 10;
        w16(bo, 10); w16(bo + 2, 8); w8(bo + 4, 0x30); w8(bo + 7, 12); w8(bo + 8, 6);
        FdBoxView v;
        kofxi_fd_object_boxes(ram.data(), 900, 224, v);
        expect(v.more == 1 && v.more_box[0].kind == FdBoxKind::Attack && v.more_box[0].x0 == 156 &&
                   v.more_box[0].x1 == 204 && v.more_box[0].y0 == 348 && v.more_box[0].y1 == 372,
               "proyectil: caja de ataque en pantalla");
        expect(v.more_pivots == 1 && v.more_px[0] == 200 && v.more_py[0] == 376, "proyectil: su origen");
        w8(obj + 0x39E, 0);
        FdBoxView none;
        kofxi_fd_object_boxes(ram.data(), 900, 224, none);
        expect(none.more == 0 && none.more_pivots == 0, "proyectil sin cajas vivas: nada");
    }
    // Medidor en pantalla.
    {
        FdMeter m;
        auto run = [&](FdPhase p1, FdPhase p2, bool f1, bool f2, unsigned n) {
            const FdPhase ph[2] = {p1, p2};
            const bool fz[2] = {f1, f2};
            for (unsigned i = 0; i < n; ++i) m.step(ph, fz, {});
        };
        using P = FdPhase;
        run(P::Free, P::Free, false, false, 5);  // neutro: no empieza
        expect(m.view().count == 0, "medidor: en neutro no empieza");
        run(P::Startup, P::Free, false, false, 4);
        run(P::Active, P::Free, false, false, 1);
        run(P::Active, P::Hit, true, true, 7);    // pausa de los dos: no avanza
        run(P::Active, P::Hit, false, true, 2);   // el rival sigue congelado 2 cuadros mas
        run(P::Active, P::Hit, false, false, 1);
        run(P::Recovery, P::Hit, false, false, 3);
        run(P::Free, P::Hit, false, false, 2);
        run(P::Free, P::Free, false, false, 25);  // se detiene y recorta la cola en neutro
        const FdMeterView& v = m.view();
        const std::string c1(v.cell[0], v.count), c2(v.cell[1], v.count);
        std::printf("medidor P1 %s\nmedidor P2 %s\n", c1.c_str(), c2.c_str());
        expect(c1 == "SSSSAAAARRRNN" && c2 == "NNNNNhhHHHHHH", "medidor: casillas sin la pausa y sin la cola en neutro");
        run(P::Startup, P::Free, false, false, 100);
        expect(m.view().count == kFdMeterCells, "medidor: lleno, corre hacia la izquierda");
        m.out_of_fight();
        expect(!m.view().visible, "medidor: fuera de la pelea no se ve");
    }
    std::printf(failures ? "\nregistro de cuadros: %d fallas\n" : "\nregistro de cuadros: todo bien\n", failures);
    return failures ? 1 : 0;
}
