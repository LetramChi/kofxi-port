#include "player_display.h"
#include "arcade_buttons.h"
#include "portable_profile.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

namespace fs = std::filesystem;
using kofxi::desktop::ProfilePart;

int main(int argc,char** argv) {
    if (argc!=2) return 2;
    const fs::path root = fs::absolute(argv[1]), config = root/"config/kofxi.toml";
    fs::create_directories(config.parent_path());
    const std::string original =
        "[escritorio]\r\nmostrar_consola = true\r\npantalla_completa = true\r\n"
        "mostrar_overlay = false\r\narchivo_overlay = 'overlays/mi marco #2.png'\r\n"
        "[jugador]\r\nvolume = 8 # español\r\ncheat_p2_tag = false\r\n"
        "[game]\r\ntitle = 'KOF XI'\r\n[binary]\r\nentry = 0x8C010000 # original\r\n";
    std::ofstream(config,std::ios::binary) << original;
    auto fail = [](const char* why) { std::cerr << why << '\n'; return 1; };
    using Pad = kofxi::desktop::ArcadeButtons;
    for (bool back_first : {false, true}) {
        for (const auto partner : {Pad::Button::Start, Pad::Button::Shoulder}) {
            Pad pad;
            auto first = back_first ? Pad::Button::Back : partner;
            auto next = back_first ? partner : Pad::Button::Back;
            auto expected = partner == Pad::Button::Shoulder ? Pad::Action::System : Pad::Action::None;
            if (pad.change(first,true,true) != Pad::Action::None ||
                pad.change(next,true,true) != expected ||
                pad.change(next,true,true) != Pad::Action::None) return fail("menu chord");
            pad.change(first,false,true);
            pad.change(next,false,true);
            if (pad.coin(true)) return fail("chord inserted a credit");
            pad.change(Pad::Button::Back,true,true);
            pad.change(Pad::Button::Back,false,true);
            if (!pad.coin(true)) return fail("select alone did not insert a credit");
        }
    }
    {   // 0.9.17: con el menu solo en Guide (0), Select + RB no abre nada y Select sigue siendo una moneda; con 2,
        // Select + Start abre el menu.
        Pad pad;
        if (pad.change(Pad::Button::Back,true,true,0) != Pad::Action::None ||
            pad.change(Pad::Button::Shoulder,true,true,0) != Pad::Action::None) return fail("guide only chord");
        pad.change(Pad::Button::Shoulder,false,true,0);
        pad.change(Pad::Button::Back,false,true,0);
        if (!pad.coin(true)) return fail("guide only: select did not insert a credit");
        Pad start;
        start.change(Pad::Button::Back,true,true,2);
        if (start.change(Pad::Button::Start,true,true,2) != Pad::Action::System) return fail("select + start");
    }
    const auto display = kofxi::desktop::read_display(config);
    if (!display.show_console || !display.fullscreen || display.overlay_enabled ||
        display.png != root/"overlays/mi marco #2.png") return fail("display");
    if (!kofxi::desktop::store_fullscreen(config,false) || kofxi::desktop::read_display(config).fullscreen)
        return fail("windowed");
    if (!kofxi::desktop::store_profile(config,ProfilePart::system,
        "volume=7\ncheat_p2_tag=on\ncheat_time_stop=off\n")) return fail("system-write");
    if (!kofxi::desktop::store_profile(config,ProfilePart::bindings,
        "deadzone=20\n[keyboard]\na=key:X\n[keyboard2]\na=key:U\n[gamepad2]\na=\n")) return fail("bindings-write");
    if (!kofxi::desktop::store_profile(config,ProfilePart::system,
        "volume=6\ncheat_time_stop=on\n")) return fail("second-write");
    std::ifstream in(config,std::ios::binary);
    const std::string current{std::istreambuf_iterator<char>(in),{}};
    in.close();
    if (current.find("volume = 6 # español\r\n")==current.npos ||
        current.find("entry = 0x8C010000 # original\r\n")==current.npos) return fail("comments");
    if (current.find("pantalla_completa = false\r\n")==current.npos ||
        current.find("archivo_overlay = 'overlays/mi marco #2.png'")==current.npos)
        return fail("persisted display");
    const auto system = kofxi::desktop::profile_text(config,ProfilePart::system);
    const auto controls = kofxi::desktop::profile_text(config,ProfilePart::bindings);
    if (system.find("cheat_p2_tag=on")==system.npos || system.find("cheat_time_stop=on")==system.npos ||
        system.find("volume=6")==system.npos) return fail("settings");
    if (controls.find("[keyboard2]\na=key:U")==controls.npos || controls.find("[gamepad2]\na=\n")==controls.npos ||
        controls.find("deadzone=20")==controls.npos) return fail("bindings");
    if (std::distance(fs::directory_iterator(config.parent_path()),fs::directory_iterator{})!=1)
        return fail("extra file");
    std::ofstream(config,std::ios::binary) << "[broken";
    if (kofxi::desktop::store_profile(config,ProfilePart::system,"volume=5\n")) return fail("invalid TOML overwritten");
    if (kofxi::desktop::store_fullscreen(config,true)) return fail("bad profile overwritten");
    std::ofstream(config,std::ios::binary) << "[game]\nid='kofxi'\n";
    if (!kofxi::desktop::store_fullscreen(config,true) || !kofxi::desktop::read_display(config).fullscreen)
        return fail("legacy missing desktop table");
    std::cout << "PASS shortcut chords, coin tap, windowed/fullscreen, unified TOML, two players, overlay, comments, invalid file\n";
    return 0;
}
