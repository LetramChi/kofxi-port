#pragma once
// 0.9.26.1: respaldos de la placa del port (aw_bios_flash.bin y console.bin, 128 KB cada uno): AREA OTHER, LANGUAGE
// ENGLISH, DIFFICULTY 6, BLOOD ON, el resto de fabrica. Se usan siempre en red (los dos lados, sea quien sea el
// anfitrion) y en una instalacion nueva (cuando falta el archivo en saves/). Fuente: recomp/defaults/standard/.
#include <string>
#include <vector>

// which: 0 aw_bios_flash.bin, 1 console.bin.
std::vector<unsigned char> kofxi_standard_save(unsigned which);
// Escribe en `dir` los que falten (no toca los que existen). Devuelve cuantos escribio.
unsigned kofxi_install_standard_saves(const std::string& dir);
