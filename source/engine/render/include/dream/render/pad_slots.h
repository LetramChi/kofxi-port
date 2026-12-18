// 0.9.25: mandos estables. Cada mando conserva su lugar (P1 o P2) aunque se desconecte y vuelva, y los demas no se
// mueven. Antes el port tomaba el primer mando conectado como P1 y el segundo como P2; SDL da un numero nuevo a un
// mando que vuelve, asi que quedaba al final: con dos mandos, si se cortaba el de P1, el de P2 pasaba a P1 y al volver
// el primero quedaban cambiados (y en red, el juego lee solo el mando de P1).
//
// Sin SDL, para probarlo solo (recomp/tests/test_pad_slots.cpp). La ventana le pasa la identidad de cada mando
// conectado (Window::refresh_devices) y usa lo que devuelve.
#pragma once

#include <array>
#include <string>
#include <vector>

namespace dream::render {

class PadSlots {
public:
    static constexpr unsigned kSlots = 2;
    static constexpr int kNone = -1;

    // Que paso en un lugar en la ultima llamada a assign (para el aviso en pantalla).
    enum class Change { None, Connected, Disconnected, Reconnected };

    // Un mando conectado: `id`, su identidad (numero de serie, ruta o modelo; la misma si se desconecta y vuelve);
    // `conn`, el numero de esta conexion (SDL_JoystickID: uno nuevo cada vez que se conecta).
    struct Pad {
        std::string id;
        unsigned conn = 0;
    };

    // `pads`: los mandos conectados, en el orden del sistema. Devuelve, por lugar, el indice en `pads` del mando que
    // va ahi (kNone si no hay). Reglas:
    //  1. un mando que sigue conectado (misma conexion) no cambia de lugar;
    //  2. uno que se desconecta deja su lugar reservado con su identidad;
    //  3. si vuelve (misma identidad), recupera su lugar;
    //  4. uno nuevo va al primer lugar libre, aunque este reservado (se cambio de mando, por ejemplo por la bateria;
    //     con un solo mando tiene que seguir siendo P1, que es el que se juega en red). El que vuelve despues, si su
    //     lugar ya esta ocupado, va al siguiente libre.
    // Dos mandos iguales sin numero de serie tienen la misma identidad: mientras sigan conectados los distingue la
    // conexion; si uno vuelve, toma el lugar reservado que queda.
    std::array<int, kSlots> assign(const std::vector<Pad>& pads);

    // SWAP CONTROLLERS: cambia P1 y P2 (con sus reservas).
    void swap();
    // Olvida las reservas de los lugares vacios (no los mandos conectados).
    void forget_absent();

    const std::array<Change, kSlots>& changes() const noexcept { return changes_; }
    const std::string& id(unsigned slot) const { return slot_id_[slot]; }
    bool present(unsigned slot) const noexcept { return slot < kSlots && present_[slot]; }

private:
    std::array<std::string, kSlots> slot_id_{};  // ultimo mando de cada lugar ("" si nunca hubo)
    std::array<unsigned, kSlots> slot_conn_{};
    std::array<bool, kSlots> present_{};
    std::array<Change, kSlots> changes_{};
};

}  // namespace dream::render
