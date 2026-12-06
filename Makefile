#---------------------------------------------------------------------------------
# Brothers in Arms 2: Global Front HD -- Nintendo Switch wrapper (32-bit/AArch32,
# android32/dcr32). Ships no game code and no game assets: the player's own APK
# supplies libbia2.so, their cache supplies gameloft/games/bia2/.
#---------------------------------------------------------------------------------
TARGET               := bia2_nx
PORT_NPDM_PROGRAM_ID := 0x010000000000B1A2
PORT_NPDM_VERSION    := 1.0.0
# The engine keeps multi-KB path buffers on the render thread's stack.
PORT_NPDM_MAIN_STACK := 0xA00000

# The engine loads its data with many small reads.
PORT_CFLAGS += -DRT_STDIO_READ_BUF=65536

# Mesa's GLES 1.1 front end (fixed-function pipeline). runtime.mk's Mesa 20
# link line omits it because the sandstorm ports use ES 2; this engine has no
# ES 2 path at all.
PORT_LIBS = -Wl,--whole-archive $(PORTLIBS)/lib/libGLESv1_CM.a -Wl,--no-whole-archive
# Mesa 20 ships GLES1 and GLES2 as separate static archives that both define
# the common dispatch entry points (glEnable, glViewport, ...). The first
# definition (GLES1) is the one this engine needs; the second archive supplies
# the ES2-only names gl_mesa.c itself calls.
PORT_LDFLAGS += -Wl,--allow-multiple-definition

include runtime/runtime.mk

# The ExeFS `main` is a 32-bit NSO. devkitPro's elf2nso takes AArch64 only, so
# the port converts its own ELF32: three LZ4 segments, the format elf2nso.c
# writes.
$(BUILD)/$(TARGET).nso: $(TARGET).elf | $(BUILD)
	@echo $(TARGET).nso
	@python3 tools/elf2nso32.py $< $@





