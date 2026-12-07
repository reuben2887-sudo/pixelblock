LLVM ?= $(CURDIR)/toolchain/clang-root/usr/lib/llvm-18
SDK ?= $(CURDIR)/toolchain/iPhoneOS13.7.sdk
CXX := $(LLVM)/bin/clang++
TARGET := arm64-apple-ios13.0

BUILD ?= build
APPNAME ?= Pixelblock
ICONS ?= icons
PLIST ?= src/Info.plist
IPA ?= pixelblock-2.0.0-ios.ipa
EXTRA_CXXFLAGS ?=
EXTRA_LDFLAGS ?=

APP := $(BUILD)/Payload/$(APPNAME).app

ARCH := -target $(TARGET) -isysroot $(SDK) -miphoneos-version-min=13.0
CXXFLAGS := $(ARCH) -std=c++17 -fobjc-arc -stdlib=libc++ -nostdinc++ -isystem $(LLVM)/include/c++/v1 -O2 -Wall -Wextra -Isrc $(EXTRA_CXXFLAGS)
LDFLAGS := $(ARCH) -stdlib=libc++ -nostdinc++ -fuse-ld=lld -Wl,-dead_strip -Wl,-e,_main $(EXTRA_LDFLAGS)
FRAMEWORKS := -framework UIKit -framework Foundation -framework QuartzCore \
	-framework AVFoundation -framework CoreGraphics

SOURCES := src/app.mm src/game_view.mm src/controls_view.mm
OBJECTS := $(patsubst src/%.mm,$(BUILD)/%.o,$(SOURCES))
ICONFILES := $(ICONS)/AppIcon60x60.png $(ICONS)/AppIcon60x60@2x.png $(ICONS)/AppIcon60x60@3x.png \
	$(ICONS)/Icon-60.png $(ICONS)/Icon-60@2x.png $(ICONS)/Icon-60@3x.png \
	$(ICONS)/AppIcon76x76.png $(ICONS)/AppIcon76x76@2x.png $(ICONS)/AppIcon83.5x83.5@2x.png \
	$(ICONS)/AppIcon1024.png

ifeq ($(DEBUG),1)
CXXFLAGS += -DPIXELBOY_INPUT_DEBUG
endif

.PHONY: all ipa clean

all: $(APP)/$(APPNAME)

$(BUILD)/%.o: src/%.mm
	@mkdir -p $(BUILD)
	PATH="$(LLVM)/bin:$$PATH" LD_LIBRARY_PATH="$(LLVM)/../x86_64-linux-gnu:$(LLVM)/lib:$$LD_LIBRARY_PATH" \
		$(CXX) $(CXXFLAGS) -c $< -o $@

$(APP)/$(APPNAME): $(OBJECTS) $(PLIST) $(ICONFILES)
	@mkdir -p $(APP)
	PATH="$(LLVM)/bin:$$PATH" LD_LIBRARY_PATH="$(LLVM)/../x86_64-linux-gnu:$(LLVM)/lib:$$LD_LIBRARY_PATH" \
		$(CXX) $(OBJECTS) -o $@ $(LDFLAGS) $(FRAMEWORKS)
	cp $(PLIST) $(APP)/Info.plist
	cp $(ICONFILES) $(APP)/
	cp -R src/en.lproj src/zh-Hans.lproj src/zh-Hant.lproj src/ja.lproj $(APP)/
	printf 'APPL????' > $(APP)/PkgInfo

ipa: $(APP)/$(APPNAME)
	cp $(ICONS)/AppIcon1024.png $(BUILD)/iTunesArtwork
	cd $(BUILD) && zip -9 -q -r "$(abspath $(IPA))" iTunesArtwork Payload

clean:
	rm -rf build build-alt
