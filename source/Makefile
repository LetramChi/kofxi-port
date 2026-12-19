PYTHON ?= python3
ROM_DIR ?= roms
ROMSET_ZIP ?= kofxi.zip
WORK_DIR ?= .
ZIP ?= kofxi_mod.zip
EXE_FILE ?= decrypted/ax3201p01.fmem1.dec

# Herramientas de recursos LZSS/PVR/MAZ/DMX
FS_DIR ?= fs_extracted
BROWSE_DIR ?= artifacts/kofxi_browse
INPUT ?=
OUTPUT ?=
SEC3_DEFAULT_ENTRIES := 0,1,2,3,4,5,6,7,8,9,10,11

# Directorios por juego
KOFNW_ROM_DIR ?= roms_kofnw
KOFNW_WORK_DIR ?= work_kofnw
KOFNW_ZIP ?= kofnw_mod.zip

NGBC_ROM_DIR ?= roms_ngbc
NGBC_WORK_DIR ?= work_ngbc
NGBC_ZIP ?= ngbc_mod.zip

.PHONY: help unpack pack repack romset quick clean clean-intermediate clean-cache clean-all verify verify-rom verify-decrypted info test viewer exe-help exe-info
.PHONY: unpack-kofnw pack-kofnw repack-kofnw unpack-ngbc pack-ngbc repack-ngbc
.PHONY: resource-help resource-info lz-decode dmx-extract dmx-pack maz-frame maz-frame-replace pvr-indexes pvr-indexes-replace pal-bank pal-bank-replace browse-extract demo-report analyze-capture uni-script-report probe-decord-pad probe-ps probe-win probe-sec1-dispatch probe-sec1-context probe-sec1-pipeline probe-sec3-writes probe-sec3-reads probe-descriptor-sec3 probe-sec3-consumers probe-sec3-getter probe-sec3-context probe-sec18-load probe-sec18-descriptor-writes resource-check resource-audit

help:
	@echo "Atomiswave ROM workflow (Makefile)"
	@echo ""
	@echo "=== KOF XI (default) ==="
	@echo "  make romset                      # kofxi.zip local -> roms/ + decrypted/ + payload"
	@echo "  make verify-rom                  # CRC32/SHA-1/SHA-256 del zip (original)"
	@echo "  make verify-decrypted            # SHA-256 de los .dec y del payload"
	@echo "  make unpack                      # ROM -> decrypted + fs_extracted"
	@echo "  make pack                        # fs_extracted -> ZIP"
	@echo "  make repack                      # unpack + pack"
	@echo ""
	@echo "=== KOF NeoWave ==="
	@echo "  make unpack-kofnw                # ROM -> work_kofnw/"
	@echo "  make pack-kofnw                  # work_kofnw/ -> kofnw_mod.zip"
	@echo "  make repack-kofnw                # unpack + pack"
	@echo ""
	@echo "=== NeoGeo Battle Coliseum ==="
	@echo "  make unpack-ngbc                 # ROM -> work_ngbc/"
	@echo "  make pack-ngbc                   # work_ngbc/ -> ngbc_mod.zip"
	@echo "  make repack-ngbc                 # unpack + pack"
	@echo ""
	@echo "=== KOF XI recompilado ==="
	@echo "  make recomp-play                 # compila y abre una ventana (RECOMP_CHEATS_FILE=ruta: cheats en caliente)"
	@echo "  make freeplay                    # Windows: flash persistente + cheats en caliente (freeplay-fresh, freeplay-cheats)"
	@echo "  make recomp-versus               # versus offline con equipos elegidos"
	@echo "  make recomp-arcade-record        # graba Arcade Mode en DreamRecomp"
	@echo "  make recomp-arcade-record-p1     # captura P1 con cheats y hashes (usa build existente; exige eventos de créditos)"
	@echo "    make recomp-arcade-record-p1 ARCADE_P1_CHEATS=time10,cpustop"
	@echo "  make recomp-report               # registra destinos sin traducir"
	@echo "  make recomp-render-build         # build con renderer (para ver frames sin ventana)"
	@echo "  make recomp-help                 # opciones de build, controles y diagnostico"
	@echo ""
	@echo "=== Web app (visor/playground) ==="
	@echo "  make webapp-dev                  # FastAPI+SQLite en http://127.0.0.1:8273 (--reload)"
	@echo "  make webapp-db                   # (re)construir data/kofxi.db desde fs_extracted"
	@echo "  make webapp-test                 # pytest de la webapp"
	@echo "  make export-viewer               # data/kofxi.db -> dist/ (sitio estatico)"
	@echo "  make publish-viewer              # export + wrangler deploy (Cloudflare)"
	@echo ""
	@echo "Variables opcionales:"
	@echo "  ROM_DIR=roms_alt WORK_DIR=. ZIP=mi_mod.zip"
	@echo "  KOFNW_ROM_DIR=... NGBC_ROM_DIR=..."
	@echo ""
	@echo "Diagnóstico:"
	@echo "  make info | make verify | make test"
	@echo ""
	@echo "Limpieza:"
	@echo "  make clean-intermediate          # borra repacked_* y decrypted_modified"
	@echo "  make clean                       # clean-intermediate + outputs principales"
	@echo "  make clean-cache                 # __pycache__ y *.pyc"
	@echo "  make clean-all                   # clean + clean-cache"
	@echo ""
	@echo "Visor sprites:"
	@echo "  make viewer                      # abre visor PAL/UNI"
	@echo ""
	@echo "EXE editor:"
	@echo "  make exe-help                    # ayuda de src/exe_editor.py"
	@echo "  make exe-info                    # info de EXE_FILE"
	@echo "  (override) EXE_FILE=decrypted/ax3201p01.fmem1.dec"
	@echo ""
	@echo "=== Recursos LZSS / PVR / MAZ / DMX ==="
	@echo "  make resource-help               # ayuda completa de la herramienta"
	@echo "  make browse-extract              # genera artifacts/kofxi_browse"
	@echo "  make demo-report                 # reporta DMB, películas y tablas de demo"
	@echo "  make uni-script-report           # desensambla Sec4/Sec6/Sec8 sin nombres inventados"
	@echo "  make resource-info INPUT=FILE    # inspecciona un recurso"
	@echo "  make lz-decode INPUT=FILE OUTPUT=FILE"
	@echo "  make lz-encode INPUT=FILE OUTPUT=FILE"
	@echo "  make dmx-extract INPUT=FILE OUTPUT=DIR"
	@echo "  make dmx-pack OUTPUT=FILE ENTRIES='ID=FILE ID=FILE ...'"
	@echo "  make maz-frame INPUT=MAZ OUTPUT=PIXELS [FRAME=N]"
	@echo "  make maz-frame-replace INPUT=MAZ OUTPUT=MAZ PIXELS=FILE [FRAME=N]"
	@echo "  make pvr-indexes INPUT=PVR OUTPUT=FILE [BLOCK=N]"
	@echo "  make pvr-indexes-replace INPUT=PVR INDEXES=FILE OUTPUT=PVR [BLOCK=N]"
	@echo "  make pal-bank INPUT=PAL OUTPUT=FILE [BANK=N]"
	@echo "  make pal-bank-replace INPUT=PAL PALETTE=FILE OUTPUT=PAL [BANK=N]"
	@echo "  make analyze-capture INPUT=decord.json  # clasifica dumps runtime"
	@echo "  make probe-decord-pad                 # captura cargas con pad virtual"
	@echo "  make probe-ps                         # captura Player Select/paleta"
	@echo "  make probe-win                        # captura recursos al forzar KO"
	@echo "  make probe-sec1-dispatch              # captura Sec1 -> intérprete (Flycast ya abierto)"
	@echo "  make probe-sec1-context               # captura clase de contexto Sec1 (Flycast ya abierto)"
	@echo "  make probe-sec1-pipeline              # lanza una captura integrada del pipeline Sec1"
	@echo "  make probe-sec3-writes                # vigila inicialización del directorio runtime Sec3"
	@echo "  make probe-sec3-reads                 # prueba lecturas runtime de cada subtabla Sec3"
	@echo "  make probe-descriptor-sec3             # vigila Character Descriptor+0x24 (getter directo Sec3)"
	@echo "  make probe-sec3-consumers              # captura entradas de lectores Sec3 aún no observados"
	@echo "  make probe-sec3-getter                 # captura selector y caller del getter directo Sec3"
	@echo "  make probe-sec3-context                # captura subíndices de callers indirectos de Sec3"
	@echo "  make probe-sec18-load                 # vigila stores Sec18 durante autoload (BASE=...)"
	@echo "  make probe-sec18-descriptor-writes    # vigila productores de descriptor antes del autoload"
	@echo "  make resource-check              # sintaxis y round-trip LZSS"
	@echo "  make resource-audit              # round-trip estructural de todo fs_extracted"

