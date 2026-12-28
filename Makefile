VITA_CXX := arm-vita-eabi-g++
HOST_CXX ?= g++
BUILD := build
VPK := $(BUILD)/CubeDash-1.1.3.vpk
ASSETS := sce_sys/icon0.png sce_sys/pic0.png $(addprefix sce_sys/livearea/contents/,bg.png startup.png template.xml)
HEADERS := $(wildcard src/*.h src/*.inc)
GL_SOURCES := $(shell find gl/source -type f \( -name '*.h' -o -name '*.c' -o -name '*.cpp' \))
LIBS := -lSceAudio_stub -lSceTouch_stub -lScePower_stub $(BUILD)/libvitaGL.a \
        -lmathneon -lvitashark -lSceShaccCgExt -ltaihen_stub -lSceShaccCg_stub \
        -lSceLibKernel_stub -lSceAppMgr_stub -lSceAppUtil_stub -lSceCommonDialog_stub \
        -lSceGxm_stub -lSceDisplay_stub -lSceSysmodule_stub -lSceKernelDmacMgr_stub \
        -lSceCtrl_stub -lzip -lz -lm

.PHONY: all test clean campaign artwork preview
.DELETE_ON_ERROR:
all: $(VPK)

$(BUILD):
	mkdir -p $@

$(BUILD)/libvitaGL.a: tools/build-gl.sh gl/Makefile $(GL_SOURCES) Makefile | $(BUILD)
	+MAKE="$(MAKE)" sh tools/build-gl.sh

$(BUILD)/dash.elf: src/main.cpp $(HEADERS) gap.ld $(BUILD)/libvitaGL.a Makefile
	$(VITA_CXX) -std=c++17 -O3 -Wall -Wextra -Igl/source -Wl,--strip-debug -Wl,-q,-T,gap.ld $< -o $@ -Wl,--start-group $(LIBS) -Wl,--end-group

$(BUILD)/eboot.bin: $(BUILD)/dash.elf
	vita-elf-create $< $(BUILD)/dash.velf
	vita-make-fself -s $(BUILD)/dash.velf $@

$(BUILD)/param.sfo: Makefile | $(BUILD)
	vita-mksfoex -s TITLE_ID=CDSH00006 -s APP_VER=01.13 "CubeDash 1.1.3" $@

$(VPK): $(BUILD)/eboot.bin $(BUILD)/param.sfo $(ASSETS)
	vita-pack-vpk -s $(BUILD)/param.sfo -b $< $(foreach f,$(ASSETS),-a $(f)=$(f)) $@

$(BUILD)/checks: test/test.cpp test/tests.h $(HEADERS) Makefile | $(BUILD)
	$(HOST_CXX) -std=c++17 -O2 -Wall -Isrc $< -o $@

$(BUILD)/routes: test/routes.cpp $(HEADERS) Makefile | $(BUILD)
	$(HOST_CXX) -std=c++17 -O3 -Wall -Isrc $< -o $@

test: $(BUILD)/checks $(BUILD)/routes
	$(BUILD)/checks
	$(BUILD)/routes

campaign:
	python3 tools/campaign.py

preview:
	mkdir -p $(BUILD)/previews
	python3 tools/preview.py

artwork: | $(BUILD)
	$(HOST_CXX) -std=c++17 -O2 tools/convert.cpp -l:libpng16.so.16 -o $(BUILD)/convert
	$(BUILD)/convert

clean:
	rm -rf build
