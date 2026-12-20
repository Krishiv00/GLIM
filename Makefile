CC := gcc
CXX := g++
AR := ar
CMAKE := cmake
comma := ,

CMAKE_GENERATOR ?= MinGW Makefiles
CMAKE_FLAGS ?=

# verify tools
ifeq ($(filter 4.%,$(MAKE_VERSION)),)
$(error GLIM needs GNU make 4.0 or newer, this is $(MAKE_VERSION))
endif
ifeq ($(filter clean distclean,$(MAKECMDGOALS)),)
ifeq ($(shell $(CXX) -dumpmachine),)
$(error '$(CXX)' was not found on PATH. Install MinGW-w64 (e.g. from winlibs.com or MSYS2) and add its bin folder to PATH)
endif
ifeq ($(findstring mingw,$(shell $(CXX) -dumpmachine)),)
$(error GLIM builds with MinGW-w64, but '$(CXX)' targets '$(shell $(CXX) -dumpmachine)')
endif
ifneq ($(findstring Thread model: win32,$(shell $(CXX) -v 2>&1)),)
$(error '$(CXX)' is a MinGW build with win32 threads, which has no std::thread. Use a posix-threads MinGW-w64)
endif
ifeq ($(shell $(CMAKE) --version),)
$(error CMake was not found on PATH. Install it from cmake.org (or: winget install Kitware.CMake) and open a new terminal)
endif
endif

BUILD := build
LIB := lib
BIN := bin
INC := include
THIRD := third_party
THIS := $(lastword $(MAKEFILE_LIST))

MODULES := system graphics audio widgets

SRCDIR_system := System
SRCDIR_graphics := Graphics
SRCDIR_audio := Audio
SRCDIR_widgets := Widgets

NEEDS_system :=
NEEDS_graphics := system
NEEDS_audio :=
NEEDS_widgets := system

SYSLIBS_system := -lopengl32 -lgdi32
SYSLIBS_graphics := -lopengl32 -lgdi32
SYSLIBS_audio := -lwinmm -lole32 -luuid -lavrt -lpthread
SYSLIBS_widgets :=

JOBS := $(if $(NUMBER_OF_PROCESSORS),$(NUMBER_OF_PROCESSORS),4)
MAKEFLAGS += -j$(JOBS)

DEPS_DIR := $(BUILD)/deps

DEPS_STAMP := $(DEPS_DIR)/.stamp

THIRD_LIB_system := $(DEPS_DIR)/graphics-deps.a
THIRD_LIB_audio := $(DEPS_DIR)/audio-deps.a
DEPS_LIBS := $(THIRD_LIB_system) $(THIRD_LIB_audio)