unpack:
	$(PYTHON) src/unpack.py unpack -g kofxi -d "$(ROM_DIR)" -w "$(WORK_DIR)"

pack:
	$(PYTHON) src/unpack.py pack -g kofxi -d "$(ROM_DIR)" -w "$(WORK_DIR)" -o "$(ZIP)"

repack: unpack pack

# KOF NeoWave targets
unpack-kofnw:
	$(PYTHON) src/unpack.py unpack -g kofnw -d "$(KOFNW_ROM_DIR)" -w "$(KOFNW_WORK_DIR)"

pack-kofnw:
	$(PYTHON) src/unpack.py pack -g kofnw -d "$(KOFNW_ROM_DIR)" -w "$(KOFNW_WORK_DIR)" -o "$(KOFNW_ZIP)"

repack-kofnw: unpack-kofnw pack-kofnw

# NGBC targets
unpack-ngbc:
	$(PYTHON) src/unpack.py unpack -g ngbc -d "$(NGBC_ROM_DIR)" -w "$(NGBC_WORK_DIR)"

pack-ngbc:
	$(PYTHON) src/unpack.py pack -g ngbc -d "$(NGBC_ROM_DIR)" -w "$(NGBC_WORK_DIR)" -o "$(NGBC_ZIP)"

repack-ngbc: unpack-ngbc pack-ngbc

# Prepara el set desde un zip que ya tengas en el disco: valida contra el manifiesto,
# extrae, verifica CRC32, descifra y saca el payload. No descarga nada.
romset:
	$(PYTHON) scripts/setup_romset.py --zip "$(ROMSET_ZIP)" --roms "$(ROM_DIR)" $(ROMSET_ARGS)

# Comprobacion publica: no escribe nada, solo dice si el set es el original.
#   make verify-rom ROMSET_ZIP=roms/kofxi_original.zip
verify-rom:
	$(PYTHON) scripts/verify_rom.py --zip "$(ROMSET_ZIP)"

verify-decrypted:
	$(PYTHON) scripts/verify_rom.py --decrypted decrypted

quick:
	$(PYTHON) src/main.py -d "$(ROM_DIR)" decrypt
	$(PYTHON) src/main.py -d "$(ROM_DIR)" fs-extract

info:
	$(PYTHON) src/main.py -d "$(ROM_DIR)" info

verify:
	$(PYTHON) src/main.py -d "$(ROM_DIR)" verify

test:
	$(PYTHON) src/main.py -d "$(ROM_DIR)" test

viewer:
	$(PYTHON) src/sprite_viewer.py fs_extracted

exe-help:
	$(PYTHON) src/exe_editor.py --help

exe-info:
	$(PYTHON) src/exe_editor.py "$(EXE_FILE)" info

# === Herramientas de recursos investigadas ===
resource-help:
	$(PYTHON) scripts/kofxi_resource_tool.py --help

resource-info:
	test -n "$(INPUT)" || (echo "Uso: make resource-info INPUT=archivo"; exit 2)
	$(PYTHON) scripts/kofxi_resource_tool.py info "$(INPUT)"

lz-decode:
	test -n "$(INPUT)" -a -n "$(OUTPUT)" || (echo "Uso: make lz-decode INPUT=archivo.lz OUTPUT=archivo.dec"; exit 2)
	$(PYTHON) scripts/kofxi_resource_tool.py lz-decode "$(INPUT)" "$(OUTPUT)"

lz-encode:
	test -n "$(INPUT)" -a -n "$(OUTPUT)" || (echo "Uso: make lz-encode INPUT=archivo.dec OUTPUT=archivo.lz"; exit 2)
	$(PYTHON) scripts/kofxi_resource_tool.py lz-encode "$(INPUT)" "$(OUTPUT)"

dmx-extract:
	test -n "$(INPUT)" -a -n "$(OUTPUT)" || (echo "Uso: make dmx-extract INPUT=archivo.dmx OUTPUT=directorio"; exit 2)
	$(PYTHON) scripts/kofxi_resource_tool.py dmx-extract "$(INPUT)" "$(OUTPUT)"

dmx-pack:
	test -n "$(OUTPUT)" -a -n "$(ENTRIES)" || (echo "Uso: make dmx-pack OUTPUT=archivo.dmx ENTRIES='0=uno.dec 1=dos.dec'"; exit 2)
	$(PYTHON) scripts/kofxi_resource_tool.py dmx-pack "$(OUTPUT)" $(ENTRIES)

maz-frame:
	test -n "$(INPUT)" -a -n "$(OUTPUT)" || (echo "Uso: make maz-frame INPUT=archivo.dec OUTPUT=frame.bin FRAME=0"; exit 2)
	$(PYTHON) scripts/kofxi_resource_tool.py maz-frame "$(INPUT)" "$(OUTPUT)" --frame "$(or $(FRAME),0)"

maz-frame-replace:
	test -n "$(INPUT)" -a -n "$(OUTPUT)" -a -n "$(PIXELS)" || (echo "Uso: make maz-frame-replace INPUT=archivo.dec PIXELS=frame.bin OUTPUT=archivo_edit.dec FRAME=0"; exit 2)
	$(PYTHON) scripts/kofxi_resource_tool.py maz-frame-replace "$(INPUT)" "$(PIXELS)" "$(OUTPUT)" --frame "$(or $(FRAME),0)"

pvr-indexes:
	test -n "$(INPUT)" -a -n "$(OUTPUT)" || (echo "Uso: make pvr-indexes INPUT=archivo.dec OUTPUT=indices.bin"; exit 2)
	$(PYTHON) scripts/kofxi_resource_tool.py pvr-indexes "$(INPUT)" "$(OUTPUT)" --block "$(or $(BLOCK),0)"

pvr-indexes-replace:
	test -n "$(INPUT)" -a -n "$(INDEXES)" -a -n "$(OUTPUT)" || (echo "Uso: make pvr-indexes-replace INPUT=archivo.dec INDEXES=indices.bin OUTPUT=edit.dec"; exit 2)
	$(PYTHON) scripts/kofxi_resource_tool.py pvr-indexes-replace "$(INPUT)" "$(INDEXES)" "$(OUTPUT)" --block "$(or $(BLOCK),0)"

pal-bank:
	test -n "$(INPUT)" -a -n "$(OUTPUT)" || (echo "Uso: make pal-bank INPUT=FACE.PAL OUTPUT=palette.bin BANK=0"; exit 2)
	$(PYTHON) scripts/kofxi_resource_tool.py pal-bank "$(INPUT)" "$(OUTPUT)" --bank "$(or $(BANK),0)"

pal-bank-replace:
	test -n "$(INPUT)" -a -n "$(PALETTE)" -a -n "$(OUTPUT)" || (echo "Uso: make pal-bank-replace INPUT=FACE.PAL PALETTE=palette.bin OUTPUT=FACE_edit.PAL BANK=0"; exit 2)
	$(PYTHON) scripts/kofxi_resource_tool.py pal-bank-replace "$(INPUT)" "$(PALETTE)" "$(OUTPUT)" --bank "$(or $(BANK),0)"

browse-extract:
	$(PYTHON) scripts/extract_browseable.py "$(FS_DIR)" -o "$(BROWSE_DIR)" --skip-existing

demo-report:
	$(PYTHON) scripts/report_demo_scripts.py "$(FS_DIR)" --output "artifacts/demo_scripts"

uni-script-report:
	$(PYTHON) scripts/disassemble_uni_scripts.py "$(or $(INPUT),fs_extracted/0004_0000.UNI)" --focus "$(or $(FOCUS),0004_0000.UNI)" --json "$(or $(OUTPUT),docs/research/animation/uni-script-disassembly.json)" --markdown "$(or $(REPORT),docs/research/animation/uni-script-disassembly.md)"

analyze-capture:
	test -n "$(INPUT)" || (echo "Uso: make analyze-capture INPUT=decord.json"; exit 2)
	$(PYTHON) scripts/analyze_decord_capture.py "$(INPUT)" --filesystem "$(FS_DIR)"

probe-decord-pad:
	$(PYTHON) scripts/probe_decord_with_pad.py $(if $(AUTOLOAD_STATE),--autoload-state,) $(if $(NO_INPUT),--no-input,) --output "$(or $(OUTPUT),/tmp/decord_pad.json)" --dump-dir "$(or $(DUMP_DIR),/tmp/decord_pad_dumps)"

probe-ps:
	$(PYTHON) scripts/probe_ps_runtime.py --output "$(or $(OUTPUT),/tmp/ps_runtime.json)"

probe-win:
	$(PYTHON) scripts/probe_win_runtime.py --force-win --output "$(or $(OUTPUT),/tmp/win_runtime.json)"

