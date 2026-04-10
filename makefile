# === PROJECT CONFIG ===

EXEC := game
ifeq ($(OS),Windows_NT)
	SHELL := /usr/bin/bash
	ifneq (,$(wildcard /ucrt64/bin/g++.exe))
		MSYS_TOOLCHAIN := /ucrt64
	else
		MSYS_TOOLCHAIN := /mingw64
	endif
	STDCPP_EXP_LIB := -lstdc++exp
	export STDCPP_EXP_LIB
	export PATH := $(MSYS_TOOLCHAIN)/bin:/usr/bin:$(PATH)
	CXX := $(MSYS_TOOLCHAIN)/bin/g++.exe
else
	CXX ?= g++
	STDCPP_EXP_LIB :=
endif
FMOD_PATH := Fmod/fmod
SRC_DIR := src
OBJ_DIR := obj
ifeq ($(OS),Windows_NT)
	BUILD ?= release
else
	BUILD ?= debug
endif

MAKEFLAGS += -j$(shell nproc 2>/dev/null || echo 4)

FREETYPE_CFLAGS := $(shell pkg-config --cflags freetype2 2>/dev/null)
ifeq ($(strip $(FREETYPE_CFLAGS)),)
	FREETYPE_CFLAGS := -I/usr/include/freetype2 -I/ucrt64/include/freetype2 -I/mingw64/include/freetype2
endif

CXXFLAGS := -g -Wall -Wextra -Wpedantic -Wshadow -std=c++23 $(FREETYPE_CFLAGS)
CXXFLAGS += -MMD -MP     # auto dependency generation

ifeq ($(OS),Windows_NT)
	ABP_DISABLE_FMOD ?= 0
	CXXFLAGS += -DPLATFORM_WINDOWS
	WIN_RUNTIME_DLLS := \
		libassimp-6.dll \
		glew32.dll \
		glfw3.dll \
		libraylib.dll \
		libstdc++-6.dll \
		libgcc_s_seh-1.dll \
		libwinpthread-1.dll \
		libfreetype-6.dll \
		libharfbuzz-0.dll \
		libpng16-16.dll \
		libbrotlidec.dll \
		libbrotlicommon.dll \
		libgraphite2.dll \
		libglib-2.0-0.dll \
		libintl-8.dll \
		libiconv-2.dll \
		libpcre2-8-0.dll \
		libbz2-1.dll \
		zlib1.dll \
		libminizip-1.dll
	ifeq ($(ABP_DISABLE_FMOD),1)
		CXXFLAGS += -DABP_DISABLE_FMOD=1
	endif
else
	ABP_DISABLE_FMOD ?= 0
	CXXFLAGS += -DPLATFORM_LINUX
endif

# Build-specific flags
ifeq ($(BUILD),release)
    CXXFLAGS += -O3 -DNDEBUG
	ifeq ($(OS),Windows_NT)
		LDFLAGS :=
		LIBS := -lraylib -lassimp -lfreetype -lglfw3 -lglew32 -lopengl32 -lwinmm -lgdi32 -lws2_32 $(STDCPP_EXP_LIB) -static-libstdc++ -static-libgcc
	else
		LDFLAGS := -Wl,-rpath,'$$ORIGIN/libs:$$ORIGIN/Fmod/fmod/lib'
		LIBS := -lraylib -lm -lpthread -ldl -lrt -lX11 -lGL -lglfw -lGLEW -lassimp -lfreetype
	endif
else
    CXXFLAGS += -g
	ifeq ($(OS),Windows_NT)
		LDFLAGS :=
		LIBS := -lraylib -lassimp -lfreetype -lglfw3 -lglew32 -lopengl32 -lwinmm -lgdi32 -lws2_32 $(STDCPP_EXP_LIB)
	else
		LDFLAGS := -Wl,-rpath,'$$ORIGIN/$(FMOD_PATH)/lib'
		LIBS := -lraylib -lm -lpthread -ldl -lrt -lX11 -lGL -lglfw -lGLEW -lassimp -lfreetype
	endif
endif

