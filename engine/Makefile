
# Quake3 Unix Makefile
#
# Nov '98 by Zoid <zoid@idsoftware.com>
#
# Loki Hacking by Bernd Kreimeier
#  and a little more by Ryan C. Gordon.
#  and a little more by Rafael Barrero
#  and a little more by the ioq3 cr3w
#
# GNU Make required
#
COMPILE_PLATFORM=$(shell uname | sed -e 's/_.*//' | tr '[:upper:]' '[:lower:]' | sed -e 's/\//_/g')
COMPILE_ARCH=$(shell uname -m | sed -e 's/i.86/x86/' | sed -e 's/^arm.*/arm/')

ifeq ($(shell uname -m),arm64)
  COMPILE_ARCH=aarch64
else
ifeq ($(COMPILE_ARCH),aarch64)
  LONG_BIT=$(shell [ -x /usr/bin/getconf ] && getconf LONG_BIT)
  ifeq ($(LONG_BIT),32)
    COMPILE_ARCH=arm
  endif
endif
endif

ifeq ($(COMPILE_PLATFORM),mingw32)
  ifeq ($(COMPILE_ARCH),i386)
    COMPILE_ARCH=x86
  endif
endif

BUILD_CLIENT     = 1
BUILD_SERVER     = 1

USE_SDL          = 1
USE_NEON         = 1# uses libneon; set to 0 to disable HTTP downloads
USE_LOCAL_HEADERS= 0
USE_SYSTEM_JPEG  = 0

USE_OGG_VORBIS    = 1
USE_ROQ           = 1# RoQ cinematics; with 0 only WebM plays
USE_SYSTEM_OGG    = 0
USE_SYSTEM_VORBIS = 0

USE_VULKAN       = 1
USE_OPENGL       = 1
USE_OPENGL2      = 0
USE_OPENGL_API   = 1
USE_VULKAN_API   = 1
USE_RENDERER_DLOPEN = 1

# valid options: opengl, vulkan, opengl2
RENDERER_DEFAULT = opengl

CNAME            = notq3l
DNAME            = notq3l.ded

RENDERER_PREFIX  = $(CNAME)


ifeq ($(V),1)
echo_cmd=@:
Q=
else
echo_cmd=@echo
Q=@
endif

#############################################################################
#
# If you require a different configuration from the defaults below, create a
# new file named "Makefile.local" in the same directory as this file and define
# your parameters there. This allows you to change configuration without
# causing problems with keeping up to date with the repository.
#
#############################################################################
-include Makefile.local

ifeq ($(COMPILE_PLATFORM),darwin)
  USE_SDL=1
  USE_LOCAL_HEADERS=1
  USE_RENDERER_DLOPEN = 0
endif

ifeq ($(COMPILE_PLATFORM),cygwin)
  PLATFORM=mingw32
endif

ifndef PLATFORM
PLATFORM=$(COMPILE_PLATFORM)
endif
export PLATFORM

ifeq ($(PLATFORM),mingw32)
  MINGW=1
endif
ifeq ($(PLATFORM),mingw64)
  MINGW=1
endif

ifeq ($(COMPILE_ARCH),i86pc)
  COMPILE_ARCH=x86
endif

ifeq ($(COMPILE_ARCH),amd64)
  COMPILE_ARCH=x86_64
endif
ifeq ($(COMPILE_ARCH),x64)
  COMPILE_ARCH=x86_64
endif

ifndef ARCH
ARCH=$(COMPILE_ARCH)
endif
export ARCH

ifneq ($(PLATFORM),$(COMPILE_PLATFORM))
  CROSS_COMPILING=1
else
  CROSS_COMPILING=0

  ifneq ($(ARCH),$(COMPILE_ARCH))
    CROSS_COMPILING=1
  endif
endif
export CROSS_COMPILING

ifndef DESTDIR
DESTDIR=/usr/local/games/quake3
endif

ifndef MOUNT_DIR
MOUNT_DIR=code
endif

ifndef BUILD_DIR
ifeq ($(TICK_TESTS),1)
BUILD_DIR=build/ticktests
else ifeq ($(NNBOT),1)
BUILD_DIR=build/nnbot
else ifeq ($(SANITIZE),1)
BUILD_DIR=build/sanitize
else
BUILD_DIR=build
endif
endif

ifndef GENERATE_DEPENDENCIES
GENERATE_DEPENDENCIES=1
endif

ifndef USE_CCACHE
USE_CCACHE=0
endif
export USE_CCACHE

ifndef USE_LOCAL_HEADERS
USE_LOCAL_HEADERS=1
endif

# USE_NEON enables the HTTP download backend.
# The implementation uses libneon (GPL-2-compatible).
#
ifndef USE_NEON
USE_NEON=1
endif

ifndef USE_OGG_VORBIS
  USE_OGG_VORBIS=1
endif

ifndef USE_ROQ
  USE_ROQ=1
endif

ifndef USE_SYSTEM_OGG
  USE_SYSTEM_OGG=1
endif

ifndef USE_SYSTEM_VORBIS
  USE_SYSTEM_VORBIS=1
endif

ifeq ($(USE_RENDERER_DLOPEN),0)
  ifeq ($(RENDERER_DEFAULT),opengl)
    USE_OPENGL=1
    USE_OPENGL2=0
    USE_VULKAN=0
    USE_OPENGL_API=1
    USE_VULKAN_API=0
  endif
  ifeq ($(RENDERER_DEFAULT),opengl2)
    USE_OPENGL=0
    USE_OPENGL2=1
    USE_VULKAN=0
    USE_OPENGL_API=1
    USE_VULKAN_API=0
  endif
  ifeq ($(RENDERER_DEFAULT),vulkan)
    USE_OPENGL=0
    USE_OPENGL2=0
    USE_VULKAN=1
    USE_OPENGL_API=0
  endif
endif

ifneq ($(USE_VULKAN),0)
  USE_VULKAN_API=1
endif


#############################################################################

BD=$(BUILD_DIR)/debug-$(PLATFORM)-$(ARCH)
BR=$(BUILD_DIR)/release-$(PLATFORM)-$(ARCH)
ADIR=$(MOUNT_DIR)/asm
CDIR=$(MOUNT_DIR)/client
SDIR=$(MOUNT_DIR)/server
RCDIR=$(MOUNT_DIR)/renderercommon
R1DIR=$(MOUNT_DIR)/renderer
R2DIR=$(MOUNT_DIR)/renderer2
RVDIR=$(MOUNT_DIR)/renderervk
RDDIR=$(MOUNT_DIR)/rendererd3d12
SDLDIR=$(MOUNT_DIR)/sdl
SDLHDIR=$(MOUNT_DIR)/libsdl/include/SDL2

CMDIR=$(MOUNT_DIR)/qcommon
UDIR=$(MOUNT_DIR)/unix
W32DIR=$(MOUNT_DIR)/win32
BLIBDIR=$(MOUNT_DIR)/botlib
JPDIR=$(MOUNT_DIR)/libjpeg
OGGDIR=$(MOUNT_DIR)/libogg
VORBISDIR=$(MOUNT_DIR)/libvorbis
DAV1DDIR=$(MOUNT_DIR)/libdav1d
NASM ?= nasm
OPUSDIR=$(MOUNT_DIR)/libopus
NESTEGGDIR=$(MOUNT_DIR)/libnestegg
NEONDIR=$(MOUNT_DIR)/libneon/src
NEONCONFIGDIR=$(MOUNT_DIR)/libneon/src

bin_path=$(shell which $(1) 2> /dev/null)

STRIP ?= strip
PKG_CONFIG ?= pkg-config
INSTALL=install
MKDIR=mkdir -p

ifneq ($(call bin_path, $(PKG_CONFIG)),)
  ifneq ($(USE_SDL),0)
    SDL_INCLUDE ?= $(shell $(PKG_CONFIG) --silence-errors --cflags-only-I sdl2)
    SDL_LIBS ?= $(shell $(PKG_CONFIG) --silence-errors --libs sdl2)
  else
    X11_INCLUDE ?= $(shell $(PKG_CONFIG) --silence-errors --cflags-only-I x11)
    X11_LIBS ?= $(shell $(PKG_CONFIG) --silence-errors --libs x11)
  endif
  ifeq ($(USE_SYSTEM_OGG),1)
    OGG_CFLAGS ?= $(shell $(PKG_CONFIG) --silence-errors --cflags ogg || true)
    OGG_LIBS ?= $(shell $(PKG_CONFIG) --silence-errors --libs ogg || echo -logg)
  endif
  ifeq ($(USE_SYSTEM_VORBIS),1)
    VORBIS_CFLAGS ?= $(shell $(PKG_CONFIG) --silence-errors --cflags vorbisfile || true)
    VORBIS_LIBS ?= $(shell $(PKG_CONFIG) --silence-errors --libs vorbisfile || echo -lvorbisfile)
  endif
endif

# supply some reasonable defaults for SDL/X11
ifeq ($(X11_INCLUDE),)
  X11_INCLUDE = -I/usr/X11R6/include
endif
ifeq ($(X11_LIBS),)
  X11_LIBS = -lX11
endif
ifeq ($(SDL_LIBS),)
  SDL_LIBS = -lSDL2
endif

# supply some reasonable defaults for ogg/vorbis
ifeq ($(OGG_FLAGS),)
  OGG_FLAGS = -I$(OGGDIR)/include
endif
ifeq ($(VORBIS_FLAGS),)
  VORBIS_FLAGS = -I$(VORBISDIR)/include -I$(VORBISDIR)/lib
endif
ifeq ($(USE_SYSTEM_OGG),1)
  ifeq ($(OGG_LIBS),)
    OGG_LIBS = -logg
  endif
endif
ifeq ($(USE_SYSTEM_VORBIS),1)
  ifeq ($(VORBIS_LIBS),)
    VORBIS_LIBS = -lvorbisfile
  endif
endif

# extract version info
ifneq ($(COMPILE_PLATFORM),darwin)
# NOTQ3L: the version lives in PRODUCT_VERSION
VERSION=$(shell sed -n 's/^\#define[ \t]*PRODUCT_VERSION[ \t]*"\(.*\)"/\1/p' $(CMDIR)/q_shared.h)
else
VERSION=0.1
endif

# common qvm definition
ifeq ($(ARCH),x86_64)
  HAVE_VM_COMPILED = true
else
ifeq ($(ARCH),x86)
  HAVE_VM_COMPILED = true
else
  HAVE_VM_COMPILED = false
endif
endif

ifeq ($(ARCH),arm)
  HAVE_VM_COMPILED = true
endif
ifeq ($(ARCH),aarch64)
  HAVE_VM_COMPILED = true
endif
ifeq ($(ARCH),ppc64le)
  HAVE_VM_COMPILED = true
endif
ifeq ($(ARCH),ppc64)
  HAVE_VM_COMPILED = true
endif

# NOTQ3L: no QVM compiler either (NOTQ3L_NATIVE_ONLY)
HAVE_VM_COMPILED = false

# NOTQ3L: gcc 15+ defaults to C23, where "()" means no arguments and the imported code breaks
BASE_CFLAGS = -std=gnu17

# NOTQ3L: stand-alone game; cl_guid comes from a random key in the home folder
BASE_CFLAGS += -DSTANDALONE -DUSE_Q3KEY
# NOTQ3L: native game modules only; no QVM interpreter or compiler is built
BASE_CFLAGS += -DNOTQ3L_NATIVE_ONLY
# NOTQ3L: extra warnings for a check build, e.g. WARN="-Wextra -Wformat=2"
BASE_CFLAGS += $(WARN)

ifeq ($(USE_SYSTEM_JPEG),1)
  BASE_CFLAGS += -DUSE_SYSTEM_JPEG
endif

