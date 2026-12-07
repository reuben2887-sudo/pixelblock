TOOLCHAIN ?= $(CURDIR)/build/toolchain32/root
CC := $(TOOLCHAIN)/usr/bin/i686-w64-mingw32-gcc-win32
CXX := $(TOOLCHAIN)/usr/bin/i686-w64-mingw32-g++-win32
WINDRES := $(TOOLCHAIN)/usr/bin/i686-w64-mingw32-windres
BUILD_DIR := build
TARGET := $(BUILD_DIR)/Pixelblock.exe
SOURCES := src/main.cpp
HEADERS := src/app.hpp src/audio.hpp src/core.hpp src/localization.hpp src/katakana_font.hpp src/icons.hpp src/aircraft.hpp \
	src/menu.hpp src/renderer.hpp src/games/tetris.hpp src/games/snake.hpp \
	src/games/breakout.hpp src/games/sokoban.hpp src/games/racing.hpp src/games/airfight.hpp
OBJECTS := $(BUILD_DIR)/xp_compat.o

# 32-bit build with a Windows XP subsystem version: one executable runs on
# XP through Windows 11 (64-bit Windows uses WOW64).
CXXFLAGS := -O2 -std=c++17 -Wall -Wextra -pedantic -mwindows -Isrc \
	-fno-threadsafe-statics -DWINVER=0x0501 -D_WIN32_WINNT=0x0501
CFLAGS := -O2 -Wall -Wextra -pedantic -DWINVER=0x0501 -D_WIN32_WINNT=0x0501
LDFLAGS := -static -static-libgcc -static-libstdc++ -mwindows \
	-Wl,--major-subsystem-version,5 -Wl,--minor-subsystem-version,1
LDLIBS := -lgdi32 -lwinmm -luser32

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(SOURCES) $(HEADERS) src/app.rc assets/pixelblock.ico $(OBJECTS)
	mkdir -p $(BUILD_DIR)
	$(WINDRES) -O coff -i src/app.rc -o $(BUILD_DIR)/app.res
	$(CXX) $(CXXFLAGS) $(SOURCES) $(OBJECTS) $(BUILD_DIR)/app.res -o $@ $(LDFLAGS) $(LDLIBS)

$(BUILD_DIR)/xp_compat.o: src/xp_compat.c
	mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf $(BUILD_DIR)/Pixelblock.exe $(BUILD_DIR)/app.res $(OBJECTS)
