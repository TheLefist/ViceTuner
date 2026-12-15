# Minimal PS5 Anti-Lag-only payload.
PS5_HOST ?= ps5
PS5_PORT ?= 9021
ifeq ($(PS5_PAYLOAD_SDK),)
    ifneq ($(MAKECMDGOALS),clean)
        $(error PS5_PAYLOAD_SDK is undefined)
    endif
else
    include $(PS5_PAYLOAD_SDK)/toolchain/prospero.mk
endif

TOOL_VERSION := $(shell sed -n 's/^#define TOOL_VERSION "\(.*\)"/\1/p' antilag/main.c)
ELF := AntiLag_Minimal_v$(TOOL_VERSION).elf
CFLAGS := -Wall -Wextra -Werror -Os -I. -Icore -Iantilag
RUNTIME_CFLAGS := -Oz -fPIE -ffreestanding -fno-stack-protector -fomit-frame-pointer \
                  -fno-asynchronous-unwind-tables -fno-unwind-tables -fno-plt \
                  -fno-jump-tables -fmerge-all-constants -falign-functions=1 \
                  -fvisibility=hidden -mno-sse -Wall -Wextra -Werror -I. -Iantilag

all: $(ELF)

reflex_runtime_blob.h: antilag/reflex_runtime.c antilag/reflex_runtime.h antilag/reflex_runtime.ld offsets.h
	$(CC) $(RUNTIME_CFLAGS) -c antilag/reflex_runtime.c -o reflex_runtime.o
	$(LD) -T antilag/reflex_runtime.ld --build-id=none -o reflex_runtime.elf reflex_runtime.o
	$(OBJCOPY) -O binary -j .text reflex_runtime.elf reflex_runtime.bin
	@sz=$$(wc -c < reflex_runtime.bin); echo "ANTI-LAG_RUNTIME_BLOB size: $$sz B"
	{ echo '/* Auto-generated from antilag/reflex_runtime.c */'; \
	  echo 'static const uint8_t REFLEX_RUNTIME_BLOB[] = {'; \
	  od -An -tx1 -v reflex_runtime.bin | awk '{ for (i=1; i<=NF; i++) printf "0x%s,", $$i; printf "\n"; }'; \
	  echo '};'; } > $@
	rm -f reflex_runtime.o reflex_runtime.elf reflex_runtime.bin

$(ELF): reflex_runtime_blob.h antilag/main.c antilag/reflex_host.c antilag/exec_cave.c core/ps5_sys.c core/ptwalk.c
	$(CC) $(CFLAGS) -o "$@" antilag/main.c antilag/reflex_host.c antilag/exec_cave.c core/ps5_sys.c core/ptwalk.c

send: $(ELF)
	$(PS5_DEPLOY) -h $(PS5_HOST) -p $(PS5_PORT) "$<"

clean:
	rm -f "$(ELF)" reflex_runtime.o reflex_runtime.elf reflex_runtime.bin reflex_runtime_blob.h

.PHONY: all send clean
