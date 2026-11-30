#pragma once
#include <cstdint>
namespace dream { class System; }
// Enabled only by KOFXI_UNI_PROBE_DIR; sections are prepared by capture_recomp_uni.py.
void kofxi_install_uni_probe(dream::System& sys);
// Records an override entry as an event in the probe's log, so a run that activates an adapted
// function carries its own entry evidence instead of only the startup message. No-op when the
// probe is not installed (no KOFXI_UNI_PROBE_DIR / trace-only runs).
void kofxi_uni_probe_note_entry(std::uint32_t address, const char* name);
// Records a translated callee the adapted code still calls, so the runtime-dependency column of
// the matrix can be measured instead of asserted. No-op when the probe is not installed.
void kofxi_uni_probe_note_callee(std::uint32_t address, const char* name);