ifneq ($(ABP_DISABLE_FMOD),1)
	ifeq ($(OS),Windows_NT)
		# Use debug libraries for both release and debug since we only have debug versions
		LIBS += -L$(FMOD_PATH)/lib/x64 -lfmodstudioL -lfmodL
	else
		LIBS += -L$(FMOD_PATH)/lib -lfmodstudioL -lfmodL
	endif
endif

# === FAST RECURSIVE SOURCE SCAN ===
# Uses wildcard recursion trick
rwildcard = $(foreach d,$(wildcard $1/*),$(call rwildcard,$d,$2) $(filter $(subst *,%,$2),$d))

CPP_FILES := $(call rwildcard,$(SRC_DIR),*.cpp)

ifeq ($(ABP_DISABLE_FMOD),1)
	CPP_FILES := $(filter-out $(SRC_DIR)/audio/FmodSound.cpp,$(CPP_FILES))
	CPP_FILES := $(filter-out $(SRC_DIR)/audio/FmodSoundEngine.cpp,$(CPP_FILES))
else
	CPP_FILES := $(filter-out $(SRC_DIR)/audio/FmodSoundEngineStub.cpp,$(CPP_FILES))
endif

# === FAST RECURSIVE INCLUDE DIRS ===
INC_DIRS := $(shell find $(SRC_DIR) -type d \
    ! -path "./.git*" \
    ! -path "./obj*" )
INC_FLAGS := $(addprefix -I,$(INC_DIRS)) -I.
ifneq ($(ABP_DISABLE_FMOD),1)
	INC_FLAGS += -I$(FMOD_PATH)/include
endif

# === OBJECTS AND DEPENDENCIES ===
OBJ := $(patsubst %.cpp,$(OBJ_DIR)/%.o,$(CPP_FILES))
DEP := $(OBJ:.o=.d)

# === DEFAULT TARGET ===
ifeq ($(OS),Windows_NT)
	POST_BUILD_TARGETS := copy_runtime_dlls
else
	POST_BUILD_TARGETS :=
endif

all: $(EXEC) $(POST_BUILD_TARGETS)

# === LINK ===
$(EXEC): $(OBJ)
	$(CXX) $(OBJ) $(LIBS) $(LDFLAGS) -o $@

# === COMPILE ===
$(OBJ_DIR)/%.o: %.cpp
	mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(INC_FLAGS) -c $< -o $@

# === INCLUDE DEPENDENCIES ===
-include $(DEP)

# === COMMANDS ===
.PHONY: all clean redo copy_runtime_dlls

copy_runtime_dlls: $(EXEC)
ifeq ($(OS),Windows_NT)
	@echo "Copying runtime DLLs to executable folder..."
	@for dll in $(WIN_RUNTIME_DLLS); do \
		if [ -f "$(MSYS_TOOLCHAIN)/bin/$$dll" ]; then \
			cp -f "$(MSYS_TOOLCHAIN)/bin/$$dll" .; \
			echo "  copied $$dll"; \
		fi; \
	done
	@if [ "$(ABP_DISABLE_FMOD)" != "1" ]; then \
		for dll in fmod.dll fmodL.dll fmodstudio.dll fmodstudioL.dll; do \
			if [ -f "$(FMOD_PATH)/lib/x64/$$dll" ]; then \
				cp -f "$(FMOD_PATH)/lib/x64/$$dll" .; \
				echo "  copied $$dll"; \
			else \
				echo "  WARNING: $$dll not found, skipping"; \
			fi; \
		done; \
	fi
endif

run: all
	LD_LIBRARY_PATH=./$(FMOD_PATH)/lib:$$LD_LIBRARY_PATH ./$(EXEC)

clean:
	rm -rf obj
	rm -f game
	rm -f game.exe
	rm -f *.log
	rm -f *.dll

redo:
	$(MAKE) clean
	$(MAKE) all

# === RELEASE ===
RELEASE_DIR := release
RELEASE_EXEC := $(RELEASE_DIR)/$(EXEC)
RELEASE_LIBS_DIR := $(RELEASE_DIR)/libs

# Librerías dinámicas a copiar (archivos reales, no enlaces)
RAYLIB_LIB := /usr/lib/libraylib.so.5.5.0
FMOD_LIBS := $(wildcard $(FMOD_PATH)/lib/*.so.*)

.PHONY: release

ifeq ($(OS),Windows_NT)
release: clean
	@echo "=== Building in release mode ==="
	$(MAKE) BUILD=release $(EXEC) copy_runtime_dlls
	@echo "=== Creating Windows release structure ==="
	@rm -rf $(RELEASE_DIR)
	@mkdir -p $(RELEASE_DIR)
	@echo "Copying executable..."
	@if [ -f "$(EXEC).exe" ]; then \
		cp -f "$(EXEC).exe" "$(RELEASE_DIR)/$(EXEC).exe"; \
	elif [ -f "$(EXEC)" ]; then \
		cp -f "$(EXEC)" "$(RELEASE_DIR)/$(EXEC).exe"; \
	else \
		echo "ERROR: executable not found"; \
		exit 1; \
	fi
	@echo "Copying runtime DLLs..."
	@for dll in *.dll; do \
		if [ -f "$$dll" ]; then \
			cp -f "$$dll" "$(RELEASE_DIR)/"; \
		fi; \
	done
	@echo "Copying assets..."
	@cp -r Assets "$(RELEASE_DIR)/"
	@cp -r modelos "$(RELEASE_DIR)/"
	@if [ "$(ABP_DISABLE_FMOD)" != "1" ]; then \
		echo "Copying FMOD files..."; \
		cp -r Fmod "$(RELEASE_DIR)/"; \
	fi
	@echo "Creating ZIP archive..."
	@if command -v zip >/dev/null 2>&1; then \
		cd "$(RELEASE_DIR)" && zip -r ../release.zip .; \
	else \
		powershell.exe -NoProfile -Command "if (Test-Path 'release.zip') { Remove-Item 'release.zip' -Force }; Compress-Archive -Path 'release/*' -DestinationPath 'release.zip' -Force"; \
	fi
	@echo "Windows release created: release.zip"
else
release: clean
	@echo "=== Building in release mode ==="
	$(MAKE) BUILD=release $(EXEC)
	@echo "=== Creating Linux release structure ==="
	@rm -rf $(RELEASE_DIR)
	@mkdir -p $(RELEASE_LIBS_DIR)
	@echo "Copying executable..."
	@cp "$(EXEC)" "$(RELEASE_EXEC)"
	@echo "Copying dynamic libraries..."
	@cp -L "$(RAYLIB_LIB)" "$(RELEASE_LIBS_DIR)/"
	@cd "$(RELEASE_LIBS_DIR)" && ln -sf libraylib.so.5.5.0 libraylib.so.550
	@cd "$(RELEASE_LIBS_DIR)" && ln -sf libraylib.so.5.5.0 libraylib.so
	@echo "Copying runtime graphics/model libs (GLFW/GLEW/assimp/freetype)..."
	@set -e; \
	for name in libglfw.so.3 libGLEW.so.2.3 libassimp.so.6 libfreetype.so.6; do \
		path=$$(ldd "$(EXEC)" | awk -v n="$$name" '$$1==n {print $$3; exit}'); \
		if [ -n "$$path" ] && [ -f "$$path" ]; then \
			cp -L "$$path" "$(RELEASE_LIBS_DIR)/"; \
			echo "Copied $$name"; \
		fi; \
	done
	@for lib in $(FMOD_LIBS); do \
		if [ -f "$$lib" ]; then \
			cp -L "$$lib" "$(RELEASE_LIBS_DIR)/"; \
			echo "Copied $$lib"; \
		fi; \
	done
	@echo "Copying assets..."
	@cp -r modelos "$(RELEASE_DIR)/"
	@cp -r Assets "$(RELEASE_DIR)/"
	@echo "Copying FMOD files..."
	@cp -r Fmod "$(RELEASE_DIR)/"
	@echo "Checking dependencies..."
	@ldd "$(RELEASE_EXEC)" | grep -v "linux-vdso\|ld-linux\|libc\|libm\|libpthread\|libdl\|librt\|libX11\|libgcc_s" || true
	@echo "Creating ZIP archive..."
	@cd "$(RELEASE_DIR)" && zip -r ../release.zip .
	@echo "Linux release created: release.zip"
endif
