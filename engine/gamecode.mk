# gpl-defrag's native game modules, built from ../code by the engine Makefile.
# Copyright (C) 2026 Kevin Remisoski (Kr3m). GPL-2.0-or-later.
#
# The source lists are ../code/srcs.mk's. Native only: no QVM build (decision 2026-12-18).
# Output: $(B)/$(BASEGAME_DIR)/{qagame,cgame,ui}$(SHLIBNAME), objects in $(B)/$(BASEGAME_DIR)/obj/.
# No fast-math and no FP contraction: movement must give the same result on every build.

GAMECODE_DIR = ../code
BASEGAME_DIR = gpl-defrag
QADIR = $(GAMECODE_DIR)/game
CGDIR = $(GAMECODE_DIR)/cgame
UIDIR = $(GAMECODE_DIR)/beui

include ../code/srcs.mk

GC_CFLAGS = -std=gnu17 -pipe -fPIC -fvisibility=hidden -fno-strict-aliasing \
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

$(GC_OUT)/$2$(SHLIBNAME): $(addprefix $(GC_OUT)/obj/$1/,$(addsuffix .o,$3))
	$$(echo_cmd) "GAME_LD $$@"
	$$(Q)$$(CC) -o $$@ $$^ $$(GC_LDFLAGS)

GC_TARGETS += $(GC_OUT)/$2$(SHLIBNAME)
endef

GC_TARGETS =
$(eval $(call GC_MODULE_RULES,game,qagame,$(QA_SRC),-DQAGAME,$(QADIR)))
$(eval $(call GC_MODULE_RULES,cgame,cgame,$(CG_SRC),-DCGAME,$(CGDIR)))
# the menus are built against their own headers (code/beui/IMPORT.md)
UI_FLAGS = -DUI -DQ3UI -include $(UIDIR)/mode.h -I$(UIDIR)/game -I$(UIDIR)/q3_ui -I$(UIDIR)/qcommon
$(eval $(call GC_MODULE_RULES,ui,ui,$(UI_SRC),$(UI_FLAGS),$(UIDIR)))

-include $(shell find $(GC_OUT)/obj -name '*.d' 2>/dev/null)