ifneq ($(HAVE_VM_COMPILED),true)
  BASE_CFLAGS += -DNO_VM_COMPILED
endif

ifneq ($(USE_RENDERER_DLOPEN),0)
  BASE_CFLAGS += -DUSE_RENDERER_DLOPEN
  BASE_CFLAGS += -DRENDERER_PREFIX=\\\"$(RENDERER_PREFIX)\\\"
  BASE_CFLAGS += -DRENDERER_DEFAULT=$(RENDERER_DEFAULT)
endif

ifdef DEFAULT_BASEDIR
  BASE_CFLAGS += -DDEFAULT_BASEDIR=\\\"$(DEFAULT_BASEDIR)\\\"
endif

ifeq ($(USE_LOCAL_HEADERS),1)
  BASE_CFLAGS += -DUSE_LOCAL_HEADERS=1
endif

ifeq ($(USE_NEON),1)
  BASE_CFLAGS += -DUSE_NEON
endif

ifeq ($(USE_ROQ),1)
  BASE_CFLAGS += -DUSE_ROQ
endif

ifeq ($(USE_VULKAN_API),1)
  BASE_CFLAGS += -DUSE_VULKAN_API
endif

ifeq ($(USE_OPENGL_API),1)
  BASE_CFLAGS += -DUSE_OPENGL_API
endif

ifeq ($(GENERATE_DEPENDENCIES),1)
  BASE_CFLAGS += -MMD
endif


ARCHEXT=

CLIENT_EXTRA_FILES=


#############################################################################
# SETUP AND BUILD -- MINGW32
#############################################################################

ifdef MINGW

  ifeq ($(CROSS_COMPILING),1)
    # If CC is already set to something generic, we probably want to use
    # something more specific
    ifneq ($(findstring $(strip $(CC)),cc gcc),)
      override CC=
    endif

    ifneq ($(findstring $(strip $(STRIP)),strip),)
      override STRIP=
    endif

    # We need to figure out the correct gcc and windres
    ifeq ($(ARCH),x86_64)
      MINGW_PREFIXES=x86_64-w64-mingw32 amd64-mingw32msvc
    endif
    ifeq ($(ARCH),x86)
      MINGW_PREFIXES=i686-w64-mingw32 i586-mingw32msvc i686-pc-mingw32
    endif

    ifndef CC
      override CC=$(firstword $(strip $(foreach MINGW_PREFIX, $(MINGW_PREFIXES), \
         $(call bin_path, $(MINGW_PREFIX)-gcc))))
    endif

    ifndef STRIP
      override STRIP=$(firstword $(strip $(foreach MINGW_PREFIX, $(MINGW_PREFIXES), \
         $(call bin_path, $(MINGW_PREFIX)-strip))))
    endif

    ifndef WINDRES
      WINDRES=$(firstword $(strip $(foreach MINGW_PREFIX, $(MINGW_PREFIXES), \
         $(call bin_path, $(MINGW_PREFIX)-windres))))
    endif
  else
    # Some MinGW installations define CC to cc, but don't actually provide cc,
    # so check that CC points to a real binary and use gcc if it doesn't
    ifeq ($(call bin_path, $(CC)),)
      override CC=gcc
    endif

  endif

  # using generic windres if specific one is not present
  ifeq ($(WINDRES),)
    WINDRES=windres
  endif

  ifeq ($(CC),)
    $(error Cannot find a suitable cross compiler for $(PLATFORM))
  endif

  BASE_CFLAGS += -Wall -Wimplicit -Wstrict-prototypes -DUSE_ICON -DMINGW=1

  BASE_CFLAGS += -Wno-unused-result -fvisibility=hidden
  BASE_CFLAGS += -ffunction-sections -flto

  ifeq ($(ARCH),x86_64)
    ARCHEXT = .x64
    BASE_CFLAGS += -m64
    OPTIMIZE = -O2 -ffast-math
  endif
  ifeq ($(ARCH),x86)
    BASE_CFLAGS += -m32
    OPTIMIZE = -O2 -march=i586 -mtune=i686 -ffast-math
  endif

  SHLIBEXT = dll
  SHLIBCFLAGS = -fPIC -fvisibility=hidden
  SHLIBLDFLAGS = -shared $(LDFLAGS)

  BINEXT = .exe

  LDFLAGS += -mwindows -Wl,--dynamicbase -Wl,--nxcompat
  LDFLAGS += -Wl,--gc-sections -fvisibility=hidden
  LDFLAGS += -lwsock32 -lgdi32 -lwinmm -lole32 -lws2_32 -lpsapi -lcomctl32 -liphlpapi
  LDFLAGS += -flto

  # NOTQ3L: hardening
  BASE_CFLAGS += -fstack-protector-strong
  LDFLAGS += -Wl,-Bstatic -lssp -Wl,-Bdynamic
  ifeq ($(ARCH),x86_64)
    LDFLAGS += -Wl,--high-entropy-va
  endif

  CLIENT_LDFLAGS=$(LDFLAGS)

  ifeq ($(USE_SDL),1)
    BASE_CFLAGS += -DUSE_LOCAL_HEADERS=1 -I$(SDLHDIR)
    #CLIENT_CFLAGS += -DUSE_LOCAL_HEADERS=1
    ifeq ($(ARCH),x86)
      CLIENT_LDFLAGS += -L$(MOUNT_DIR)/libsdl/windows/mingw/lib32
      CLIENT_LDFLAGS += -lSDL2
      CLIENT_EXTRA_FILES += $(MOUNT_DIR)/libsdl/windows/mingw/lib32/SDL2.dll
    else
      CLIENT_LDFLAGS += -L$(MOUNT_DIR)/libsdl/windows/mingw/lib64
      CLIENT_LDFLAGS += -lSDL264
      CLIENT_EXTRA_FILES += $(MOUNT_DIR)/libsdl/windows/mingw/lib64/SDL264.dll
    endif
  endif

  ifeq ($(USE_NEON),1)
    BASE_CFLAGS    += -I$(NEONDIR)
    CLIENT_LDFLAGS += -Wl,-Bstatic -lpthread -Wl,-Bdynamic
  endif

  ifeq ($(USE_OGG_VORBIS),1)
    BASE_CFLAGS += -DUSE_OGG_VORBIS $(OGG_FLAGS) $(VORBIS_FLAGS) -I$(DAV1DDIR)/include -I$(OPUSDIR)/include -I$(NESTEGGDIR)/include
    CLIENT_LDFLAGS += $(OGG_LIBS) $(VORBIS_LIBS)
  endif

  DEBUG_CFLAGS = $(BASE_CFLAGS) -DDEBUG -D_DEBUG -g -O0
  RELEASE_CFLAGS = $(BASE_CFLAGS) -DNDEBUG $(OPTIMIZE)

else # !MINGW

ifeq ($(COMPILE_PLATFORM),darwin)

#############################################################################
# SETUP AND BUILD -- MACOS
#############################################################################

  BASE_CFLAGS += -Wall -Wimplicit -Wstrict-prototypes -pipe

  BASE_CFLAGS += -Wno-unused-result

  BASE_CFLAGS += -DMACOS_X

  OPTIMIZE = -O2 -fvisibility=hidden

  SHLIBEXT = dylib
  SHLIBCFLAGS = -fPIC -fvisibility=hidden
  SHLIBLDFLAGS = -dynamiclib $(LDFLAGS)

  ARCHEXT = .$(ARCH)

  LDFLAGS +=

  ifeq ($(ARCH),x86_64)
    BASE_CFLAGS += -arch x86_64
    LDFLAGS += -arch x86_64
  endif
  ifeq ($(ARCH),aarch64)
    BASE_CFLAGS += -arch arm64
    LDFLAGS += -arch arm64
  endif

  ifeq ($(USE_LOCAL_HEADERS),1)
    MACLIBSDIR=$(MOUNT_DIR)/libsdl/macosx
    BASE_CFLAGS += -I$(SDLHDIR)
    CLIENT_LDFLAGS += $(MACLIBSDIR)/libSDL2-2.0.0.dylib
    CLIENT_EXTRA_FILES += $(MACLIBSDIR)/libSDL2-2.0.0.dylib
  else
  ifneq ($(SDL_INCLUDE),)
    BASE_CFLAGS += $(SDL_INCLUDE)
    CLIENT_LDFLAGS = $(SDL_LIBS)
  else
    BASE_CFLAGS += -I/Library/Frameworks/SDL2.framework/Headers
    CLIENT_LDFLAGS += -F/Library/Frameworks -framework SDL2
  endif
  endif

  ifeq ($(USE_SYSTEM_JPEG),1)
    CLIENT_LDFLAGS += -ljpeg
  endif

  ifeq ($(USE_OGG_VORBIS),1)
    BASE_CFLAGS += -DUSE_OGG_VORBIS $(OGG_FLAGS) $(VORBIS_FLAGS) -I$(DAV1DDIR)/include -I$(OPUSDIR)/include -I$(NESTEGGDIR)/include
    CLIENT_LDFLAGS += $(OGG_LIBS) $(VORBIS_LIBS)
  endif

  DEBUG_CFLAGS = $(BASE_CFLAGS) -DDEBUG -D_DEBUG -g -O0
  RELEASE_CFLAGS = $(BASE_CFLAGS) -DNDEBUG $(OPTIMIZE)

else

#############################################################################
# SETUP AND BUILD -- *NIX PLATFORMS
#############################################################################

  BASE_CFLAGS += -Wall -Wimplicit -Wstrict-prototypes -pipe

  BASE_CFLAGS += -Wno-unused-result

  BASE_CFLAGS += -DUSE_ICON

  BASE_CFLAGS += -I/usr/include -I/usr/local/include

  OPTIMIZE = -O2 -fvisibility=hidden

  ifeq ($(ARCH),x86_64)
    ARCHEXT = .x64
  else
  ifeq ($(ARCH),x86)
    OPTIMIZE += -march=i586 -mtune=i686
  endif
  endif

  ifeq ($(ARCH),arm)
    ifeq ($(LONG_BIT),32)
      OPTIMIZE += -march=armv7-a+fp
    else
      OPTIMIZE += -march=armv7-a
    endif
    ARCHEXT = .arm
  endif

  ifeq ($(ARCH),aarch64)
    ARCHEXT = .aarch64
  endif

  ifeq ($(ARCH),ppc64le)
    ARCHEXT = .ppc64le
    OPTIMIZE += -mcpu=power8 -mvsx
  endif

  ifeq ($(ARCH),ppc64)
    ARCHEXT = .ppc64
    OPTIMIZE += -mcpu=power8 -mvsx
  endif

  SHLIBEXT = so
  SHLIBCFLAGS = -fPIC -fvisibility=hidden
  SHLIBLDFLAGS = -shared $(LDFLAGS)

  LDFLAGS += -lm
  LDFLAGS += -Wl,--gc-sections -fvisibility=hidden

  ifeq ($(USE_SDL),1)
    BASE_CFLAGS += $(SDL_INCLUDE)
    CLIENT_LDFLAGS = $(SDL_LIBS)
  else
    BASE_CFLAGS += $(X11_INCLUDE)
    CLIENT_LDFLAGS = $(X11_LIBS)
  endif

  ifeq ($(USE_SYSTEM_JPEG),1)
    CLIENT_LDFLAGS += -ljpeg
  endif

  ifeq ($(USE_NEON),1)
    # Use vendored libneon 0.33.0 from $(NEONDIR) - no system libneon needed
    BASE_CFLAGS    += -I$(NEONDIR)
    CLIENT_LDFLAGS += -lgnutls -lz -lpthread
  endif

  ifeq ($(USE_OGG_VORBIS),1)
    BASE_CFLAGS += -DUSE_OGG_VORBIS $(OGG_FLAGS) $(VORBIS_FLAGS) -I$(DAV1DDIR)/include -I$(OPUSDIR)/include -I$(NESTEGGDIR)/include
    CLIENT_LDFLAGS += $(OGG_LIBS) $(VORBIS_LIBS)
  endif

  ifeq ($(PLATFORM),linux)
    LDFLAGS += -ldl -Wl,--hash-style=both
    ifeq ($(ARCH),x86)
      # linux32 make ...
      BASE_CFLAGS += -m32
      LDFLAGS += -m32
    endif
  endif

  # NOTQ3L: hardening, or the sanitizer build (make SANITIZE=1) in its own folder
  ifeq ($(SANITIZE),1)
    BASE_CFLAGS += -fsanitize=address,undefined -fno-omit-frame-pointer -g
    LDFLAGS += -fsanitize=address,undefined
  else
    BASE_CFLAGS += -fstack-protector-strong -fstack-clash-protection
    OPTIMIZE += -U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=3
    LDFLAGS += -Wl,-z,relro,-z,now -Wl,-z,noexecstack
  endif

  DEBUG_CFLAGS = $(BASE_CFLAGS) -DDEBUG -D_DEBUG -g -O0
  RELEASE_CFLAGS = $(BASE_CFLAGS) -DNDEBUG $(OPTIMIZE)

  DEBUG_LDFLAGS = -rdynamic

