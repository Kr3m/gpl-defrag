# gpl-defrag's native game modules, built from ../code by the engine Makefile.
# Copyright (C) 2026 Kevin Remisoski (Kr3m). GPL-2.0-or-later.
#
# The source lists are build/linux-qvm/srcs.mk's, so the native modules and the QVMs hold the same files.
# Output: $(B)/$(BASEGAME_DIR)/{qagame,cgame,ui}$(SHLIBNAME), objects in $(B)/$(BASEGAME_DIR)/obj/.
# No fast-math and no FP contraction: movement must give the same result on every build.

GAMECODE_DIR = ../code
BASEGAME_DIR = gpl-defrag
QADIR = $(GAMECODE_DIR)/game
CGDIR = $(GAMECODE_DIR)/cgame
UIDIR = $(GAMECODE_DIR)/q3_ui

include ../build/linux-qvm/srcs.mk

# srcs.mk names the QVM syscall stubs (*.asm); the native modules use the C ones
gc_names = $(foreach f,$1,$(if $(filter %.asm,$(f)),$(basename $(notdir $(f))),$(f)))

GC_CFLAGS = -std=gnu99 -pipe -fPIC -fvisibility=hidden -fno-strict-aliasing \
  -fno-fast-math -ffp-contract=off -Wall -Wno-unused-result -MMD -DGPL_DEFRAG

ifeq ($(B),$(BD))
  GC_CFLAGS += -g -O0 -DDEBUG -D_DEBUG
else
  GC_CFLAGS += -O2 -DNDEBUG
endif

ifdef MINGW
  GC_CFLAGS += -fstack-protector-strong -Wno-unknown-pragmas
  GC_LDFLAGS = -shared -static-libgcc -Wl,--dynamicbase -Wl,--nxcompat -Wl,--high-entropy-va \
    -Wl,-Bstatic -lssp -Wl,-Bdynamic
else
  GC_LDFLAGS = -shared -Wl,--no-undefined -Wl,-z,relro,-z,now -Wl,-z,noexecstack -lm
  ifeq ($(SANITIZE),1)
    GC_CFLAGS += -fsanitize=address,undefined -fno-omit-frame-pointer -g
    GC_LDFLAGS += -fsanitize=address,undefined
  else
    GC_CFLAGS += -fstack-protector-strong -fstack-clash-protection
  endif
endif

GC_OUT = $(B)/$(BASEGAME_DIR)

# $1 module folder, $2 output name, $3 source names, $4 module define, $5 its own source folder
define GC_MODULE_RULES
$(GC_OUT)/obj/$1/%.o: $5/%.c
	$$(echo_cmd) "GAME_CC $1 $$<"
	@mkdir -p $$(@D)
	$$(Q)$$(CC) $$(GC_CFLAGS) $4 -c -o $$@ $$<

$(GC_OUT)/obj/$1/%.o: $(QADIR)/%.c
	$$(echo_cmd) "GAME_CC $1 $$<"
	@mkdir -p $$(@D)
	$$(Q)$$(CC) $$(GC_CFLAGS) $4 -c -o $$@ $$<

$(GC_OUT)/$2$(SHLIBNAME): $(addprefix $(GC_OUT)/obj/$1/,$(addsuffix .o,$(call gc_names,$3)))
	$$(echo_cmd) "GAME_LD $$@"
	$$(Q)$$(CC) -o $$@ $$^ $$(GC_LDFLAGS)

GC_TARGETS += $(GC_OUT)/$2$(SHLIBNAME)
endef

GC_TARGETS =
$(eval $(call GC_MODULE_RULES,game,qagame,$(QA_SRC),-DQAGAME,$(QADIR)))
$(eval $(call GC_MODULE_RULES,cgame,cgame,$(CG_SRC),-DCGAME,$(CGDIR)))
$(eval $(call GC_MODULE_RULES,ui,ui,$(UI_SRC),-DUI,$(UIDIR)))

-include $(wildcard $(GC_OUT)/obj/*/*.d)
