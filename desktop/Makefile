CXX ?= g++
CPPFLAGS ?= -I$(CURDIR)/x11-headers/usr/include -I$(CURDIR)/src
CXXFLAGS ?= -O2 -std=c++17 -Wall -Wextra -pedantic
LDLIBS := -l:libX11.so.6 -lpthread
PREFIX ?= /usr
DESTDIR ?=
BUILD_DIR := build
TARGET := $(BUILD_DIR)/pixelblock

HEADERS := src/core.hpp src/localization.hpp src/katakana_font.hpp src/renderer.hpp src/audio.hpp src/session.hpp \
	src/menu.hpp src/icons.hpp src/aircraft.hpp src/icon.hpp \
	src/games/tetris.hpp src/games/breakout.hpp src/games/snake.hpp \
	src/games/racing.hpp src/games/sokoban.hpp src/games/airfight.hpp

.PHONY: all clean install

all: $(TARGET)

$(TARGET): src/main.cpp $(HEADERS)
	mkdir -p $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) src/main.cpp -o $@ $(LDLIBS)

install: $(TARGET)
	install -Dm755 $(TARGET) $(DESTDIR)$(PREFIX)/bin/pixelblock
	install -Dm644 data/pixelblock.desktop $(DESTDIR)$(PREFIX)/share/applications/pixelblock.desktop
	install -Dm644 data/icons/pixelblock.png $(DESTDIR)$(PREFIX)/share/pixmaps/pixelblock.png
	for size in 16 22 24 32 48 64 128 256; do \
		install -Dm644 data/icons/$$size.png $(DESTDIR)$(PREFIX)/share/icons/hicolor/$${size}x$${size}/apps/pixelblock.png; \
	done

clean:
	rm -rf $(BUILD_DIR)