endif # *NIX platforms

endif # !MINGW

# NOTQ3L: make TICK_TESTS=1 unlocks the tick for the timing checks; its modules get another build id
ifeq ($(TICK_TESTS),1)
  RELEASE_CFLAGS += -DNOTQ3L_TICK_TESTS
  DEBUG_CFLAGS += -DNOTQ3L_TICK_TESTS
endif
# NOTQ3L: make NNBOT=1 lets a client be played by N3ur0T1C (cg_nnbot, the lag harness); same build id
ifeq ($(NNBOT),1)
  RELEASE_CFLAGS += -DNOTQ3L_NNBOT
  DEBUG_CFLAGS += -DNOTQ3L_NNBOT
endif

TARGET_CLIENT = $(CNAME)$(ARCHEXT)$(BINEXT)

TARGET_REND1 = $(RENDERER_PREFIX)_opengl_$(SHLIBNAME)
TARGET_REND2 = $(RENDERER_PREFIX)_opengl2_$(SHLIBNAME)
TARGET_RENDV = $(RENDERER_PREFIX)_vulkan_$(SHLIBNAME)
TARGET_RENDD3D = $(RENDERER_PREFIX)_d3d12_$(SHLIBNAME)

TARGET_SERVER = $(DNAME)$(ARCHEXT)$(BINEXT)

STRINGIFY = $(B)/rend2/stringify$(BINEXT)

TARGETS =

ifneq ($(BUILD_SERVER),0)
  TARGETS += $(B)/$(TARGET_SERVER)
endif

ifneq ($(BUILD_CLIENT),0)
  TARGETS += $(B)/$(TARGET_CLIENT)
  ifneq ($(USE_RENDERER_DLOPEN),0)
    ifeq ($(USE_OPENGL),1)
      TARGETS += $(B)/$(TARGET_REND1)
    endif
    ifeq ($(USE_OPENGL2),1)
      TARGETS += $(B)/$(TARGET_REND2)
    endif
    ifeq ($(USE_VULKAN),1)
      TARGETS += $(B)/$(TARGET_RENDV)
      # NOTQ3L: Direct3D 12, Windows only
      ifdef MINGW
        TARGETS += $(B)/$(TARGET_RENDD3D)
      endif
    endif
  endif
endif

# NOTQ3L: the product's own files, packed into the base folder
ifneq ($(BUILD_CLIENT)$(BUILD_SERVER),00)
  TARGETS += $(B)/notq3l/zz-notq3l.pk3 $(foreach m,$(MODES),$(if $(wildcard assets/$(m)),$(B)/$(m)/zz-$(m).pk3))
endif

ifeq ($(USE_CCACHE),1)
  CC := ccache $(CC)
endif

ifneq ($(USE_RENDERER_DLOPEN),0)
    RENDCFLAGS=$(SHLIBCFLAGS)
else
    RENDCFLAGS=$(NOTSHLIBCFLAGS)
endif

define DO_CC
$(echo_cmd) "CC $<"
$(Q)$(CC) $(CFLAGS) -o $@ -c $<
endef

define DO_CC_QVM
$(echo_cmd) "CC_QVM $<"
$(Q)$(CC) $(CFLAGS) -fno-fast-math -o $@ -c $<
endef

define DO_REND_CC
$(echo_cmd) "REND_CC $<"
$(Q)$(CC) $(CFLAGS) $(RENDCFLAGS) -o $@ -c $<
endef

define DO_REND_D3D_CC
$(echo_cmd) "REND_CC $<"
$(Q)$(CC) $(CFLAGS) $(RENDCFLAGS) -DUSE_D3D12 -o $@ -c $<
endef

define DO_REF_STR
$(echo_cmd) "REF_STR $<"
$(Q)rm -f $@
$(Q)$(STRINGIFY) $< $@
endef

define DO_BOT_CC
$(echo_cmd) "BOT_CC $<"
$(Q)$(CC) $(CFLAGS) $(BOTCFLAGS) -DBOTLIB -o $@ -c $<
endef

define DO_AS
$(echo_cmd) "AS $<"
$(Q)$(CC) $(CFLAGS) -DELF -x assembler-with-cpp -o $@ -c $<
endef

define DO_DED_CC
$(echo_cmd) "DED_CC $<"
$(Q)$(CC) $(CFLAGS) -DDEDICATED -o $@ -c $<
endef

define DO_DED_CC_QVM
$(echo_cmd) "DED_CC_QVM $<"
$(Q)$(CC) $(CFLAGS) -fno-fast-math -DDEDICATED -o $@ -c $<
endef

define DO_WINDRES
$(echo_cmd) "WINDRES $<"
$(Q)$(WINDRES) -i $< -o $@
endef

ifndef SHLIBNAME
  SHLIBNAME=$(ARCH).$(SHLIBEXT)
endif

# NOTQ3L: native game modules of every mode (code/gamecode/modes.mk); BUILD_GAMECODE=0 skips them
ifndef BUILD_GAMECODE
  BUILD_GAMECODE=1
endif
ifneq ($(BUILD_GAMECODE),0)
ifneq ($(B),)
  include code/gamecode/modes.mk
  TARGETS += $(MODULE_TARGETS)
endif
endif

#############################################################################
# MAIN TARGETS
#############################################################################

default: release
all: debug release