probe-sec1-dispatch:
	$(PYTHON) scripts/capture_sec1_script_dispatch.py --count "$(or $(COUNT),200)" --jsonl "$(or $(OUTPUT),/tmp/ash-sec1-script-dispatch.ndjson)"

probe-sec1-context:
	$(PYTHON) scripts/capture_sec1_context_class.py --count "$(or $(COUNT),200)" --jsonl "$(or $(OUTPUT),/tmp/ash-sec1-context-class.ndjson)"

probe-sec1-pipeline:
	$(PYTHON) scripts/probe_sec3_context_entries.py --slot "$(or $(SLOT),4)" --watch-interpreter --watch-sec1-pipeline --transition-input --settle "$(or $(SETTLE),8)" --window "$(or $(WINDOW),1.5)" --gdb-port "$(or $(GDB_PORT),3293)" --quiet $(if $(OUTPUT),--json-output "$(OUTPUT)",)

probe-sec3-writes:
	$(PYTHON) scripts/capture_sec3_table_writes.py --count "$(or $(COUNT),32)" $(if $(NONZERO_ONLY),--nonzero-only,) --jsonl "$(or $(OUTPUT),/tmp/sec3-table-writes.ndjson)"

probe-sec3-reads:
	$(PYTHON) scripts/probe_sec3_reads.py --slot "$(or $(SLOT),2)" --gdb-port "$(or $(GDB_PORT),3276)" --entries "$(or $(ENTRIES),$(SEC3_DEFAULT_ENTRIES))" $(if $(OUTPUT),--json-output "$(OUTPUT)",)

probe-descriptor-sec3:
	$(PYTHON) scripts/probe_descriptor_sec3.py --slot "$(or $(SLOT),2)" --gdb-port "$(or $(GDB_PORT),3281)" $(if $(OUTPUT),--json-output "$(OUTPUT)",)

probe-sec3-consumers:
	$(PYTHON) scripts/probe_sec3_consumer_entries.py --slot "$(or $(SLOT),2)" --gdb-port "$(or $(GDB_PORT),3277)" $(if $(NO_AUTOLOAD),--no-autoload,) $(if $(SETTLE),--settle "$(SETTLE)",) $(if $(TRANSITION_INPUT),--transition-input,) $(if $(TAG_INPUT),--tag-input,) $(if $(COMBAT_INPUTS),--combat-inputs,) $(if $(KO_INPUT),--ko-input,) $(if $(FORCE_WIN),--force-win,) $(if $(FORCE_ROSTER_INIT),--force-roster-init,) $(if $(WATCH_CATEGORY_CALLER),--watch-category-caller,) $(if $(WATCH_CATEGORY_RESOLVER),--watch-category-resolver,) $(if $(WATCH_INDEPENDENT_CALLERS),--watch-independent-callers,) $(if $(WATCH_ROSTER_STATE_MACHINE),--watch-roster-state-machine,) $(if $(WATCH_ROSTER_REGISTRATION),--watch-roster-registration,) $(if $(WATCH_ROSTER_SETUPS),--watch-roster-setups,) $(if $(WATCH_SCENE_DISPATCH),--watch-scene-dispatch,) $(if $(WATCH_TRANSITION_FAMILIES),--watch-transition-families,) $(if $(TRANSITION_FAMILY_ADDRESSES),--transition-family-addresses "$(TRANSITION_FAMILY_ADDRESSES)",) $(if $(FORCE_CATEGORY_SOURCE),--force-category-source "$(FORCE_CATEGORY_SOURCE)",) $(if $(ENTRIES),--entries "$(ENTRIES)",) $(if $(OUTPUT),--json-output "$(OUTPUT)",)

probe-sec3-getter:
	$(PYTHON) scripts/probe_sec3_getter_calls.py --slot "$(or $(SLOT),2)" --gdb-port "$(or $(GDB_PORT),3278)" $(if $(TRANSITION_INPUT),--transition-input,) $(if $(OUTPUT),--json-output "$(OUTPUT)",)

probe-sec3-context:
	$(PYTHON) scripts/probe_sec3_context_entries.py --slot "$(or $(SLOT),2)" --gdb-port "$(or $(GDB_PORT),3279)" $(if $(NO_AUTOLOAD),--no-autoload,) $(if $(TRANSITION_INPUT),--transition-input,) $(if $(TAG_INPUT),--tag-input,) $(if $(KO_INPUT),--ko-input,) $(if $(OUTPUT),--json-output "$(OUTPUT)",)

probe-sec18-load:
	test -n "$(BASE)" || (echo "Uso: make probe-sec18-load BASE=0x8CE52180 [SLOT=3]"; exit 2)
	$(PYTHON) scripts/capture_sec18_load.py --slot "$(or $(SLOT),3)" --base "$(BASE)" --gdb-port "$(or $(GDB_PORT),3276)" $(if $(QUIET),--quiet,) --json-output "$(or $(OUTPUT),/tmp/sec18-load.ndjson)"

probe-sec18-descriptor-writes:
	$(PYTHON) scripts/capture_sec18_descriptor_writes.py --slot "$(or $(SLOT),2)" --gdb-port "$(or $(GDB_PORT),3311)" --settle "$(or $(SETTLE),2)" --timeout "$(or $(TIMEOUT),25)" $(if $(QUIET),--quiet,) --json-output "$(or $(OUTPUT),/tmp/sec18-descriptor-writes.json)"

resource-check:
	$(PYTHON) -m py_compile src/lz_tool.py src/pvr_tool.py src/kofxi_formats.py scripts/kofxi_resource_tool.py scripts/extract_browseable.py scripts/analyze_decord_capture.py scripts/audit_resource_roundtrips.py scripts/probe_decord_with_pad.py scripts/probe_ps_runtime.py scripts/probe_win_runtime.py
	$(PYTHON) -c 'import sys; sys.path.insert(0, "src"); from lz_tool import compress_lzss, decompress_lzss; d=(b"KOFXI"*100)+bytes(range(256)); assert decompress_lzss(compress_lzss(d)) == d; print("LZSS round-trip OK")'

resource-audit:
	$(PYTHON) scripts/audit_resource_roundtrips.py "$(FS_DIR)"

clean-intermediate:
	rm -rf repacked_dec repacked_enc decrypted_modified

clean: clean-intermediate
	rm -rf decrypted fs_extracted encrypted
	rm -f kofxi_mod.zip

clean-cache:
	find . -type d -name "__pycache__" -prune -exec rm -rf {} +
	find . -type f -name "*.py[co]" -delete

clean-all: clean clean-cache

# === Web app: dev (FastAPI + SQLite) y visor estático para Cloudflare ===
.PHONY: webapp-dev webapp-db webapp-test export-viewer publish-viewer

WEBAPP_PORT ?= 8273
WEBAPP_HOST ?= 0.0.0.0

webapp-dev:
	cd webapp && uv run uvicorn kofxi_web.api.main:app --reload --host $(WEBAPP_HOST) --port $(WEBAPP_PORT)

webapp-db:
	cd webapp && uv run python -m kofxi_web.etl.build_db

webapp-test:
	cd webapp && uv run --extra dev python -m pytest

export-viewer:
	cd webapp && uv run python -m kofxi_web.etl.export_static

publish-viewer: export-viewer
	npx wrangler deploy

# === KOF XI: recompilacion estatica con DreamRecomp ===
CMAKE ?= cmake
CTEST ?= ctest
RECOMP_BUILD_DIR ?= build/recomp
RECOMP_JOBS ?= 1
RECOMP_SECONDS ?= 75
RECOMP_PRESS ?= coin@600,coin@1800,coin@3600
RECOMP_REPORT_PRESS ?= coin@600,start@660,lp@1200,hp@1320,blowback@1440,lk@1560,hk@1680,lp@1800,hp@1920,blowback@2040,lk@2160,hk@2280
RECOMP_REPORT_DIR ?= artifacts/recomp/manual
RECOMP_ARGS ?=
RECOMP_AUDIO_ARGS ?= --audio
RECOMP_CMAKE_ARGS ?=
RECOMP_CONFIG := recomp/games/kofxi/kofxi.toml
RECOMP_PAYLOAD := recomp/games/kofxi/extracted/kofxi_payload.bin
RECOMP_BOOT := $(RECOMP_BUILD_DIR)/games/kofxi/kofxi_boot
RECOMP_CONSOLE_FLASH := recomp/saves/kofxi_console_flash.bin
RECOMP_DEFAULT_CONSOLE_FLASH := recomp/defaults/kofxi_unlocked_console_flash.bin

.PHONY: recomp-help recomp-configure recomp-build recomp-play recomp-report recomp-test
.PHONY: recomp-clean recomp-distclean