rwildcard = $(foreach d,$(wildcard $(1:=/*)),$(call rwildcard,$d,$2) $(filter $(subst *,%,$2),$d))

$(foreach m,$(MODULES),$(eval SRC_$(m) := $(call rwildcard,src/$(SRCDIR_$(m)),*.cpp)))
$(foreach m,$(MODULES),$(eval DEV_OBJ_$(m) := $(patsubst src/%.cpp,$(BUILD)/dev/%.o,$(SRC_$(m)))))
$(foreach m,$(MODULES),$(eval REL_OBJ_$(m) := $(patsubst src/%.cpp,$(BUILD)/release/%.o,$(SRC_$(m)))))

COMMON_FLAGS := -std=c++20 -I$(INC) -pthread -pipe -MMD -MP
DEV_FLAGS := $(COMMON_FLAGS) -Os
REL_FLAGS := $(COMMON_FLAGS) -O3 -DNDEBUG -ffunction-sections -fdata-sections

DLLS := $(foreach m,$(MODULES),$(BIN)/glim-$(m).dll)
IMPLIBS := $(foreach m,$(MODULES),$(LIB)/libglim-$(m).dll.a)
STATICS := $(foreach m,$(MODULES),$(LIB)/libglim-$(m)-s.a)

.DEFAULT_GOAL := all
.PHONY: all deps clean distclean
.DELETE_ON_ERROR:
.SECONDARY:
.SECONDEXPANSION:

all: $(DLLS) $(IMPLIBS) $(STATICS)

clean:
	@$(CMAKE) -E rm -rf "$(BUILD)/dev" "$(BUILD)/release" "$(LIB)" "$(BIN)"

distclean:
	@$(CMAKE) -E rm -rf "$(BUILD)" "$(LIB)" "$(BIN)"

deps: $(DEPS_STAMP)

$(DEPS_STAMP): scripts/deps.cmake
	@$(CMAKE) -E env --unset=MAKEFLAGS --unset=MFLAGS $(CMAKE) "-DCC=$(CC)" "-DCXX=$(CXX)" "-DAR=$(AR)" "-DGENERATOR=$(CMAKE_GENERATOR)" "-DEXTRA_CMAKE_FLAGS=$(CMAKE_FLAGS)" "-DJOBS=$(JOBS)" "-DBUILD_DIR=$(BUILD)" "-DINC_DIR=$(INC)" "-DTHIRD_DIR=$(THIRD)" -P scripts/deps.cmake

$(DEPS_LIBS): $(DEPS_STAMP) ;

$(BUILD)/dev/%.o: src/%.cpp $(THIS) | $(DEPS_STAMP)
	@echo Compiling $<
	@$(CMAKE) -E make_directory "$(@D)"
	@$(CXX) $(DEV_FLAGS) -c $< -o $@

$(BUILD)/release/%.o: src/%.cpp $(THIS) | $(DEPS_STAMP)
	@echo Compiling $< [release]
	@$(CMAKE) -E make_directory "$(@D)"
	@$(CXX) $(REL_FLAGS) -c $< -o $@

-include $(foreach m,$(MODULES),$(DEV_OBJ_$(m):.o=.d) $(REL_OBJ_$(m):.o=.d))

dll_whole = $(if $(THIRD_LIB_$*),-Wl$(comma)--whole-archive $(THIRD_LIB_$*) -Wl$(comma)--no-whole-archive)
dll_needs = $(foreach d,$(NEEDS_$*),-lglim-$d)
dll_flags = -Wl,--out-implib,$(LIB)/libglim-$*.dll.a -Wl,--export-all-symbols -Wl,--enable-auto-import -pthread -L$(LIB)

$(BIN)/glim-%.dll $(LIB)/libglim-%.dll.a: $$(DEV_OBJ_$$*) $$(THIRD_LIB_$$*) \
  $$(foreach d,$$(NEEDS_$$*),$(LIB)/libglim-$$(d).dll.a) $(THIS)
	@echo Linking $(BIN)/glim-$*.dll
	@$(CMAKE) -E make_directory "$(BIN)"
	@$(CMAKE) -E make_directory "$(LIB)"
	@$(CXX) -shared -o $(BIN)/glim-$*.dll $(DEV_OBJ_$*) $(dll_whole) $(dll_flags) $(dll_needs) $(SYSLIBS_$*)

$(LIB)/libglim-%-s-impl.a: $$(REL_OBJ_$$*) $$(THIRD_LIB_$$*) $(THIS)
	@echo Archiving $@
	@$(CMAKE) -E make_directory "$(LIB)"
	@$(CMAKE) -E $(if $(THIRD_LIB_$*),copy "$(THIRD_LIB_$*)" "$@",rm -f "$@")
	@$(AR) rcs $@ $(REL_OBJ_$*)

$(LIB)/libglim-%-s.a: $(LIB)/libglim-%-s-impl.a $(THIS)
	@echo Writing $@
	@$(file >$@,GROUP ( -lglim-$*-s-impl $(foreach d,$(NEEDS_$*),-lglim-$d-s) $(SYSLIBS_$*) ))