# NOTQ3L: each mode's movement at twelve frame lengths under the locked tick (tests/pmove/)
TEST_MODES ?= not3w q3 notql
PMOVE_TEST_SRC = tests/pmove/test_pmove.c $(addprefix code/gamecode/shared/, \
  game/bg_pmove.c game/bg_movement.c game/bg_slidemove.c game/bg_misc.c game/bg_pmove_ql.c \
  qcommon/q_shared.c qcommon/q_math.c) code/gamecode/shared/game/ql/*.c

# NOTQ3L: no file of NOTQ3L may equal a game file: make check LEAK_AGAINST="<game data folders>"
LEAK_AGAINST ?=
check:
	python3 -I scripts/leak-check.py $(foreach d,$(LEAK_AGAINST),--against $(d)) --build $(BUILD_DIR)

# NOTQ3L: the libraryfolders.vdf reader of install detection, with the sanitizers
test-vdf:
	@mkdir -p $(BUILD_DIR)/tests
	cc -std=gnu11 -g -fsanitize=address,undefined -fno-sanitize-recover=all -DFS_INSTALL_TEST \
	  -o $(BUILD_DIR)/tests/test_vdf tests/vdf/test_vdf.c code/qcommon/fs_install.c \
	  code/qcommon/q_shared.c code/qcommon/q_math.c -lm
	$(BUILD_DIR)/tests/test_vdf

# NOTQ3L: the RoQ decoder, with the sanitizers; with ffmpeg, compared against its decoding of a generated clip
test-roq:
	@mkdir -p $(BUILD_DIR)/tests/roq
	cc -std=gnu11 -g -Wall -fsanitize=address,undefined -fno-sanitize-recover=all \
	  -o $(BUILD_DIR)/tests/test_roq tests/roq/test_roq.c code/client/cl_roq.c
	@if command -v ffmpeg >/dev/null 2>&1; then \
	  T=$(BUILD_DIR)/tests/roq; \
	  ffmpeg -nostdin -hide_banner -loglevel error -y -f lavfi -i testsrc2=size=256x128:rate=30 \
	    -f lavfi -i sine=frequency=440:sample_rate=22050 -t 3 -c:v roqvideo -c:a roq_dpcm -ac 2 $$T/clip.roq && \
	  ffmpeg -nostdin -hide_banner -loglevel error -y -i $$T/clip.roq -f rawvideo -pix_fmt rgba $$T/clip.rgba && \
	  ffmpeg -nostdin -hide_banner -loglevel error -y -i $$T/clip.roq -f s16le -acodec pcm_s16le $$T/clip.s16le && \
	  $(BUILD_DIR)/tests/test_roq $$T/clip.roq $$T/clip.rgba $$T/clip.s16le; \
	else \
	  echo "test-roq: no ffmpeg, comparison skipped"; $(BUILD_DIR)/tests/test_roq; \
	fi

test-factory:
	@mkdir -p $(BUILD_DIR)/tests
	cc -std=gnu11 -g -w -fsanitize=address,undefined -fno-sanitize-recover=all -ffunction-sections -Wl,--gc-sections \
	  -DQAGAME -DNOTQ3L_MODE_notql -include code/gamecode/modes/notql/mode.h -Icode/gamecode/shared/game \
	  -o $(BUILD_DIR)/tests/test_factory tests/factory/test_factory.c \
	  code/gamecode/shared/qcommon/q_shared.c code/gamecode/shared/qcommon/q_math.c -lm
	$(BUILD_DIR)/tests/test_factory

test-mappool:
	@mkdir -p $(BUILD_DIR)/tests
	cc -std=gnu11 -g -w -fsanitize=address,undefined -fno-sanitize-recover=all -ffunction-sections -Wl,--gc-sections \
	  -DQAGAME -DNOTQ3L_MODE_notql -include code/gamecode/modes/notql/mode.h -Icode/gamecode/shared/game \
	  -o $(BUILD_DIR)/tests/test_mappool tests/mappool/test_mappool.c \
	  code/gamecode/shared/qcommon/q_shared.c code/gamecode/shared/qcommon/q_math.c -lm
	$(BUILD_DIR)/tests/test_mappool

# NOTQ3L: quakepub's commands against the other plugins' (no server); MINQLXTENDED names the package's folder
test-minq3x:
	python3 -W ignore tests/minq3x/test_overrides.py

# NOTQ3L: the killcam's snapshot ring (cg_killcam_ring.h), with the sanitizers
test-killcam:
	@mkdir -p $(BUILD_DIR)/tests
	cc -std=gnu11 -g -w -fsanitize=address,undefined -fno-sanitize-recover=all \
	  -DCGAME -DNOTQ3L_MODE_notql -include code/gamecode/modes/notql/mode.h -Icode/gamecode/shared/qcommon \
	  -Icode/gamecode/shared/game -Icode/gamecode/shared/cgame \
	  -o $(BUILD_DIR)/tests/test_killcam tests/killcam/test_killcam_ring.c
	$(BUILD_DIR)/tests/test_killcam

test-crosshair:
	@mkdir -p $(BUILD_DIR)/tests
	cc -std=gnu11 -g -Wall -fsanitize=address,undefined -fno-sanitize-recover=all \
	  -Icode/gamecode/shared/qcommon -o $(BUILD_DIR)/tests/test_crosshair tests/crosshair/test_ql_crosshair.c -lm
	$(BUILD_DIR)/tests/test_crosshair

# NOTQ3L: the development time nudge's gate (code/client/cl_devnudge.h)
test-devnudge:
	@mkdir -p $(BUILD_DIR)/tests
	cc -std=gnu11 -g -Wall -fsanitize=address,undefined -fno-sanitize-recover=all \
	  -Icode/qcommon -o $(BUILD_DIR)/tests/test_devnudge tests/devnudge/test_devnudge.c code/qcommon/q_shared.c code/qcommon/q_math.c -lm
	$(BUILD_DIR)/tests/test_devnudge

HITBOX_TEST_CC ?= cc
HITBOX_TEST_EXE ?= $(BUILD_DIR)/tests/test_hitbox
HITBOX_TEST_RUN ?=

test-hitbox:
	@mkdir -p $(BUILD_DIR)/tests
	$(HITBOX_TEST_CC) -std=gnu11 -O2 -fno-fast-math -ffp-contract=off -Icode/qcommon -Icode/gamecode/shared \
	  -o $(HITBOX_TEST_EXE) tests/hitbox/test_hitbox.c code/qcommon/cm_hitshape.c \
	  code/qcommon/q_shared.c code/qcommon/q_math.c -lm
	$(HITBOX_TEST_RUN) $(HITBOX_TEST_EXE)

test-pmove:
	@mkdir -p $(BUILD_DIR)/tests
	@set -e; for m in $(TEST_MODES); do \
	  echo "test-pmove $$m"; \
	  cc -std=gnu11 -O1 -fno-fast-math -ffp-contract=off -w -DCGAME -DNOTQ3L -DNOTQ3L_MODE_$$m \
	    -include code/gamecode/modes/$$m/mode.h -Icode/gamecode/shared/game -Icode/gamecode/shared/qcommon \
	    -o $(BUILD_DIR)/tests/test_pmove_$$m $(call PMOVE_TEST_SRC,$$m) -lm; \
	  $(BUILD_DIR)/tests/test_pmove_$$m tests/pmove/expected-$$m.txt; \
	done

# NOTQ3L: g_moveType 3 and 4 against the player's own Quake Live: make test-qlmove QL_GAME_DLL="<qagamex86.dll>"
QL_GAME_DLL ?=
test-qlmove:
	@mkdir -p $(BUILD_DIR)/tests/qlmove
	@set -e; for m in $(TEST_MODES); do \
	  cc -std=gnu11 -O2 -fno-fast-math -ffp-contract=off -w -DCGAME -DNOTQ3L -DNOTQ3L_MODE_$$m \
	    -include code/gamecode/modes/$$m/mode.h -Icode/gamecode/shared/game -Icode/gamecode/shared/qcommon \
	    -o $(BUILD_DIR)/tests/qlmove/ours_$$m tests/qlmove/ours.c $(filter-out tests/%,$(PMOVE_TEST_SRC)) -lm; \
	done
	python3 -I tests/qlmove/run.py $(BUILD_DIR)/tests/qlmove "$(QL_GAME_DLL)" $(TEST_MODES)

# NOTQ3L: dayentech plays Quake 3 maps only (the dedicated server of BUILD_DIR's release build)
test-mapsonly:
	NOTQ3L_BUILD=$(BUILD_DIR)/release-$(COMPILE_PLATFORM)-$(COMPILE_ARCH) python3 -m pytest -q -p no:cacheprovider tests/mapsonly

test-altents:
	NOTQ3L_BUILD=$(BUILD_DIR)/release-$(COMPILE_PLATFORM)-$(COMPILE_ARCH) python3 -m pytest -q -p no:cacheprovider tests/altents

test-startrandommap:
	NOTQ3L_BUILD=$(BUILD_DIR)/release-$(COMPILE_PLATFORM)-$(COMPILE_ARCH) python3 -m pytest -q -p no:cacheprovider tests/startrandommap

test-deploy:
	python3 -m pytest -q -p no:cacheprovider tests/deploy

test-package:
	python3 -m pytest -q -p no:cacheprovider tests/package

# NOTQ3L: packages in build/dist/ (docs/packaging.md); LEAK_AGAINST as in check
dist-linux:
	$(MAKE) release
	python3 scripts/make-dist.py linux $(foreach d,$(LEAK_AGAINST),--leak-against $(d))

dist-windows:
	$(MAKE) PLATFORM=mingw64 ARCH=x86_64 USE_SDL=0 release
	python3 scripts/make-dist.py windows $(foreach d,$(LEAK_AGAINST),--leak-against $(d))

dist: dist-linux dist-windows

# Optional, Linux only: the server plugin that runs minqlxtended. It links this machine's Python, so it
# is not part of the packages.
PYTHON_CONFIG ?= python3-config
MINQLX_DIR = $(BUILD_DIR)/release-$(COMPILE_PLATFORM)-$(COMPILE_ARCH)/notql

minqlx:
	@mkdir -p $(MINQLX_DIR)/minqlx
	$(CC) -O2 -g -Wall -fPIC -shared -fvisibility=hidden -fstack-protector-strong -D_FORTIFY_SOURCE=3 \
		$$($(PYTHON_CONFIG) --includes) code/plugin/minqlx.c -o $(MINQLX_DIR)/minqlx$(COMPILE_ARCH).so \
		$$($(PYTHON_CONFIG) --embed --ldflags) -Wl,-z,relro,-z,now
	cp code/plugin/minqlx/_minqlxtended.py $(MINQLX_DIR)/minqlx/

.PHONY: minqlx test-minq3x test-roq test-altents test-startrandommap test-mapsonly test-mappool test-killcam test-crosshair test-devnudge test-pmove test-qlmove test-vdf test-factory test-hitbox test-deploy test-package dist dist-linux dist-windows check

debug:
	@$(MAKE) targets B=$(BD) CFLAGS="$(CFLAGS) $(DEBUG_CFLAGS)" LDFLAGS="$(LDFLAGS) $(DEBUG_LDFLAGS)" V=$(V)

release:
	@$(MAKE) targets B=$(BR) CFLAGS="$(CFLAGS) $(RELEASE_CFLAGS)" V=$(V)

define ADD_COPY_TARGET
TARGETS += $2
$2: $1
	$(echo_cmd) "CP $$<"
	@cp $1 $2
endef

# These functions allow us to generate rules for copying a list of files
# into the base directory of the build; this is useful for bundling libs,
# README files or whatever else
define GENERATE_COPY_TARGETS
$(foreach FILE,$1, \
  $(eval $(call ADD_COPY_TARGET, \
    $(FILE), \
    $(addprefix $(B)/,$(notdir $(FILE))))))
endef

ifneq ($(BUILD_CLIENT),0)
  $(call GENERATE_COPY_TARGETS,$(CLIENT_EXTRA_FILES))
endif

# Create the build directories and tools, print out
# an informational message, then start building
targets: makedirs tools
	@echo ""
	@echo "Building NOTQ3L in $(B):"
	@echo ""
	@echo "  VERSION: $(VERSION)"
	@echo "  PLATFORM: $(PLATFORM)"
	@echo "  ARCH: $(ARCH)"
	@echo "  COMPILE_PLATFORM: $(COMPILE_PLATFORM)"
	@echo "  COMPILE_ARCH: $(COMPILE_ARCH)"
ifdef MINGW
	@echo "  WINDRES: $(WINDRES)"
	@echo "  STRIP: $(STRIP)"
endif
	@echo "  CC: $(CC)"
	@echo ""
	@echo "  CFLAGS:"
	@for i in $(CFLAGS); \
	do \
		echo "    $$i"; \
	done
	@echo ""
	@echo "  Output:"
	@for i in $(TARGETS); \
	do \
		echo "    $$i"; \
	done
	@echo ""
ifneq ($(TARGETS),)
	@$(MAKE) $(TARGETS) V=$(V)
endif

makedirs:
	@if [ ! -d $(BUILD_DIR) ];then $(MKDIR) $(BUILD_DIR);fi
	@if [ ! -d $(B) ];then $(MKDIR) $(B);fi
	@if [ ! -d $(B)/client ];then $(MKDIR) $(B)/client/qvm;fi
	@if [ ! -d $(B)/client/jpeg ];then $(MKDIR) $(B)/client/jpeg;fi
ifeq ($(USE_NEON),1)
	@if [ ! -d $(B)/client/neon ];then $(MKDIR) $(B)/client/neon;fi
endif
ifeq ($(USE_SYSTEM_OGG),0)
	@if [ ! -d $(B)/client/ogg ];then $(MKDIR) $(B)/client/ogg;fi
endif
ifeq ($(USE_SYSTEM_VORBIS),0)
	@if [ ! -d $(B)/client/vorbis ];then $(MKDIR) $(B)/client/vorbis;fi
	@if [ ! -d $(B)/client/dav1d ];then $(MKDIR) $(B)/client/dav1d;fi
	@if [ ! -d $(B)/client/dav1d/win32 ];then $(MKDIR) $(B)/client/dav1d/win32;fi
	@if [ ! -d $(B)/client/dav1d/x86 ];then $(MKDIR) $(B)/client/dav1d/x86;fi
	@if [ ! -d $(B)/client/opus ];then $(MKDIR) $(B)/client/opus;fi
	@if [ ! -d $(B)/client/opus/celt ];then $(MKDIR) $(B)/client/opus/celt;fi
	@if [ ! -d $(B)/client/opus/silk ];then $(MKDIR) $(B)/client/opus/silk;fi
	@if [ ! -d $(B)/client/opus/silk/float ];then $(MKDIR) $(B)/client/opus/silk/float;fi
	@if [ ! -d $(B)/client/opus/src ];then $(MKDIR) $(B)/client/opus/src;fi
	@if [ ! -d $(B)/client/nestegg ];then $(MKDIR) $(B)/client/nestegg;fi
endif
	@if [ ! -d $(B)/rend1 ];then $(MKDIR) $(B)/rend1;fi
	@if [ ! -d $(B)/rend2 ];then $(MKDIR) $(B)/rend2;fi
	@if [ ! -d $(B)/rend2/glsl ];then $(MKDIR) $(B)/rend2/glsl;fi
	@if [ ! -d $(B)/rendv ];then $(MKDIR) $(B)/rendv;fi
	@if [ ! -d $(B)/rendd3d ];then $(MKDIR) $(B)/rendd3d;fi
ifneq ($(BUILD_SERVER),0)
	@if [ ! -d $(B)/ded ];then $(MKDIR) $(B)/ded/qvm;fi
endif

#############################################################################
# CLIENT/SERVER
#############################################################################

Q3REND1OBJ = \
  $(B)/rend1/tr_animation.o \
  $(B)/rend1/tr_arb.o \
  $(B)/rend1/tr_backend.o \
  $(B)/rend1/tr_bsp.o \
  $(B)/rend1/tr_cmds.o \
  $(B)/rend1/tr_curve.o \
  $(B)/rend1/tr_flares.o \
  $(B)/rend1/tr_font.o \
  $(B)/rend1/tr_image.o \
  $(B)/rend1/tr_image_png.o \
  $(B)/rend1/tr_image_jpg.o \
  $(B)/rend1/tr_image_bmp.o \
  $(B)/rend1/tr_image_tga.o \
  $(B)/rend1/tr_image_pcx.o \
  $(B)/rend1/tr_init.o \
  $(B)/rend1/tr_light.o \
  $(B)/rend1/tr_main.o \
  $(B)/rend1/tr_marks.o \
  $(B)/rend1/tr_mesh.o \
  $(B)/rend1/tr_model.o \
  $(B)/rend1/tr_model_iqm.o \
  $(B)/rend1/tr_noise.o \
  $(B)/rend1/tr_scene.o \
  $(B)/rend1/tr_shade.o \
  $(B)/rend1/tr_shade_calc.o \
  $(B)/rend1/tr_shader.o \
  $(B)/rend1/tr_shadows.o \
  $(B)/rend1/tr_sky.o \
  $(B)/rend1/tr_surface.o \
  $(B)/rend1/tr_vbo.o \
  $(B)/rend1/tr_world.o

ifneq ($(USE_RENDERER_DLOPEN), 0)
  Q3REND1OBJ += \
    $(B)/rend1/q_shared.o \
    $(B)/rend1/puff.o \
    $(B)/rend1/q_math.o
endif

Q3REND2OBJ = \
  $(B)/rend2/tr_animation.o \
  $(B)/rend2/tr_backend.o \
  $(B)/rend2/tr_bsp.o \
  $(B)/rend2/tr_cmds.o \
  $(B)/rend2/tr_curve.o \
  $(B)/rend2/tr_dsa.o \
  $(B)/rend2/tr_extramath.o \
  $(B)/rend2/tr_extensions.o \
  $(B)/rend2/tr_fbo.o \
  $(B)/rend2/tr_flares.o \
  $(B)/rend2/tr_font.o \
  $(B)/rend2/tr_glsl.o \
  $(B)/rend2/tr_image.o \
  $(B)/rend2/tr_image_bmp.o \
  $(B)/rend2/tr_image_jpg.o \
  $(B)/rend2/tr_image_pcx.o \
  $(B)/rend2/tr_image_png.o \
  $(B)/rend2/tr_image_tga.o \
  $(B)/rend2/tr_image_dds.o \
  $(B)/rend2/tr_init.o \
  $(B)/rend2/tr_light.o \
  $(B)/rend2/tr_main.o \
  $(B)/rend2/tr_marks.o \
  $(B)/rend2/tr_mesh.o \
  $(B)/rend2/tr_model.o \
  $(B)/rend2/tr_model_iqm.o \
  $(B)/rend2/tr_noise.o \
  $(B)/rend2/tr_postprocess.o \
  $(B)/rend2/tr_scene.o \
  $(B)/rend2/tr_shade.o \
  $(B)/rend2/tr_shade_calc.o \
  $(B)/rend2/tr_shader.o \
  $(B)/rend2/tr_shadows.o \
  $(B)/rend2/tr_sky.o \
  $(B)/rend2/tr_surface.o \
  $(B)/rend2/tr_vbo.o \
  $(B)/rend2/tr_world.o

ifneq ($(USE_RENDERER_DLOPEN), 0)
  Q3REND2OBJ += \
    $(B)/rend2/q_shared.o \
    $(B)/rend2/puff.o \
    $(B)/rend2/q_math.o
endif

Q3REND2STROBJ = \
  $(B)/rend2/glsl/bokeh_fp.o \
  $(B)/rend2/glsl/bokeh_vp.o \
  $(B)/rend2/glsl/calclevels4x_fp.o \
  $(B)/rend2/glsl/calclevels4x_vp.o \
  $(B)/rend2/glsl/depthblur_fp.o \
  $(B)/rend2/glsl/depthblur_vp.o \
  $(B)/rend2/glsl/dlight_fp.o \
  $(B)/rend2/glsl/dlight_vp.o \
  $(B)/rend2/glsl/down4x_fp.o \
  $(B)/rend2/glsl/down4x_vp.o \
  $(B)/rend2/glsl/fogpass_fp.o \
  $(B)/rend2/glsl/fogpass_vp.o \
  $(B)/rend2/glsl/generic_fp.o \
  $(B)/rend2/glsl/generic_vp.o \
  $(B)/rend2/glsl/lightall_fp.o \
  $(B)/rend2/glsl/lightall_vp.o \
  $(B)/rend2/glsl/pshadow_fp.o \
  $(B)/rend2/glsl/pshadow_vp.o \
  $(B)/rend2/glsl/shadowfill_fp.o \
  $(B)/rend2/glsl/shadowfill_vp.o \
  $(B)/rend2/glsl/shadowmask_fp.o \
  $(B)/rend2/glsl/shadowmask_vp.o \
  $(B)/rend2/glsl/ssao_fp.o \
  $(B)/rend2/glsl/ssao_vp.o \
  $(B)/rend2/glsl/texturecolor_fp.o \
  $(B)/rend2/glsl/texturecolor_vp.o \
  $(B)/rend2/glsl/tonemap_fp.o \
  $(B)/rend2/glsl/tonemap_vp.o

Q3RENDVOBJ = \
  $(B)/rendv/tr_animation.o \
  $(B)/rendv/tr_backend.o \
  $(B)/rendv/tr_bsp.o \
  $(B)/rendv/tr_cmds.o \
  $(B)/rendv/tr_curve.o \
  $(B)/rendv/tr_font.o \
  $(B)/rendv/tr_image.o \
  $(B)/rendv/tr_image_png.o \
  $(B)/rendv/tr_image_jpg.o \
  $(B)/rendv/tr_image_bmp.o \
  $(B)/rendv/tr_image_tga.o \
  $(B)/rendv/tr_image_pcx.o \
  $(B)/rendv/tr_init.o \
  $(B)/rendv/tr_light.o \
  $(B)/rendv/tr_main.o \
  $(B)/rendv/tr_marks.o \
  $(B)/rendv/tr_mesh.o \
  $(B)/rendv/tr_model.o \
  $(B)/rendv/tr_model_iqm.o \
  $(B)/rendv/tr_noise.o \
  $(B)/rendv/tr_mipgen.o \
  $(B)/rendv/tr_scene.o \
  $(B)/rendv/tr_shade.o \
  $(B)/rendv/tr_shade_calc.o \
  $(B)/rendv/tr_shader.o \
  $(B)/rendv/tr_shadows.o \
  $(B)/rendv/tr_sky.o \
  $(B)/rendv/tr_surface.o \
  $(B)/rendv/tr_world.o \
  $(B)/rendv/vk.o \
  $(B)/rendv/vk_pipelines.o \
  $(B)/rendv/vk_flares.o \
  $(B)/rendv/vk_vbo.o \

ifneq ($(USE_RENDERER_DLOPEN), 0)
  Q3RENDVOBJ += \
    $(B)/rendv/q_shared.o \
    $(B)/rendv/puff.o \
    $(B)/rendv/q_math.o
endif

# NOTQ3L: the Direct3D 12 renderer is the Vulkan front end with its own back end
Q3RENDD3DOBJ = $(patsubst $(B)/rendv/%,$(B)/rendd3d/%,$(filter-out $(B)/rendv/vk.o,$(Q3RENDVOBJ))) \
  $(B)/rendd3d/d3d12.o \
  $(B)/rendd3d/d3d12_hlsl.o \
  $(B)/rendd3d/d3d12_smaa.o

NEONOBJ = \
  $(B)/client/neon/ne_alloc.o \
  $(B)/client/neon/ne_auth.o \
  $(B)/client/neon/ne_basic.o \
  $(B)/client/neon/ne_dates.o \
  $(B)/client/neon/ne_i18n.o \
  $(B)/client/neon/ne_md5.o \
  $(B)/client/neon/ne_redirect.o \
  $(B)/client/neon/ne_request.o \
  $(B)/client/neon/ne_session.o \
  $(B)/client/neon/ne_socket.o \
  $(B)/client/neon/ne_socks.o \
  $(B)/client/neon/ne_string.o \
  $(B)/client/neon/ne_uri.o \
  $(B)/client/neon/ne_utils.o

ifndef MINGW
  NEONOBJ += $(B)/client/neon/ne_gnutls.o
endif

JPGOBJ = \
  $(B)/client/jpeg/jaricom.o \
  $(B)/client/jpeg/jcapimin.o \
  $(B)/client/jpeg/jcapistd.o \
  $(B)/client/jpeg/jcarith.o \
  $(B)/client/jpeg/jccoefct.o  \
  $(B)/client/jpeg/jccolor.o \
  $(B)/client/jpeg/jcdctmgr.o \
  $(B)/client/jpeg/jchuff.o   \
  $(B)/client/jpeg/jcinit.o \
  $(B)/client/jpeg/jcmainct.o \
  $(B)/client/jpeg/jcmarker.o \
  $(B)/client/jpeg/jcmaster.o \
  $(B)/client/jpeg/jcomapi.o \
  $(B)/client/jpeg/jcparam.o \
  $(B)/client/jpeg/jcprepct.o \
  $(B)/client/jpeg/jcsample.o \
  $(B)/client/jpeg/jctrans.o \
  $(B)/client/jpeg/jdapimin.o \
  $(B)/client/jpeg/jdapistd.o \
  $(B)/client/jpeg/jdarith.o \
  $(B)/client/jpeg/jdatadst.o \
  $(B)/client/jpeg/jdatasrc.o \
  $(B)/client/jpeg/jdcoefct.o \
  $(B)/client/jpeg/jdcolor.o \
  $(B)/client/jpeg/jddctmgr.o \
  $(B)/client/jpeg/jdhuff.o \
  $(B)/client/jpeg/jdinput.o \
  $(B)/client/jpeg/jdmainct.o \
  $(B)/client/jpeg/jdmarker.o \
  $(B)/client/jpeg/jdmaster.o \
  $(B)/client/jpeg/jdmerge.o \
  $(B)/client/jpeg/jdpostct.o \
  $(B)/client/jpeg/jdsample.o \
  $(B)/client/jpeg/jdtrans.o \
  $(B)/client/jpeg/jerror.o \
  $(B)/client/jpeg/jfdctflt.o \
  $(B)/client/jpeg/jfdctfst.o \
  $(B)/client/jpeg/jfdctint.o \
  $(B)/client/jpeg/jidctflt.o \
  $(B)/client/jpeg/jidctfst.o \
  $(B)/client/jpeg/jidctint.o \
  $(B)/client/jpeg/jmemmgr.o \
  $(B)/client/jpeg/jmemnobs.o \
  $(B)/client/jpeg/jquant1.o \
  $(B)/client/jpeg/jquant2.o \
  $(B)/client/jpeg/jutils.o

ifeq ($(USE_OGG_VORBIS),1)
ifeq ($(USE_SYSTEM_OGG),0)
OGGOBJ = \
  $(B)/client/ogg/bitwise.o \
  $(B)/client/ogg/framing.o
endif

ifeq ($(USE_SYSTEM_VORBIS),0)
VORBISOBJ = \
  $(B)/client/vorbis/analysis.o \
  $(B)/client/vorbis/bitrate.o \
  $(B)/client/vorbis/block.o \
  $(B)/client/vorbis/codebook.o \
  $(B)/client/vorbis/envelope.o \
  $(B)/client/vorbis/floor0.o \
  $(B)/client/vorbis/floor1.o \
  $(B)/client/vorbis/info.o \
  $(B)/client/vorbis/lookup.o \
  $(B)/client/vorbis/lpc.o \
  $(B)/client/vorbis/lsp.o \
  $(B)/client/vorbis/mapping0.o \
  $(B)/client/vorbis/mdct.o \
  $(B)/client/vorbis/psy.o \
  $(B)/client/vorbis/registry.o \
  $(B)/client/vorbis/res0.o \
  $(B)/client/vorbis/smallft.o \
  $(B)/client/vorbis/sharedbook.o \
  $(B)/client/vorbis/synthesis.o \
  $(B)/client/vorbis/vorbisfile.o \
  $(B)/client/vorbis/window.o
endif

# NOTQ3L: WebM cinematics: dav1d (AV1, 8-bit), Opus, nestegg
AV1OBJ = \
  $(B)/client/dav1d/cdef_apply_tmpl.o \
  $(B)/client/dav1d/cdef_tmpl.o \
  $(B)/client/dav1d/cdf.o \
  $(B)/client/dav1d/cpu.o \
  $(B)/client/dav1d/ctx.o \
  $(B)/client/dav1d/data.o \
  $(B)/client/dav1d/decode.o \
  $(B)/client/dav1d/dequant_tables.o \
  $(B)/client/dav1d/fg_apply_tmpl.o \
  $(B)/client/dav1d/filmgrain_tmpl.o \
  $(B)/client/dav1d/getbits.o \
  $(B)/client/dav1d/intra_edge.o \
  $(B)/client/dav1d/ipred_prepare_tmpl.o \
  $(B)/client/dav1d/ipred_tmpl.o \
  $(B)/client/dav1d/itx_1d.o \
  $(B)/client/dav1d/itx_tmpl.o \
  $(B)/client/dav1d/lf_apply_tmpl.o \
  $(B)/client/dav1d/lf_mask.o \
  $(B)/client/dav1d/lib.o \
  $(B)/client/dav1d/log.o \
  $(B)/client/dav1d/loopfilter_tmpl.o \
  $(B)/client/dav1d/looprestoration_tmpl.o \
  $(B)/client/dav1d/lr_apply_tmpl.o \
  $(B)/client/dav1d/mc_tmpl.o \
  $(B)/client/dav1d/mem.o \
  $(B)/client/dav1d/msac.o \
  $(B)/client/dav1d/obu.o \
  $(B)/client/dav1d/pal.o \
  $(B)/client/dav1d/picture.o \
  $(B)/client/dav1d/qm.o \
  $(B)/client/dav1d/recon_tmpl.o \
  $(B)/client/dav1d/ref.o \
  $(B)/client/dav1d/refmvs.o \
  $(B)/client/dav1d/scan.o \
  $(B)/client/dav1d/tables.o \
  $(B)/client/dav1d/thread_task.o \
  $(B)/client/dav1d/warpmv.o \
  $(B)/client/dav1d/wedge.o \
  $(B)/client/opus/celt/bands.o \
  $(B)/client/opus/celt/celt.o \
  $(B)/client/opus/celt/celt_encoder.o \
  $(B)/client/opus/celt/celt_decoder.o \
  $(B)/client/opus/celt/cwrs.o \
  $(B)/client/opus/celt/entcode.o \
  $(B)/client/opus/celt/entdec.o \
  $(B)/client/opus/celt/entenc.o \
  $(B)/client/opus/celt/kiss_fft.o \
  $(B)/client/opus/celt/laplace.o \
  $(B)/client/opus/celt/mathops.o \
  $(B)/client/opus/celt/mdct.o \
  $(B)/client/opus/celt/modes.o \
  $(B)/client/opus/celt/pitch.o \
  $(B)/client/opus/celt/celt_lpc.o \
  $(B)/client/opus/celt/quant_bands.o \
  $(B)/client/opus/celt/rate.o \
  $(B)/client/opus/celt/vq.o \
  $(B)/client/opus/silk/CNG.o \
  $(B)/client/opus/silk/code_signs.o \
  $(B)/client/opus/silk/init_decoder.o \
  $(B)/client/opus/silk/decode_core.o \
  $(B)/client/opus/silk/decode_frame.o \
  $(B)/client/opus/silk/decode_parameters.o \
  $(B)/client/opus/silk/decode_indices.o \
  $(B)/client/opus/silk/decode_pulses.o \
  $(B)/client/opus/silk/decoder_set_fs.o \
  $(B)/client/opus/silk/dec_API.o \
  $(B)/client/opus/silk/enc_API.o \
  $(B)/client/opus/silk/encode_indices.o \
  $(B)/client/opus/silk/encode_pulses.o \
  $(B)/client/opus/silk/gain_quant.o \
  $(B)/client/opus/silk/interpolate.o \
  $(B)/client/opus/silk/LP_variable_cutoff.o \
  $(B)/client/opus/silk/NLSF_decode.o \
  $(B)/client/opus/silk/NSQ.o \
  $(B)/client/opus/silk/NSQ_del_dec.o \
  $(B)/client/opus/silk/PLC.o \
  $(B)/client/opus/silk/shell_coder.o \
  $(B)/client/opus/silk/tables_gain.o \
  $(B)/client/opus/silk/tables_LTP.o \
  $(B)/client/opus/silk/tables_NLSF_CB_NB_MB.o \
  $(B)/client/opus/silk/tables_NLSF_CB_WB.o \
  $(B)/client/opus/silk/tables_other.o \
  $(B)/client/opus/silk/tables_pitch_lag.o \
  $(B)/client/opus/silk/tables_pulses_per_block.o \
  $(B)/client/opus/silk/VAD.o \
  $(B)/client/opus/silk/control_audio_bandwidth.o \
  $(B)/client/opus/silk/quant_LTP_gains.o \
  $(B)/client/opus/silk/VQ_WMat_EC.o \
  $(B)/client/opus/silk/HP_variable_cutoff.o \
  $(B)/client/opus/silk/NLSF_encode.o \
  $(B)/client/opus/silk/NLSF_VQ.o \
  $(B)/client/opus/silk/NLSF_unpack.o \
  $(B)/client/opus/silk/NLSF_del_dec_quant.o \
  $(B)/client/opus/silk/process_NLSFs.o \
  $(B)/client/opus/silk/stereo_LR_to_MS.o \
  $(B)/client/opus/silk/stereo_MS_to_LR.o \
  $(B)/client/opus/silk/check_control_input.o \
  $(B)/client/opus/silk/control_SNR.o \
  $(B)/client/opus/silk/init_encoder.o \
  $(B)/client/opus/silk/control_codec.o \
  $(B)/client/opus/silk/A2NLSF.o \
  $(B)/client/opus/silk/ana_filt_bank_1.o \
  $(B)/client/opus/silk/biquad_alt.o \
  $(B)/client/opus/silk/bwexpander_32.o \
  $(B)/client/opus/silk/bwexpander.o \
  $(B)/client/opus/silk/debug.o \
  $(B)/client/opus/silk/decode_pitch.o \
  $(B)/client/opus/silk/inner_prod_aligned.o \
  $(B)/client/opus/silk/lin2log.o \
  $(B)/client/opus/silk/log2lin.o \
  $(B)/client/opus/silk/LPC_analysis_filter.o \
  $(B)/client/opus/silk/LPC_inv_pred_gain.o \
  $(B)/client/opus/silk/table_LSF_cos.o \
  $(B)/client/opus/silk/NLSF2A.o \
  $(B)/client/opus/silk/NLSF_stabilize.o \
  $(B)/client/opus/silk/NLSF_VQ_weights_laroia.o \
  $(B)/client/opus/silk/pitch_est_tables.o \
  $(B)/client/opus/silk/resampler.o \
  $(B)/client/opus/silk/resampler_down2_3.o \
  $(B)/client/opus/silk/resampler_down2.o \
  $(B)/client/opus/silk/resampler_private_AR2.o \
  $(B)/client/opus/silk/resampler_private_down_FIR.o \
  $(B)/client/opus/silk/resampler_private_IIR_FIR.o \
  $(B)/client/opus/silk/resampler_private_up2_HQ.o \
  $(B)/client/opus/silk/resampler_rom.o \
  $(B)/client/opus/silk/sigm_Q15.o \
  $(B)/client/opus/silk/sort.o \
  $(B)/client/opus/silk/sum_sqr_shift.o \
  $(B)/client/opus/silk/stereo_decode_pred.o \
  $(B)/client/opus/silk/stereo_encode_pred.o \
  $(B)/client/opus/silk/stereo_find_predictor.o \
  $(B)/client/opus/silk/stereo_quant_pred.o \
  $(B)/client/opus/silk/LPC_fit.o \
  $(B)/client/opus/silk/float/apply_sine_window_FLP.o \
  $(B)/client/opus/silk/float/corrMatrix_FLP.o \
  $(B)/client/opus/silk/float/encode_frame_FLP.o \
  $(B)/client/opus/silk/float/find_LPC_FLP.o \
  $(B)/client/opus/silk/float/find_LTP_FLP.o \
  $(B)/client/opus/silk/float/find_pitch_lags_FLP.o \
  $(B)/client/opus/silk/float/find_pred_coefs_FLP.o \
  $(B)/client/opus/silk/float/LPC_analysis_filter_FLP.o \
  $(B)/client/opus/silk/float/LTP_analysis_filter_FLP.o \
  $(B)/client/opus/silk/float/LTP_scale_ctrl_FLP.o \
  $(B)/client/opus/silk/float/noise_shape_analysis_FLP.o \
  $(B)/client/opus/silk/float/process_gains_FLP.o \
  $(B)/client/opus/silk/float/regularize_correlations_FLP.o \
  $(B)/client/opus/silk/float/residual_energy_FLP.o \
  $(B)/client/opus/silk/float/warped_autocorrelation_FLP.o \
  $(B)/client/opus/silk/float/wrappers_FLP.o \
  $(B)/client/opus/silk/float/autocorrelation_FLP.o \
  $(B)/client/opus/silk/float/burg_modified_FLP.o \
  $(B)/client/opus/silk/float/bwexpander_FLP.o \
  $(B)/client/opus/silk/float/energy_FLP.o \
  $(B)/client/opus/silk/float/inner_product_FLP.o \
  $(B)/client/opus/silk/float/k2a_FLP.o \
  $(B)/client/opus/silk/float/LPC_inv_pred_gain_FLP.o \
  $(B)/client/opus/silk/float/pitch_analysis_core_FLP.o \
  $(B)/client/opus/silk/float/scale_copy_vector_FLP.o \
  $(B)/client/opus/silk/float/scale_vector_FLP.o \
  $(B)/client/opus/silk/float/schur_FLP.o \
  $(B)/client/opus/silk/float/sort_FLP.o \
  $(B)/client/opus/src/opus.o \
  $(B)/client/opus/src/opus_decoder.o \
  $(B)/client/opus/src/opus_encoder.o \
  $(B)/client/opus/src/extensions.o \
  $(B)/client/opus/src/opus_multistream.o \
  $(B)/client/opus/src/opus_multistream_encoder.o \
  $(B)/client/opus/src/opus_multistream_decoder.o \
  $(B)/client/opus/src/repacketizer.o \
  $(B)/client/opus/src/opus_projection_encoder.o \
  $(B)/client/opus/src/opus_projection_decoder.o \
  $(B)/client/opus/src/mapping_matrix.o \
  $(B)/client/opus/src/analysis.o \
  $(B)/client/opus/src/mlp.o \
  $(B)/client/opus/src/mlp_data.o \
  $(B)/client/nestegg/nestegg.o
ifdef MINGW
  AV1OBJ += $(B)/client/dav1d/win32/thread.o
endif
# x86_64 assembly through NASM; USE_DAV1D_ASM=0 builds plain C, several times slower
ifndef USE_DAV1D_ASM
  ifeq ($(ARCH),x86_64)
    USE_DAV1D_ASM = $(if $(shell command -v $(NASM) 2>/dev/null),1,0)
  else
    USE_DAV1D_ASM = 0
  endif
endif
ifeq ($(USE_DAV1D_ASM),1)
  DAV1D_ASM_FLAGS = -DNOTQ3L_DAV1D_ASM
  AV1OBJ += $(B)/client/dav1d/x86/cpu.o \
  $(B)/client/dav1d/x86/cdef_avx2.o \
  $(B)/client/dav1d/x86/cdef_avx512.o \
  $(B)/client/dav1d/x86/cdef_sse.o \
  $(B)/client/dav1d/x86/cpuid.o \
  $(B)/client/dav1d/x86/filmgrain_avx2.o \
  $(B)/client/dav1d/x86/filmgrain_avx512.o \
  $(B)/client/dav1d/x86/filmgrain_sse.o \
  $(B)/client/dav1d/x86/ipred_avx2.o \
  $(B)/client/dav1d/x86/ipred_avx512.o \
  $(B)/client/dav1d/x86/ipred_sse.o \
  $(B)/client/dav1d/x86/itx_avx2.o \
  $(B)/client/dav1d/x86/itx_avx512.o \
  $(B)/client/dav1d/x86/itx_sse.o \
  $(B)/client/dav1d/x86/lf_mask.o \
  $(B)/client/dav1d/x86/loopfilter_avx2.o \
  $(B)/client/dav1d/x86/loopfilter_avx512.o \
  $(B)/client/dav1d/x86/loopfilter_sse.o \
  $(B)/client/dav1d/x86/looprestoration_avx2.o \
  $(B)/client/dav1d/x86/looprestoration_avx512.o \
  $(B)/client/dav1d/x86/looprestoration_sse.o \
  $(B)/client/dav1d/x86/mc_avx2.o \
  $(B)/client/dav1d/x86/mc_avx512.o \
  $(B)/client/dav1d/x86/mc_sse.o \
  $(B)/client/dav1d/x86/msac.o \
  $(B)/client/dav1d/x86/pal.o \
  $(B)/client/dav1d/x86/refmvs.o
endif
endif

Q3OBJ = \
  $(B)/client/cl_cgame.o \
  $(B)/client/cl_cin.o \
  $(B)/client/cl_console.o \
  $(B)/client/cl_input.o \
  $(B)/client/cl_keys.o \
  $(B)/client/cl_main.o \
  $(B)/client/cl_net_chan.o \
  $(B)/client/cl_parse.o \
  $(B)/client/cl_scrn.o \
  $(B)/client/cl_ui.o \
  $(B)/client/cl_avi.o \
  $(B)/client/cl_jpeg.o \
  \
  $(B)/client/cm_load.o \
  $(B)/client/cm_patch.o \
  $(B)/client/cm_polylib.o \
  $(B)/client/cm_test.o \
  $(B)/client/cm_trace.o \
  $(B)/client/cm_hitshape.o \
  \
  $(B)/client/cmd.o \
  $(B)/client/common.o \
  $(B)/client/cvar.o \
  $(B)/client/files.o \
  $(B)/client/fs_install.o \
  $(B)/client/history.o \
  $(B)/client/keys.o \
  $(B)/client/md4.o \
  $(B)/client/md5.o \
  $(B)/client/msg.o \
  $(B)/client/net_chan.o \
  $(B)/client/net_ip.o \
  $(B)/client/huffman.o \
  $(B)/client/huffman_static.o \
  \
  $(B)/client/snd_adpcm.o \
  $(B)/client/snd_dma.o \
  $(B)/client/snd_mem.o \
  $(B)/client/snd_mix.o \
  $(B)/client/snd_wavelet.o \
  \
  $(B)/client/snd_main.o \
  $(B)/client/snd_codec.o \
  $(B)/client/snd_codec_wav.o \
  \
  $(B)/client/sv_bot.o \
  $(B)/client/sv_ccmds.o \
  $(B)/client/sv_client.o \
  $(B)/client/sv_filter.o \
  $(B)/client/sv_game.o \
  $(B)/client/sv_init.o \
  $(B)/client/sv_main.o \
  $(B)/client/sv_net_chan.o \
  $(B)/client/sv_snapshot.o \
  $(B)/client/sv_stats.o \
  $(B)/client/sv_world.o \
  \
  $(B)/client/q_math.o \
  $(B)/client/q_shared.o \
  \
  $(B)/client/unzip.o \
  $(B)/client/puff.o \
  \
  $(B)/client/be_aas_bspq3.o \
  $(B)/client/be_aas_cluster.o \
  $(B)/client/be_aas_debug.o \
  $(B)/client/be_aas_entity.o \
  $(B)/client/be_aas_file.o \
  $(B)/client/be_aas_main.o \
  $(B)/client/be_aas_move.o \
  $(B)/client/be_aas_optimize.o \
  $(B)/client/be_aas_reach.o \
  $(B)/client/be_aas_route.o \
  $(B)/client/be_aas_routealt.o \
  $(B)/client/be_aas_sample.o \
  $(B)/client/be_ai_char.o \
  $(B)/client/be_ai_chat.o \
  $(B)/client/be_ai_gen.o \
  $(B)/client/be_ai_goal.o \
  $(B)/client/be_ai_move.o \
  $(B)/client/be_ai_weap.o \
  $(B)/client/be_ai_weight.o \
  $(B)/client/be_ea.o \
  $(B)/client/be_interface.o \
  $(B)/client/l_crc.o \
  $(B)/client/l_libvar.o \
  $(B)/client/l_log.o \
  $(B)/client/l_memory.o \
  $(B)/client/l_precomp.o \
  $(B)/client/l_script.o \
  $(B)/client/l_struct.o

ifneq ($(USE_SYSTEM_JPEG),1)
  Q3OBJ += $(JPGOBJ)
endif

ifeq ($(USE_OGG_VORBIS),1)
  Q3OBJ += $(OGGOBJ) $(VORBISOBJ) $(AV1OBJ) \
    $(B)/client/snd_codec_ogg.o
endif

ifeq ($(USE_ROQ),1)
  Q3OBJ += $(B)/client/cl_roq.o
endif

ifneq ($(USE_RENDERER_DLOPEN),1)
  ifeq ($(USE_VULKAN),1)
    Q3OBJ += $(Q3RENDVOBJ)
  else
    ifeq ($(USE_OPENGL2),1)
      Q3OBJ += $(Q3REND2OBJ)
      Q3OBJ += $(Q3REND2STROBJ)
    else
      Q3OBJ += $(Q3REND1OBJ)
    endif
  endif
endif

ifeq ($(ARCH),x86)
ifndef MINGW
  Q3OBJ += \
    $(B)/client/snd_mix_mmx.o \
    $(B)/client/snd_mix_sse.o
endif
endif

ifeq ($(ARCH),x86_64)
  Q3OBJ += \
    $(B)/client/snd_mix_x86_64.o
endif

Q3OBJ += \
  $(B)/client/qvm/vm.o

ifeq ($(HAVE_VM_COMPILED),true)
  ifeq ($(ARCH),x86)
    Q3OBJ += $(B)/client/qvm/vm_x86.o
  endif
  ifeq ($(ARCH),x86_64)
    Q3OBJ += $(B)/client/qvm/vm_x86.o
  endif
  ifeq ($(ARCH),arm)
    Q3OBJ += $(B)/client/qvm/vm_armv7l.o
  endif
  ifeq ($(ARCH),aarch64)
    Q3OBJ += $(B)/client/qvm/vm_aarch64.o
  endif
  ifeq ($(ARCH),ppc64le)
    Q3OBJ += $(B)/client/qvm/vm_powerpc.o
  endif
  ifeq ($(ARCH),ppc64)
    Q3OBJ += $(B)/client/qvm/vm_powerpc.o
  endif
endif

ifeq ($(USE_NEON),1)
  Q3OBJ += $(B)/client/cl_neon.o  # neon-based download backend
  Q3OBJ += $(NEONOBJ)
endif

ifdef MINGW

  Q3OBJ += \
    $(B)/client/win_main.o \
    $(B)/client/win_shared.o \
    $(B)/client/win_syscon.o \
    $(B)/client/win_resource.o

ifeq ($(USE_SDL),1)
    Q3OBJ += \
        $(B)/client/sdl_glimp.o \
        $(B)/client/sdl_gamma.o \
        $(B)/client/sdl_input.o \
        $(B)/client/sdl_snd.o
else # !USE_SDL
    Q3OBJ += \
        $(B)/client/win_gamma.o \
        $(B)/client/win_glimp.o \
        $(B)/client/win_input.o \
        $(B)/client/win_minimize.o \
        $(B)/client/win_snd.o \
        $(B)/client/win_wndproc.o

ifeq ($(USE_OPENGL_API),1)
    Q3OBJ += \
        $(B)/client/win_qgl.o
endif

ifeq ($(USE_VULKAN_API),1)
    Q3OBJ += \
        $(B)/client/win_qvk.o
endif
endif # !USE_SDL

else # !MINGW

  Q3OBJ += \
    $(B)/client/unix_main.o \
    $(B)/client/unix_shared.o \
    $(B)/client/linux_signals.o

ifeq ($(USE_SDL),1)
    Q3OBJ += \
        $(B)/client/sdl_glimp.o \
        $(B)/client/sdl_gamma.o \
        $(B)/client/sdl_input.o \
        $(B)/client/sdl_snd.o
else # !USE_SDL
    Q3OBJ += \
        $(B)/client/linux_glimp.o \
        $(B)/client/linux_snd.o \
        $(B)/client/x11_dga.o \
        $(B)/client/x11_randr.o \
        $(B)/client/x11_vidmode.o
ifeq ($(USE_OPENGL_API),1)
    Q3OBJ += \
        $(B)/client/linux_qgl.o
endif
ifeq ($(USE_VULKAN_API),1)
    Q3OBJ += \
        $(B)/client/linux_qvk.o
endif
endif # !USE_SDL

endif # !MINGW

# client binary

$(B)/$(TARGET_CLIENT): $(Q3OBJ)
	$(echo_cmd) "LD $@"
	$(Q)$(CC) -o $@ $(Q3OBJ) $(CLIENT_LDFLAGS) $(LDFLAGS)

# modular renderers

$(B)/$(TARGET_REND1): $(Q3REND1OBJ)
	$(echo_cmd) "LD $@"
	$(Q)$(CC) -o $@ $(Q3REND1OBJ) $(SHLIBCFLAGS) $(SHLIBLDFLAGS)

$(STRINGIFY): $(MOUNT_DIR)/renderer2/stringify.c
	$(echo_cmd) "LD $@"
	$(Q)$(CC) -o $@ $(MOUNT_DIR)/renderer2/stringify.c $(LDFLAGS)

$(B)/$(TARGET_REND2): $(Q3REND2OBJ) $(Q3REND2STROBJ)
	$(echo_cmd) "LD $@"
	$(Q)$(CC) -o $@ $(Q3REND2OBJ) $(Q3REND2STROBJ) $(SHLIBCFLAGS) $(SHLIBLDFLAGS)

$(B)/$(TARGET_RENDV): $(Q3RENDVOBJ)
	$(echo_cmd) "LD $@"
	$(Q)$(CC) -o $@ $(Q3RENDVOBJ) $(SHLIBCFLAGS) $(SHLIBLDFLAGS)

$(B)/$(TARGET_RENDD3D): $(Q3RENDD3DOBJ)
	$(echo_cmd) "LD $@"
	$(Q)$(CC) -o $@ $(Q3RENDD3DOBJ) $(SHLIBCFLAGS) $(SHLIBLDFLAGS)

#############################################################################
# DEDICATED SERVER
#############################################################################

Q3DOBJ = \
  $(B)/ded/sv_bot.o \
  $(B)/ded/sv_client.o \
  $(B)/ded/sv_ccmds.o \
  $(B)/ded/sv_filter.o \
  $(B)/ded/sv_game.o \
  $(B)/ded/sv_init.o \
  $(B)/ded/sv_main.o \
  $(B)/ded/sv_net_chan.o \
  $(B)/ded/sv_snapshot.o \
  $(B)/ded/sv_plugin.o \
  $(B)/ded/sv_stats.o \
  $(B)/ded/sv_world.o \
  \
  $(B)/ded/cm_load.o \
  $(B)/ded/cm_patch.o \
  $(B)/ded/cm_polylib.o \
  $(B)/ded/cm_test.o \
  $(B)/ded/cm_trace.o \
  $(B)/ded/cm_hitshape.o \
  $(B)/ded/cmd.o \
  $(B)/ded/common.o \
  $(B)/ded/cvar.o \
  $(B)/ded/files.o \
  $(B)/ded/fs_install.o \
  $(B)/ded/history.o \
  $(B)/ded/keys.o \
  $(B)/ded/md4.o \
  $(B)/ded/md5.o \
  $(B)/ded/msg.o \
  $(B)/ded/net_chan.o \
  $(B)/ded/net_ip.o \
  $(B)/ded/huffman.o \
  $(B)/ded/huffman_static.o \
  \
  $(B)/ded/q_math.o \
  $(B)/ded/q_shared.o \
  \
  $(B)/ded/unzip.o \
  \
  $(B)/ded/be_aas_bspq3.o \
  $(B)/ded/be_aas_cluster.o \
  $(B)/ded/be_aas_debug.o \
  $(B)/ded/be_aas_entity.o \
  $(B)/ded/be_aas_file.o \
  $(B)/ded/be_aas_main.o \
  $(B)/ded/be_aas_move.o \
  $(B)/ded/be_aas_optimize.o \
  $(B)/ded/be_aas_reach.o \
  $(B)/ded/be_aas_route.o \
  $(B)/ded/be_aas_routealt.o \
  $(B)/ded/be_aas_sample.o \
  $(B)/ded/be_ai_char.o \
  $(B)/ded/be_ai_chat.o \
  $(B)/ded/be_ai_gen.o \
  $(B)/ded/be_ai_goal.o \
  $(B)/ded/be_ai_move.o \
  $(B)/ded/be_ai_weap.o \
  $(B)/ded/be_ai_weight.o \
  $(B)/ded/be_ea.o \
  $(B)/ded/be_interface.o \
  $(B)/ded/l_crc.o \
  $(B)/ded/l_libvar.o \
  $(B)/ded/l_log.o \
  $(B)/ded/l_memory.o \
  $(B)/ded/l_precomp.o \
  $(B)/ded/l_script.o \
  $(B)/ded/l_struct.o

ifdef MINGW
  Q3DOBJ += \
  $(B)/ded/win_main.o \
  $(B)/client/win_resource.o \
  $(B)/ded/win_shared.o \
  $(B)/ded/win_syscon.o
else
  Q3DOBJ += \
  $(B)/ded/linux_signals.o \
  $(B)/ded/unix_main.o \
  $(B)/ded/unix_shared.o
endif

  Q3DOBJ += \
  $(B)/ded/qvm/vm.o

ifeq ($(HAVE_VM_COMPILED),true)
  ifeq ($(ARCH),x86)
    Q3DOBJ += $(B)/ded/qvm/vm_x86.o
  endif
  ifeq ($(ARCH),x86_64)
    Q3DOBJ += $(B)/ded/qvm/vm_x86.o
  endif
  ifeq ($(ARCH),arm)
    Q3DOBJ += $(B)/ded/qvm/vm_armv7l.o
  endif
  ifeq ($(ARCH),aarch64)
    Q3DOBJ += $(B)/ded/qvm/vm_aarch64.o
  endif
  ifeq ($(ARCH),ppc64le)
    Q3DOBJ += $(B)/ded/qvm/vm_powerpc.o
  endif
  ifeq ($(ARCH),ppc64)
    Q3DOBJ += $(B)/ded/qvm/vm_powerpc.o
  endif
endif

$(B)/notq3l/zz-notq3l.pk3: scripts/pack-pk3.py $(shell find assets/notq3l -type f)
	$(echo_cmd) "PK3 $@"
	$(Q)python3 -I scripts/pack-pk3.py assets/notq3l $@

# a mode's own files (its factories), in its folder
define MODE_PK3_RULE
$(B)/$1/zz-$1.pk3: scripts/pack-pk3.py $(shell find assets/$1 -type f)
	$$(echo_cmd) "PK3 $$@"
	$$(Q)python3 -I scripts/pack-pk3.py assets/$1 $$@
endef
$(foreach m,$(MODES),$(if $(wildcard assets/$(m)),$(eval $(call MODE_PK3_RULE,$(m)))))

$(B)/$(TARGET_SERVER): $(Q3DOBJ)
	$(echo_cmd) "LD $@"
	$(Q)$(CC) -o $@ $(Q3DOBJ) $(LDFLAGS)

#############################################################################
## CLIENT/SERVER RULES
#############################################################################

$(B)/client/%.o: $(ADIR)/%.s
	$(DO_AS)

$(B)/client/%.o: $(CDIR)/%.c
	$(DO_CC)

$(B)/client/%.o: $(SDIR)/%.c
	$(DO_CC)

$(B)/client/%.o: $(CMDIR)/%.c
	$(DO_CC)

$(B)/client/qvm/%.o: $(CMDIR)/%.c
	$(DO_CC_QVM)

# NOTQ3L: the shot hitbox gives the same result on every platform
$(B)/client/cm_hitshape.o: $(CMDIR)/cm_hitshape.c
	$(echo_cmd) "CC $<"
	$(Q)$(CC) $(CFLAGS) -fno-fast-math -ffp-contract=off -o $@ -c $<

$(B)/client/%.o: $(BLIBDIR)/%.c
	$(DO_BOT_CC)

$(B)/client/jpeg/%.o: $(JPDIR)/%.c
	$(DO_CC)

$(B)/client/neon/%.o: $(NEONDIR)/%.c
	$(DO_CC)

$(B)/client/ogg/%.o: $(OGGDIR)/src/%.c
	$(DO_CC)

$(B)/client/vorbis/%.o: $(VORBISDIR)/lib/%.c
	$(DO_CC)

ifdef MINGW
  DAV1D_NASM_FORMAT = win64
else
  DAV1D_NASM_FORMAT = elf64
endif
DAV1D_CFLAGS = -D_GNU_SOURCE $(DAV1D_ASM_FLAGS) -I$(DAV1DDIR) -I$(DAV1DDIR)/include
OPUS_CFLAGS = -DOPUS_BUILD -DUSE_ALLOCA -DHAVE_LRINTF -DHAVE_LRINT -DENABLE_HARDENING \
  -I$(OPUSDIR)/include -I$(OPUSDIR)/celt -I$(OPUSDIR)/silk -I$(OPUSDIR)/silk/float -I$(OPUSDIR)

$(B)/client/dav1d/%_tmpl.o: $(DAV1DDIR)/src/%_tmpl.c
	$(echo_cmd) "CC $<"
	$(Q)$(CC) $(DAV1D_CFLAGS) $(CFLAGS) -DBITDEPTH=8 -o $@ -c $<

$(B)/client/dav1d/x86/%.o: $(DAV1DDIR)/src/x86/%.c
	$(echo_cmd) "CC $<"
	$(Q)$(CC) $(DAV1D_CFLAGS) $(CFLAGS) -o $@ -c $<

$(B)/client/dav1d/x86/%.o: $(DAV1DDIR)/src/x86/%.asm
	$(echo_cmd) "NASM $<"
	$(Q)$(NASM) -f $(DAV1D_NASM_FORMAT) -I$(DAV1DDIR)/src/ -I$(DAV1DDIR)/ -o $@ $<

$(B)/client/dav1d/%.o: $(DAV1DDIR)/src/%.c
	$(echo_cmd) "CC $<"
	$(Q)$(CC) $(DAV1D_CFLAGS) $(CFLAGS) -o $@ -c $<

$(B)/client/opus/%.o: $(OPUSDIR)/%.c
	$(echo_cmd) "CC $<"
	$(Q)$(CC) $(OPUS_CFLAGS) $(CFLAGS) -fno-fast-math -o $@ -c $<

$(B)/client/nestegg/%.o: $(NESTEGGDIR)/src/%.c
	$(echo_cmd) "CC $<"
	$(Q)$(CC) $(CFLAGS) -I$(NESTEGGDIR)/include -o $@ -c $<

$(B)/client/%.o: $(SDLDIR)/%.c
	$(DO_CC)

$(B)/rend1/%.o: $(R1DIR)/%.c
	$(DO_REND_CC)

$(B)/rend1/%.o: $(RCDIR)/%.c
	$(DO_REND_CC)

$(B)/rend1/%.o: $(CMDIR)/%.c
	$(DO_REND_CC)

$(B)/rend2/glsl/%.c: $(R2DIR)/glsl/%.glsl $(STRINGIFY)
	$(DO_REF_STR)

$(B)/rend2/glsl/%.o: $(B)/renderer2/glsl/%.c
	$(DO_REND_CC)

$(B)/rend2/%.o: $(R2DIR)/%.c
	$(DO_REND_CC)

$(B)/rend2/%.o: $(RCDIR)/%.c
	$(DO_REND_CC)

$(B)/rend2/%.o: $(CMDIR)/%.c
	$(DO_REND_CC)

$(B)/rendv/%.o: $(RVDIR)/%.c
	$(DO_REND_CC)

$(B)/rendv/%.o: $(RCDIR)/%.c
	$(DO_REND_CC)

$(B)/rendv/%.o: $(CMDIR)/%.c
	$(DO_REND_CC)

$(B)/rendd3d/%.o: $(RDDIR)/%.c
	$(DO_REND_D3D_CC)

$(B)/rendd3d/%.o: $(RVDIR)/%.c
	$(DO_REND_D3D_CC)

$(B)/rendd3d/%.o: $(RCDIR)/%.c
	$(DO_REND_D3D_CC)

$(B)/rendd3d/%.o: $(CMDIR)/%.c
	$(DO_REND_D3D_CC)

$(B)/client/%.o: $(UDIR)/%.c
	$(DO_CC)

$(B)/client/%.o: $(W32DIR)/%.c
	$(DO_CC)

$(B)/client/%.o: $(W32DIR)/%.rc
	$(DO_WINDRES)

$(B)/ded/%.o: $(ADIR)/%.s
	$(DO_AS)

$(B)/ded/%.o: $(SDIR)/%.c
	$(DO_DED_CC)

$(B)/ded/%.o: $(CMDIR)/%.c
	$(DO_DED_CC)

$(B)/ded/qvm/%.o: $(CMDIR)/%.c
	$(DO_DED_CC_QVM)

$(B)/ded/cm_hitshape.o: $(CMDIR)/cm_hitshape.c
	$(echo_cmd) "DED_CC $<"
	$(Q)$(CC) $(CFLAGS) -fno-fast-math -ffp-contract=off -DDEDICATED -o $@ -c $<

$(B)/ded/%.o: $(BLIBDIR)/%.c
	$(DO_BOT_CC)

$(B)/ded/%.o: $(UDIR)/%.c
	$(DO_DED_CC)

$(B)/ded/%.o: $(W32DIR)/%.c
	$(DO_DED_CC)

$(B)/ded/%.o: $(W32DIR)/%.rc
	$(DO_WINDRES)

#############################################################################
# MISC
#############################################################################

install: release
	@for i in $(TARGETS); do \
		if [ -f $(BR)$$i ]; then \
			$(INSTALL) -D -m 0755 "$(BR)/$$i" "$(DESTDIR)$$i"; \
			$(STRIP) "$(DESTDIR)$$i"; \
		fi \
	done

clean: clean-debug clean-release

clean2:
	@echo "CLEAN $(B)"
	@if [ -d $(B) ];then (find $(B) -name '*.d' -exec rm {} \;)fi
	@rm -f $(Q3OBJ) $(Q3DOBJ)
	@rm -f $(TARGETS)

clean-debug:
	@rm -rf $(BD)

clean-release:
	@echo $(BR)
	@rm -rf $(BR)

distclean: clean
	@rm -rf $(BUILD_DIR)

#############################################################################
# DEPENDENCIES
#############################################################################

D_FILES=$(shell find . -name '*.d')

ifneq ($(strip $(D_FILES)),)
 include $(D_FILES)
endif

.PHONY: all clean clean2 clean-debug clean-release copyfiles \
	debug default dist distclean makedirs release \
	targets tools toolsclean