recomp-help:
	@echo "make recomp-play       # compila si hace falta y abre la ventana; cerrar para salir"
	@echo "make recomp-build      # extrae el payload, configura y compila"
	@echo "make recomp-configure  # reconfigura explicitamente CMake"
	@echo "make recomp-clean      # limpia staging de parches y deja el cache de CMake"
	@echo "make recomp-distclean  # borra build/recomp completo; luego recomp-configure"
	@echo "make recomp-report     # corrida headless de 75 s con guion de seleccion y reporte"
	@echo "make recomp-test       # compila y ejecuta los tests sinteticos de KOF XI"
	@echo "make recomp-video-test # regresion de cache de texturas (Vulkan o Lavapipe)"
	@echo "make recomp-render-capture INPUT=capture-000.ta OUTPUT=artifacts/recomp/capture.ppm"
	@echo ""
	@echo "Ventana: Enter=Start, flechas, Z/X/A/S/C; 5=coin, F2=service, F3=test; F1=configuracion. Audio activado."
	@echo "  RECOMP_AUDIO_ARGS=--no-audio silencia recomp-play."
	@echo "Test Menu: SYSTEM MENU > CONFIGURATION > SYSTEM SETTINGS > SAVE&EXIT guarda AREA/LANGUAGE."
	@echo "Flash de consola: save desbloqueado por defecto; progreso persistido en recomp/saves/."
	@echo "Monedas automaticas en frames 600, 1800 y 3600. No hay limite de tiempo en ventana."
	@echo "Override: RECOMP_JOBS=1 por defecto; subir solo con margen de RAM; RECOMP_SECONDS=120 RECOMP_PRESS=coin@900"
	@echo "  RECOMP_REPORT_DIR=artifacts/recomp/otra-corrida RECOMP_ARGS='--interpret'"
	@echo "  RECOMP_BUILD_DIR=build/recomp RECOMP_CMAKE_ARGS='-DCMAKE_BUILD_TYPE=Release'"
	@echo "Docker build/test: 1 job, 1 CPU y 3 GiB máx.; variables RECOMP_DOCKER_CPUS/RECOMP_DOCKER_MEMORY_LIMIT."
	@echo "Requiere submodulo inicializado y decrypted/*.dec; ventana requiere SDL3/Vulkan/glslc."

$(RECOMP_PAYLOAD): decrypted/ax3201p01.fmem1.dec recomp/scripts/extract_payload.py
	$(PYTHON) recomp/scripts/extract_payload.py

# Only configure automatically when there is no cache. CMake's build system tracks
# subsequent source/config changes.
$(RECOMP_BUILD_DIR)/CMakeCache.txt: | $(RECOMP_PAYLOAD)
	$(CMAKE) -S recomp -B "$(RECOMP_BUILD_DIR)" -DDREAM_DEV_INTERPRETER=ON -DDREAM_WERROR=OFF $(RECOMP_CMAKE_ARGS)

recomp-configure: $(RECOMP_PAYLOAD)
	$(CMAKE) -S recomp -B "$(RECOMP_BUILD_DIR)" -DDREAM_DEV_INTERPRETER=ON -DDREAM_WERROR=OFF $(RECOMP_CMAKE_ARGS)

# Restos de builds anteriores a la consolidacion en engine/ (copias parcheadas del motor).
recomp-clean:
	rm -rf "$(RECOMP_BUILD_DIR)/boot_tree" "$(RECOMP_BUILD_DIR)/boot_tree_staging" "$(RECOMP_BUILD_DIR)/patch_src"
	@echo "Limpiados restos antiguos de $(RECOMP_BUILD_DIR); el cache de CMake se conserva."

recomp-distclean:
	rm -rf "$(RECOMP_BUILD_DIR)"
	@echo "Borrado $(RECOMP_BUILD_DIR). Vuelve a configurar con make recomp-configure."

recomp-build: $(RECOMP_PAYLOAD) $(RECOMP_BUILD_DIR)/CMakeCache.txt
	$(CMAKE) --build "$(RECOMP_BUILD_DIR)" --target kofxi_boot --parallel "$(RECOMP_JOBS)"

recomp-play: recomp-build
	mkdir -p "$(dir $(RECOMP_CONSOLE_FLASH))"
	@if [ "$(RECOMP_CONSOLE_FLASH)" = "recomp/saves/kofxi_console_flash.bin" ] && [ ! -f "$(RECOMP_CONSOLE_FLASH)" ]; then \
	  cp "$(RECOMP_DEFAULT_CONSOLE_FLASH)" "$(RECOMP_CONSOLE_FLASH)"; \
	  echo "Instalado save inicial desbloqueado en $(RECOMP_CONSOLE_FLASH)"; \
	fi
	$(if $(RECOMP_CHEATS_FILE),KOFXI_CHEATS_FILE="$(RECOMP_CHEATS_FILE)") "$(RECOMP_BOOT)" --config "$(RECOMP_CONFIG)" --window $(RECOMP_AUDIO_ARGS) --rtc-seed 1 \
	  --flash "$(RECOMP_CONSOLE_FLASH)" --dump-flash "$(RECOMP_CONSOLE_FLASH)" \
	  --press "$(RECOMP_PRESS)" $(RECOMP_ARGS)

# Diagnostic saves are separate from the interactive save. Reuse the directory to
# measure warm boots; choose a new RECOMP_REPORT_DIR for a fresh flash.
recomp-report: recomp-build
	mkdir -p "$(RECOMP_REPORT_DIR)/save"
	KOFXI_SAVE_DIR="$(abspath $(RECOMP_REPORT_DIR))/save" "$(RECOMP_BOOT)" --config "$(RECOMP_CONFIG)" \
	  --no-audio --rtc-seed 1 --max-seconds "$(RECOMP_SECONDS)" \
	  --press "$(RECOMP_REPORT_PRESS)" --report "$(RECOMP_REPORT_DIR)/report.txt" $(RECOMP_ARGS)

recomp-test: $(RECOMP_BUILD_DIR)/CMakeCache.txt
	$(CMAKE) --build "$(RECOMP_BUILD_DIR)" --target kofxi_devices_tests kofxi_resume_tests --parallel "$(RECOMP_JOBS)"
	$(CTEST) --test-dir "$(RECOMP_BUILD_DIR)" -R '^kofxi\.(devices|resume)$$' --output-on-failure

.PHONY: recomp-video-test recomp-render-capture
recomp-video-test: $(RECOMP_BUILD_DIR)/CMakeCache.txt
	$(CMAKE) --build "$(RECOMP_BUILD_DIR)" --target kofxi_texture_cache_tests --parallel "$(RECOMP_JOBS)"
	$(CTEST) --test-dir "$(RECOMP_BUILD_DIR)" -R '^kofxi\.texture_cache$$' --output-on-failure

recomp-render-capture: $(RECOMP_BUILD_DIR)/CMakeCache.txt
	@test -n "$(INPUT)" -a -n "$(OUTPUT)" || (echo "Uso: make recomp-render-capture INPUT=capture-000.ta OUTPUT=artifacts/recomp/capture.ppm"; exit 2)
	$(CMAKE) --build "$(RECOMP_BUILD_DIR)" --target kofxi_render_capture --parallel "$(RECOMP_JOBS)"
	mkdir -p "$(dir $(OUTPUT))"
	"$(RECOMP_BUILD_DIR)/kofxi_render_capture" "$(INPUT)" "$(OUTPUT)"

# Build con renderer: el que puede volcar la lista de display de un render
# (--dump-ta) y por tanto deja ver el juego sin ventana. Necesita el SDK de
# Vulkan (glslc) y SDL3; en un equipo sin GPU vale el Vulkan por software
# (lavapipe, paquete mesa-vulkan-drivers).
RECOMP_RENDER_BUILD_DIR ?= build/recomp-vk
VULKAN_GLSLC_EXECUTABLE ?=
.PHONY: recomp-render-build
recomp-render-build:
	$(CMAKE) -S recomp -B "$(RECOMP_RENDER_BUILD_DIR)" -DDREAM_DEV_INTERPRETER=ON -DDREAM_WERROR=OFF \
	  $(if $(VULKAN_GLSLC_EXECUTABLE),-DVulkan_GLSLC_EXECUTABLE=$(VULKAN_GLSLC_EXECUTABLE),) \
	  $(RECOMP_CMAKE_ARGS)
	$(CMAKE) --build "$(RECOMP_RENDER_BUILD_DIR)" --target kofxi_render_capture kofxi_boot --parallel "$(RECOMP_JOBS)"

# Offline versus launcher; pass additional options with VERSUS_ARGS.
VERSUS_ARGS ?=
.PHONY: recomp-versus recomp-arcade-record recomp-arcade-record-p1
recomp-versus: recomp-build
	$(PYTHON) scripts/run_recomp_versus.py --binary "$(RECOMP_BOOT)" $(VERSUS_ARGS)

