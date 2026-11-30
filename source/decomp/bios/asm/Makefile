# Reconstrucción de la BIOS Atomiswave desde bootrom.s.
#
#   make            -> build/bios0.ic23 (ROM completa de 128 KB)
#   make check      -> compara con la ROM original (SHA1 esperado abajo)
#
# Requiere binutils para SH: `sudo dnf install binutils-sh-linux-gnu`.
# Los datos que no son código del bootrom (fuente, logo, Bloque X, flash...) se
# toman de la ROM original (BASEROM) con .incbin: la ROM no se versiona.

BASEROM ?= ../../../roms/bios0.ic23
CROSS   ?= sh-linux-gnu-
AS      := $(CROSS)as
LD      := $(CROSS)ld
OBJCOPY := $(CROSS)objcopy

BUILD   := build
SHA1    := b4c1a26bc8906d5275eb28c701dff2b9365bcdfa

all: $(BUILD)/bios0.ic23

$(BUILD)/baserom.bin: $(BASEROM)
	@mkdir -p $(BUILD)
	@echo "$(SHA1)  $<" | sha1sum -c --quiet - || \
	    (echo "BASEROM no es la bios0.ic23 esperada"; exit 1)
	cp $< $@

$(BUILD)/bootrom.o: bootrom.s $(BUILD)/baserom.bin
	$(AS) -little --isa=sh4 -I $(BUILD) -o $@ $<

$(BUILD)/bootrom.elf: $(BUILD)/bootrom.o bootrom.ld
	$(LD) -EL -T bootrom.ld -o $@ $<

$(BUILD)/bios0.ic23: $(BUILD)/bootrom.elf
	$(OBJCOPY) -O binary $< $@
	@size=$$(stat -c %s $@); test $$size -eq 131072 || \
	    (echo "tamaño inesperado: $$size (esperado 131072)"; exit 1)

check: $(BUILD)/bios0.ic23
	@echo "$(SHA1)  $<" | sha1sum -c -

clean:
	rm -rf $(BUILD)

.PHONY: all check clean