recomp-arcade-record: recomp-build
	$(PYTHON) scripts/run_recomp_arcade.py --binary "$(RECOMP_BOOT)" --record $(ARCADE_ARGS)

# P1's longer, cheat-enabled manual recording. Deliberately uses the existing
# Mac binary (no build prerequisite); each run gets a unique output directory.
ARCADE_P1_CHEATS ?= time10,cpustop
ARCADE_P1_MAX_FRAMES ?= 24000
recomp-arcade-record-p1:
	@set -eu; \
	run="artifacts/arcade-runs/mac-p1-full-$$(date +%Y%m%dT%H%M%S)"; \
	echo "Grabación P1: $$run"; \
	echo "Cheats: $(ARCADE_P1_CHEATS)"; \
	KOFXI_CHEATS="$(ARCADE_P1_CHEATS)" \
	KOFXI_STATE_HASH="$$run/state-hash.txt" \
	KOFXI_STATE_HASH_EVERY=1 \
	KOFXI_STATE_HASH_FROM=0 \
	"$(PYTHON)" scripts/run_recomp_arcade.py --binary "$(RECOMP_BOOT)" \
	  --record --require-credit-events --out "$$run" --max-frames "$(ARCADE_P1_MAX_FRAMES)"

# --- Docker (Linux headless): compilar y ejecutar sin depender del host -----------------------
# El binario de recomp/docker se ejecuta dentro del contenedor (ruta de ROMs valida ahi).
# Ejemplos:
#   make recomp-docker-build
#   make recomp-docker-test
#   make recomp-docker-run MODE=versus FRAMES=9000 CHEATS=judge1,time10 TRACE=1
DOCKER_COMPOSE ?= docker compose -f recomp/docker/compose.yaml
MODE ?= versus
FRAMES ?= 600
CHEATS ?=
RUN_ARGS ?=
.PHONY: recomp-docker-image recomp-docker-build recomp-docker-test recomp-docker-run recomp-docker-shell

recomp-docker-image:
	$(DOCKER_COMPOSE) build build

recomp-docker-build: recomp-docker-image
	$(DOCKER_COMPOSE) run --rm build bash -lc 'set -e; \
	  test -f games/kofxi/extracted/kofxi_payload.bin || python3 scripts/extract_payload.py; \
	  cmake --preset linux-x86_64-docker; \
	  cmake --build --preset linux-x86_64-docker --target kofxi_boot --parallel "$${CMAKE_BUILD_PARALLEL_LEVEL:-1}"'

recomp-docker-test: recomp-docker-image
	$(DOCKER_COMPOSE) run --rm build bash -lc 'set -e; \
	  cmake --preset linux-x86_64-docker >/dev/null; \
	  cmake --build --preset linux-x86_64-docker --target kofxi_devices_tests --parallel "$${CMAKE_BUILD_PARALLEL_LEVEL:-1}"; \
	  /work/build/recomp-docker/kofxi_devices_tests'

# TRACE=1 deja la traza de cheats en artifacts/docker-run/cheats.csv
recomp-docker-run:
	@mkdir -p artifacts/docker-run
	KOFXI_CHEATS="$(CHEATS)" $(if $(TRACE),KOFXI_CHEAT_TRACE=/work/artifacts/docker-run/cheats.csv) \
	$(DOCKER_COMPOSE) run --rm run --config kofxi.toml --no-audio --rtc-seed 1 --unthrottled \
	  --mode $(MODE) --max-frames $(FRAMES) --report /work/artifacts/docker-run/report.txt $(RUN_ARGS)

recomp-docker-shell: recomp-docker-image
	$(DOCKER_COMPOSE) run --rm build bash

# Compila el menu del motor (engine/) con los flags estrictos del proyecto y ejecuta su prueba de
# logica (exclusiones, paginas DEBUG, dibujo).
.PHONY: recomp-docker-menu-check
recomp-docker-menu-check: recomp-docker-image
	$(DOCKER_COMPOSE) run --rm build bash -lc 'set -e; cd /work; T=engine; R=engine; \
	  INC="-I$$T/render/include -I$$R/render/include -I$$T/runtime/include -I$$R/runtime/include"; \
	  FL="-std=c++20 -O1 -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wno-sign-conversion -Werror"; \
	  g++ $$FL $$INC -c $$T/render/src/input_menu.cpp -o /tmp/im.o; \
	  g++ $$FL $$INC -c $$R/render/src/overlay.cpp -o /tmp/ov.o; \
	  g++ -std=c++20 -O1 $$INC -c $$T/render/src/input.cpp -o /tmp/in.o; \
	  g++ -std=c++20 -O1 $$INC recomp/tests/manual/test_system_menu_logic.cpp /tmp/im.o /tmp/ov.o /tmp/in.o -o /tmp/test_menu; \
	  /tmp/test_menu'

# --- Probar el juego con switches de debug y flash persistente (flujo de Windows, JUGAR-*.cmd) ----------
# El archivo de cheats se recarga solo mientras el juego corre: editalo, guardalo y los cambios se aplican
# (banderas del menu de debug con dbgN=0x.., stageN, cpustop, draw...). F2 o P abre ademas el menu del host.
#   make freeplay                          # flash persistente + cheats en caliente
#   make freeplay-fresh                    # igual, con la flash de consola y la AW desde cero
#   make freeplay FREEPLAY_CHEATS="stage5"  # cheats fijos de arranque
#   make freeplay-cheats                    # solo crea/abre el archivo de cheats
CHEATS_FILE ?= artifacts/freeplay-windows/cheats.txt
FREEPLAY_CHEATS ?=
FREEPLAY_ARGS ?=
.PHONY: freeplay freeplay-fresh freeplay-cheats debug-flags-scan

freeplay:
	$(PYTHON) scripts/run_recomp_freeplay_windows.py --cheats-file "$(CHEATS_FILE)" \
	  $(if $(FREEPLAY_CHEATS),--cheats "$(FREEPLAY_CHEATS)") $(FREEPLAY_ARGS)

freeplay-fresh:
	$(PYTHON) scripts/run_recomp_freeplay_windows.py --fresh --cheats-file "$(CHEATS_FILE)" \
	  $(if $(FREEPLAY_CHEATS),--cheats "$(FREEPLAY_CHEATS)") $(FREEPLAY_ARGS)

freeplay-cheats:
	@mkdir -p "$(dir $(CHEATS_FILE))"
	@test -f "$(CHEATS_FILE)" || cp recomp/defaults/cheats-template.txt "$(CHEATS_FILE)"
	@echo "Archivo de cheats en caliente: $(CHEATS_FILE)"

# Que bit de las banderas del menu de debug lee cada funcion (analisis estatico de la fmem1 descifrada).
debug-flags-scan:
	$(PYTHON) scripts/scan_debug_flag_readers.py

# Simulacion de las repeticiones (fase 11), nativa y sin datos del juego.
replay-sim-test:
	mkdir -p build/replay-sim/compat
	python3 recomp/cmake_compat_id.py . build/replay-sim/compat/kofxi_compat_id.h 0.0.0
	cc -O2 -w -Irecomp/third_party/miniz_kofxi -Irecomp/devices -c recomp/devices/kofxi_deflate.c -o build/replay-sim/deflate.o
	c++ -std=c++20 -O1 -Irecomp/tests/replay_sim -Irecomp/devices -Iengine/runtime/include -Ibuild/replay-sim/compat recomp/tests/test_replay_sim.cpp recomp/devices/kofxi_replay.cpp recomp/devices/kofxi_crash.cpp build/replay-sim/deflate.o -o build/replay-sim/test -lpthread
	cd build/replay-sim && ./test
.PHONY: replay-sim-test

# Informe de cierre (0.9.19, Linux y macOS): logs/startup.log y logs/crash.txt con la falla y los inputs.
crash-test:
	rm -rf build/crash-test && mkdir -p build/crash-test/compat
	python3 recomp/cmake_compat_id.py . build/crash-test/compat/kofxi_compat_id.h 0.0.0
	c++ -std=c++20 -O1 -g -Irecomp/devices -Ibuild/crash-test/compat recomp/tests/crash_test.cpp recomp/devices/kofxi_crash.cpp \
	  -lpthread -o build/crash-test/test
	cd build/crash-test && mkdir -p a b c && (cd a && ../test exit) && (cd b && ../test segv; true) && (cd c && ../test abort; true) && \
	  grep -q "hola desde stdout" a/logs/startup.log && grep -q "hola desde stderr" a/logs/startup.log && \
	  grep -q "what: SIGSEGV" b/logs/crash.txt && grep -q "^frame: 100" b/logs/crash.txt && \
	  grep -q "^70 0040 0004 00000303" b/logs/crash.txt && grep -q "stack (newest first)" b/logs/crash.txt && \
	  grep -q "crash: SIGSEGV" b/logs/startup.log && grep -q "what: SIGABRT" c/logs/crash.txt && \
	  echo "cierre: log y crash.txt ok" && cat b/logs/crash.txt | head -12
.PHONY: crash-test

# Nombres del SDK de Atomiswave (0.9.24): tabla de kofxi_sdk_names.inc y pila del juego en crash.txt.
names-test:
	rm -rf build/names-test && mkdir -p build/names-test/compat
	python3 recomp/cmake_compat_id.py . build/names-test/compat/kofxi_compat_id.h 0.0.0
	c++ -std=c++20 -O1 -g -Irecomp/devices -Iengine/runtime/include -Ibuild/names-test/compat recomp/tests/names_test.cpp \
	  recomp/devices/kofxi_names.cpp recomp/devices/kofxi_crash.cpp -lpthread -o build/names-test/test
	cd build/names-test && ./test
.PHONY: names-test

# Placa Atomiswave en nativo (0.9.25, kofxi_sdk): registros de respaldo contra la referencia de la ROM, sin la ROM.
sdk-test:
	mkdir -p build/sdk-test
	c++ -std=c++20 -O1 -g -Wall -Wextra -Irecomp/devices recomp/tests/sdk_test.cpp recomp/devices/kofxi_sdk.cpp -o build/sdk-test/test
	cd build/sdk-test && ./test
	c++ -std=c++20 -O1 -g -Wall -Wextra -Irecomp/devices recomp/tests/load_log_test.cpp recomp/devices/kofxi_sdk_loads.cpp -o build/sdk-test/loads
	cd build/sdk-test && rm -rf logs && ./loads
.PHONY: sdk-test

# Registro de cuadros (investigacion del medidor de cuadros): clasificacion y resumen con RAM sintetica.
framedata-test:
	mkdir -p build/framedata
	c++ -std=c++20 -O1 -Irecomp/devices recomp/tests/test_framedata.cpp recomp/devices/kofxi_framedata.cpp -o build/framedata/test
	cd build/framedata && ./test
	c++ -std=c++20 -O1 -Irecomp/devices recomp/tests/test_dummy.cpp recomp/devices/kofxi_dummy.cpp recomp/devices/kofxi_dummy_rec.cpp recomp/devices/kofxi_framedata.cpp -o build/framedata/dummy
	cd build/framedata && ./dummy
.PHONY: framedata-test

# Actualizacion automatica (9.9.1): JSON de GitHub e instalacion desde un zip con la forma del kit.
update-test:
	mkdir -p build/update-test
	cd build/update-test && rm -rf kit && mkdir -p kit/KOFXI_9.9.2_Windows_x64/config kit/KOFXI_9.9.2_Windows_x64/overlays kit/KOFXI_9.9.2_Windows_x64/licenses kit/KOFXI_9.9.2_Windows_x64/saves && \
	  printf 'EXE NUEVO' > kit/KOFXI_9.9.2_Windows_x64/kofxi_boot.exe && printf 'readme nuevo' > kit/KOFXI_9.9.2_Windows_x64/README.md && \
	  printf 'fabrica' > kit/KOFXI_9.9.2_Windows_x64/config/kofxi.toml && printf 'overlay fabrica' > kit/KOFXI_9.9.2_Windows_x64/overlays/kofxi.png && \
	  printf 'licencia' > kit/KOFXI_9.9.2_Windows_x64/licenses/nueva.txt && printf 'x' > kit/KOFXI_9.9.2_Windows_x64/saves/console.bin && \
	  rm -f kit.zip && cd kit && zip -qr ../kit.zip KOFXI_9.9.2_Windows_x64
	cc -O2 -w -Iengine/third_party/libchdr/deps/miniz-3.1.2 -c engine/third_party/libchdr/deps/miniz-3.1.2/miniz.c -o build/update-test/miniz.o
	c++ -std=c++20 -O1 -Irecomp/devices -Iengine/third_party/libchdr/deps/miniz-3.1.2 recomp/tests/test_update.cpp recomp/devices/kofxi_update.cpp recomp/devices/kofxi_prepare.cpp recomp/devices/kofxi_http.cpp build/update-test/miniz.o -o build/update-test/test $(if $(findstring Windows,$(OS)),,-lcurl)
	cd build/update-test && python3 -c "import sys; sys.stdout.buffer.write(b'\\x7fELF' + b'n' * 1000)" > img.bin && \
	  ./test kit.zip $$(sha256sum kit.zip | cut -d' ' -f1) $$(sha256sum img.bin | cut -d' ' -f1)
.PHONY: update-test

# Pruebas del menu F2 tal como va en Windows (KOFXI_WINDOWS_UI), sin ventana ni Vulkan (fase 9.9.2).
system-menu-test:
	mkdir -p build/system-menu-test
	c++ -std=c++20 -O1 -DKOFXI_WINDOWS_UI=1 -Iengine/render/include -Iengine/runtime/include -Iengine/third_party/doctest \
	  engine/render/src/input_menu.cpp engine/render/src/overlay.cpp engine/render/src/input.cpp engine/render/src/pad_slots.cpp \
	  recomp/tests/test_main.cpp recomp/tests/test_system_menu.cpp recomp/tests/test_controllers_order.cpp recomp/tests/test_pad_slots.cpp \
	  recomp/tests/test_screen_layout.cpp \
	  -o build/system-menu-test/test
	build/system-menu-test/test
.PHONY: system-menu-test

# Espectadores (9.9.2): transporte del estado y de los cuadros entre dos procesos por UDP local, con
# 5% de perdida de paquetes del anfitrion al espectador. No usa el juego.
spectate-test:
	mkdir -p build/spectate-test
	cc -O2 -w -Irecomp/third_party/miniz_kofxi -Irecomp/devices -c recomp/devices/kofxi_deflate.c -o build/spectate-test/deflate.o
	c++ -std=c++20 -O1 -Irecomp/devices -Ithird_party/GekkoNet/GekkoLib/include -Iengine/runtime/include \
	  recomp/tests/test_spectate.cpp recomp/devices/kofxi_spectate.cpp recomp/devices/kofxi_udp.cpp \
	  build/spectate-test/deflate.o -o build/spectate-test/test -lpthread
	cd build/spectate-test && (./test host 7211 5 > host.log 2>&1 &) && sleep 1 && \
	  { ./test watch 7211 > watch.log 2>&1; s=$$?; tail -1 watch.log; exit $$s; }
.PHONY: spectate-test

# Espectadores por codigo (9.9.2, etapa 2) contra un servidor de partidas local:
#   cd server/kofxi-match && npx wrangler dev   (en otra ventana), luego: make spectate-code-test
spectate-code-test:
	mkdir -p build/spectate-test build/spectate-code
	cc -O2 -w -Irecomp/third_party/miniz_kofxi -Irecomp/devices -c recomp/devices/kofxi_deflate.c -o build/spectate-test/deflate.o
	cc -O2 -w -c third_party/monocypher/monocypher.c -o build/spectate-test/monocypher.o
	c++ -std=c++20 -O1 -DSPECT_REAL_LOBBY -Ithird_party/monocypher -Irecomp/devices -Ithird_party/GekkoNet/GekkoLib/include -Iengine/runtime/include \
	  recomp/tests/test_spectate.cpp recomp/devices/kofxi_spectate.cpp recomp/devices/kofxi_udp.cpp \
	  recomp/devices/kofxi_net_lobby.cpp recomp/devices/kofxi_net_saves.cpp recomp/devices/kofxi_http.cpp recomp/devices/kofxi_crypt.cpp recomp/devices/kofxi_portmap.cpp \
	  build/spectate-test/deflate.o build/spectate-test/monocypher.o \
	  -o build/spectate-code/test -lpthread
	cd build/spectate-code && S=$${KOFXI_MATCH_SERVER:-http://127.0.0.1:8787} && FP=$$(./test fp 0) && \
	  H=$$(curl -s -X POST $$S/v1/host --data-urlencode name=ANFI --data-urlencode "ver=k8-$${FP%????????????????}-$${FP#????????????????}" --data-urlencode lan=127.0.0.1:7212) && \
	  C=$$(echo "$$H" | sed -n 's/^code=//p') && T=$$(echo "$$H" | sed -n 's/^token=//p') && \
	  (KOFXI_MATCH_SERVER=$$S ./test host 7212 3 $$C $$T > host.log 2>&1 &) && sleep 4 && \
	  KOFXI_MATCH_SERVER=$$S ./test watch 0 $$C | tail -1
.PHONY: spectate-code-test

# Red (0.9.17): kofxi_net.cpp, la sala y el cifrado con un juego simulado, sin el juego real. Dos procesos por
# UDP local con red simulada (40 ms, variacion 30, perdida 2 %), partida cifrada y retraso automatico distinto
# en cada lado: los dos tienen que terminar con la misma huella en cada cuadro confirmado.
GEKKO := third_party/GekkoNet/GekkoLib
net-harness-test:
	mkdir -p build/net-harness/gekko build/net-harness/compat
	python3 recomp/cmake_compat_id.py . build/net-harness/compat/kofxi_compat_id.h 0.0.0
	cc -O2 -w -c third_party/monocypher/monocypher.c -o build/net-harness/monocypher.o
	for f in $(GEKKO)/src/*.cpp; do c++ -std=gnu++20 -O1 -w -DGEKKONET_STATIC -I$(GEKKO)/include -I$(GEKKO)/include/private \
	  -I$(GEKKO)/thirdparty -I$(GEKKO)/thirdparty/asio -c $$f -o build/net-harness/gekko/$$(basename $$f .cpp).o || exit 1; done
	c++ -std=c++20 -O1 -DGEKKONET_STATIC -Irecomp/devices -Ithird_party/monocypher -I$(GEKKO)/include -Iengine/runtime/include \
	  -Ibuild/net-harness/compat recomp/tests/net_harness.cpp recomp/tests/net_harness_stubs.cpp \
	  recomp/devices/kofxi_net.cpp recomp/devices/kofxi_net_lobby.cpp recomp/devices/kofxi_net_saves.cpp recomp/devices/kofxi_http.cpp \
	  recomp/devices/kofxi_udp.cpp recomp/devices/kofxi_sdk.cpp recomp/devices/kofxi_crypt.cpp recomp/devices/kofxi_portmap.cpp build/net-harness/monocypher.o \
	  build/net-harness/gekko/*.o -lcurl -lpthread -o build/net-harness/harness
	cd build/net-harness && rm -rf logs h0.txt h1.txt && K=0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef && \
	  export KOFXI_NET_SIM=lat=40,jitter=30,loss=2 KOFXI_NET_NO_CHECKSUM=1 && \
	  (KOFXI_NET="port=7301,peer=127.0.0.1:7302,player=0,delay=1,window=8,adapt=6,key=$$K" ./harness 0 1900 h0.txt > p0.out 2>&1 &) && \
	  KOFXI_NET="port=7302,peer=127.0.0.1:7301,player=1,delay=1,window=8,adapt=2,key=$$K" timeout 90 ./harness 1 1900 h1.txt > p1.out 2>&1; \
	  sleep 4; python3 -c "import sys; a=dict(l.split() for l in open('h0.txt')); b=dict(l.split() for l in open('h1.txt')); \
	  c=[f for f in a if f in b and int(f) < 1870]; bad=[f for f in c if a[f]!=b[f]]; \
	  print('red: %d cuadros comparados, %d distintos' % (len(c), len(bad))); sys.exit(1 if bad or len(c) < 1800 else 0)" && \
	  grep -h "partida cifrada" logs/red/*.log | head -1 && grep -h "retraso automatico" logs/red/*.log && \
	  test "$$(grep -c '^chat: P2 .*HELLO [123] FROM P2?' p0.out)" = 3 && test "$$(grep -c '^chat: P1 .*HELLO [123] FROM P1?' p1.out)" = 3 && \
	  test "$$(grep '^chat: P2' p0.out | grep -o 'HELLO [123]' | tr -dc '123')" = 123 && echo "chat: 3 lineas de cada lado, una vez y en orden" && \
	  test "$$(grep -o 'LONG P2 [A-Z]*' p0.out | head -1 | wc -c)" = 101 && test "$$(grep -o 'LONG P1 [A-Z]*' p1.out | head -1 | wc -c)" = 101 && \
	  echo "chat: linea de 100 caracteres entera en los dos lados" && \
	  grep -q '^chat-state: peer typing' p1.out && grep -q '^chat-state: peer stopped' p1.out && \
	  grep -q '^chat-state: peer chat off' p0.out && ! grep -q '^chat-state: peer typing' p0.out && \
	  echo "chat: escribiendo y chat apagado llegan al otro lado" && \
	  test "$$(grep -c ': HELLO [123] FROM P[12]?' logs/red/chat_history.txt)" = 12 && echo "chat: 12 lineas en logs/red/chat_history.txt" && \
	  python3 -c "import re,sys; n=[int(re.search(r'(\d+) cargas', open(f).read()).group(1)) for f in ('p0.out','p1.out')]; \
	  print('rollback: %d y %d cargas de estado' % tuple(n)); sys.exit(0 if min(n) >= 20 else 1)"
	# 0.9.21: desincronizacion provocada. Un lado altera su estado en el cuadro 250: los dos tienen que detectarla
	# (comparan un resumen del estado cada 120 cuadros) y dejar anotado el cuadro.
	cd build/net-harness && rm -rf logs && K=0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef && \
	  export KOFXI_NET_SIM=lat=20,jitter=10,loss=1 KOFXI_NET_NO_CHECKSUM=1 KOFXI_HARNESS_CHECKSUM=1 KOFXI_HARNESS_EXPECT_DESYNC=1 && \
	  (KOFXI_HARNESS_CORRUPT=250 KOFXI_NET="port=7303,peer=127.0.0.1:7304,player=0,delay=2,window=8,ft=5,carry=7.4.3.1.1.0.3.0,key=$$K" timeout 60 ./harness 0 1500 d0.txt > d0.out 2>&1 &) && \
	  KOFXI_NET="port=7304,peer=127.0.0.1:7303,player=1,delay=2,window=8,key=$$K" timeout 60 ./harness 1 1500 d1.txt > d1.out 2>&1; \
	  sleep 2; grep -h "desincronizacion detectada" d0.out d1.out; \
	  grep -q "desincronizacion detectada" d0.out && grep -q "desincronizacion detectada" d1.out && \
	  test "$$(grep -l 'DESINCRONIZACION en el cuadro' logs/red/*.log | wc -l)" = 2 && echo "desync provocado: detectado en los dos lados" && \
	  grep -q "sigue FT5 3-1, racha 3-0, sets 1-0" d0.out && echo "reconexion: marcador, set y racha siguen en la sesion nueva"
.PHONY: net-harness-test

# 0.9.25: fin de set (SET OVER) entre dos procesos: los dos eligen NEW SET; uno sale (LEAVE); y nadie confirma (10 s).
# Los dos lados tienen que terminar con la misma decision. (0.9.25.1: sin cambio de formato en la pantalla.)
endset-test: net-harness-test
	cd build/net-harness && K=0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef && \
	  export KOFXI_NET_SIM=lat=30,jitter=10,loss=2 KOFXI_NET_NO_CHECKSUM=1 KOFXI_HARNESS_ENDSET=200 && \
	  run() { rm -rf logs e0.txt e1.txt; (KOFXI_HARNESS_ENDSET_DO="$$2" KOFXI_NET="port=7305,peer=127.0.0.1:7306,player=0,delay=2,window=8,ft=5,key=$$K" timeout 60 ./harness 0 1800 e0.txt > e0.out 2>&1 &); \
	    KOFXI_HARNESS_ENDSET_DO="$$3" KOFXI_NET="port=7306,peer=127.0.0.1:7305,player=1,delay=2,window=8,key=$$K" timeout 60 ./harness 1 1800 e1.txt > e1.out 2>&1; sleep 2; \
	    a=$$(grep -h '^endset:' e0.out); b=$$(grep -h '^endset:' e1.out); echo "$$1: P1 [$$a] P2 [$$b]"; test "$$a" = "$$4" && test "$$b" = "$$5"; } && \
	  run "los dos NEW SET" "260:new" "300:new" "endset: NEW FT5" "endset: NEW FT5" && \
	  grep -q "^newset: set nuevo" e0.out && grep -q "^newset: set nuevo" e1.out && \
	  python3 -c "import sys; a=dict(l.split() for l in open('e0.txt')); b=dict(l.split() for l in open('e1.txt')); \
	  c=[f for f in a if f in b and int(f) < 1750]; bad=[f for f in c if a[f]!=b[f]]; \
	  print('set nuevo en la misma sesion: %d cuadros comparados, %d distintos' % (len(c), len(bad))); sys.exit(1 if bad or len(c) < 1500 else 0)" && \
	  KOFXI_NET_NEWSET_RELAUNCH=1 run "NEW SET por relanzar" "260:new" "300:new" "endset: NEW FT5" "endset: NEW FT5" && \
	  run "P2 sale" "260:new" "300:leave" "endset: END why 2" "endset: END why 1" && \
	  run "nadie confirma" "" "" "endset: END why 3" "endset: END why 3" && \
	  echo "fin de set: los dos lados deciden lo mismo en los 4 casos"
	# 0.9.26: BACK TO SELECT: los dos vuelven en el mismo cuadro y siguen iguales; lo pide el anfitrion y despues
	# (0.9.26.1) el invitado.
	cd build/net-harness && K=0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef && \
	  export KOFXI_NET_SIM=lat=30,jitter=10,loss=2 KOFXI_NET_NO_CHECKSUM=1 && for who in 0 1; do \
	  rm -rf logs b0.txt b1.txt; \
	  if [ $$who = 0 ]; then B0=400; B1=; else B0=; B1=400; fi; \
	  (KOFXI_HARNESS_BACKSEL=$$B0 KOFXI_NET="port=7307,peer=127.0.0.1:7308,player=0,delay=2,window=8,ft=5,key=$$K" timeout 60 ./harness 0 1200 b0.txt > b0.out 2>&1 &); \
	  KOFXI_HARNESS_BACKSEL=$$B1 KOFXI_NET="port=7308,peer=127.0.0.1:7307,player=1,delay=2,window=8,key=$$K" timeout 60 ./harness 1 1200 b1.txt > b1.out 2>&1; sleep 2; \
	  grep -q "^backsel: pedido OK" b$$who.out && grep -q "^backsel: vuelta" b0.out && grep -q "^backsel: vuelta" b1.out || exit 1; \
	  python3 -c "import sys; a=dict(l.split() for l in open('b0.txt')); b=dict(l.split() for l in open('b1.txt')); \
	  c=[f for f in a if f in b and int(f) < 1150]; bad=[f for f in c if a[f]!=b[f]]; \
	  print('BACK TO SELECT (lo pide P%d): %d cuadros comparados, %d distintos' % ($$who + 1, len(c), len(bad))); sys.exit(1 if bad or len(c) < 1000 else 0)" || exit 1; done
.PHONY: endset-test

# Sala (0.9.17): dos procesos se saludan por UDP local y acuerdan la misma clave de partida (nueva cada vez).
lobby-test: net-harness-test
	c++ -std=c++20 -O1 -Irecomp/devices -Ithird_party/monocypher -Iengine/runtime/include -Ibuild/net-harness/compat \
	  recomp/tests/lobby_test.cpp recomp/devices/kofxi_net_lobby.cpp recomp/devices/kofxi_net_saves.cpp recomp/devices/kofxi_http.cpp \
	  recomp/devices/kofxi_crypt.cpp recomp/devices/kofxi_portmap.cpp build/net-harness/monocypher.o -lcurl -lpthread -o build/net-harness/lobby
	cd build/net-harness && rm -rf saves-* session-* && (./lobby host 7311 > lh.out 2>&1 &) && sleep 0.5 && \
	  ./lobby join 127.0.0.1:7311 7312 > lg.out 2>&1; sleep 1; cat lh.out lg.out | grep -E "OK|ERROR"; \
	  test "$$(sed -n 's/^host: OK key=//p' lh.out)" = "$$(sed -n 's/^guest: OK key=//p' lg.out)" && grep -q "OK key=" lh.out && echo "sala: misma clave en los dos lados" && \
	  grep -q "^host: set FT5" lh.out && grep -q "^guest: set FT5" lg.out && echo "sala: el set del anfitrion (FT5) llega al invitado" && \
	  cmp session-guest/console.bin ../../recomp/defaults/standard/console.bin && \
	  cmp session-guest/aw_bios_flash.bin ../../recomp/defaults/standard/aw_bios_flash.bin && \
	  echo "sala: el invitado recibe los respaldos del port (no los de la carpeta del anfitrion)"
	# 0.9.22: reconexion. Con la clave de la sesion cortada los dos vuelven a encontrarse y el marcador del anfitrion
	# llega al invitado; con otra clave (otro rival) el anfitrion no lo acepta.
	cd build/net-harness && rm -rf saves-* session-* && K=aa23456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef && \
	  (KOFXI_LOBBY_EXTRA="resume=$$K,rpeer=127.0.0.1:7314,carry=3.1.3.1.0.0.3.0" ./lobby host 7313 > rh.out 2>&1 &) && sleep 0.5 && \
	  KOFXI_LOBBY_EXTRA="resume=$$K" ./lobby join 127.0.0.1:7313 7314 > rg.out 2>&1; sleep 1; \
	  test "$$(sed -n 's/^host: OK key=//p' rh.out)" = "$$(sed -n 's/^guest: OK key=//p' rg.out)" && grep -q "OK key=" rh.out && \
	  grep -q "^guest: carry 3.1.3.1.0.0.3.0" rg.out && grep -q "^host: carry 3.1.3.1.0.0.3.0" rh.out && \
	  echo "reconexion: misma clave y el marcador sigue en los dos lados" && rm -rf saves-* session-* && \
	  (KOFXI_LOBBY_EXTRA="resume=$$K,rpeer=127.0.0.1:7316,timeout=6" ./lobby host 7315 > xh.out 2>&1 &) && sleep 0.5 && \
	  (KOFXI_LOBBY_EXTRA="resume=bb$${K#aa},timeout=5" ./lobby join 127.0.0.1:7315 7316 > xg.out 2>&1; true) && sleep 2; \
	  ! grep -q "OK key=" xg.out && ! grep -q "OK key=" xh.out && echo "reconexion: con otra clave no entra"
.PHONY: lobby-test

# Apertura del puerto en el router (0.9.21) contra un router simulado: NAT-PMP, UPnP, UPnP con el puerto ocupado
# y con un router que solo acepta aperturas permanentes, y sin router. Al terminar, la apertura se quita.
portmap-test:
	mkdir -p build/portmap
	c++ -std=c++20 -O1 -Irecomp/devices recomp/tests/portmap_test.cpp recomp/devices/kofxi_portmap.cpp -o build/portmap/test
	cd build/portmap && rm -f r*.log && \
	  run() { python3 ../../recomp/tests/fake_router.py $$1 $$2 $$3 $$4 $$5 $$6 & pid=$$!; sleep 0.6; \
	          KOFXI_NATPMP_GW=127.0.0.1:$$1 KOFXI_UPNP_SSDP=127.0.0.1:$$2 ./test 7000; kill $$pid; wait $$pid 2>/dev/null; true; }; \
	  a="$$(run 5451 5452 5453 r1.log)"; b="$$(run 5461 5462 5463 r2.log natpmp=off)"; \
	  c="$$(run 5471 5472 5473 r3.log natpmp=off busy=2)"; d="$$(run 5481 5482 5483 r4.log natpmp=off permanent)"; \
	  e="$$(KOFXI_NATPMP_GW=127.0.0.1:5499 KOFXI_UPNP_SSDP=127.0.0.1:5498 ./test 7000 || true)"; \
	  echo "$$a"; echo "$$b"; echo "$$c"; echo "$$d"; echo "$$e"; \
	  case "$$a" in "ok|NAT-PMP|203.0.113.7|7000|"*) ;; *) exit 1;; esac; \
	  case "$$b" in "ok|UPnP|198.51.100.9|7000|"*) ;; *) exit 1;; esac; \
	  case "$$c" in "ok|UPnP|198.51.100.9|7002|"*) ;; *) exit 1;; esac; \
	  case "$$d" in "ok|UPnP|198.51.100.9|7000|"*) ;; *) exit 1;; esac; \
	  case "$$e" in "no|"*) ;; *) exit 1;; esac; \
	  grep -q "natpmp map udp 7000 life 7200" r1.log && grep -q "natpmp map udp 7000 life 0" r1.log && \
	  grep -q "upnp add UDP ext 7000 int 7000 client 192.168.1.50 lease 7200" r2.log && grep -q "upnp delete UDP ext 7000" r2.log && \
	  grep -q "upnp delete UDP ext 7002" r3.log && grep -q "lease 0" r4.log && echo "puerto: NAT-PMP, UPnP, ocupado, permanente y sin router ok"
	# 0.9.22: la sala abre el puerto en un proceso y la partida (otro proceso) lo quita, con KOFXI_PORTMAP_STATE.
	cd build/portmap && rm -f r5.log && (python3 ../../recomp/tests/fake_router.py 5491 5492 5493 r5.log natpmp=off & echo $$! > r5.pid) && sleep 0.6 && \
	  st="$$(KOFXI_NATPMP_GW=127.0.0.1:5491 KOFXI_UPNP_SSDP=127.0.0.1:5492 ./test 7000 keep | sed -n 's/^state=//p')"; \
	  ! grep -q "upnp delete" r5.log && KOFXI_PORTMAP_STATE="$$st" ./test close; kill $$(cat r5.pid); \
	  test -n "$$st" && grep -q "upnp delete UDP ext 7000" r5.log && echo "puerto: otro proceso quita la apertura"
.PHONY: portmap-test
