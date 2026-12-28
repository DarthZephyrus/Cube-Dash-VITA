CXX = arm-vita-eabi-g++
LIBS = gl/libvitaGL.a -lmathneon -lvitashark -lSceShaccCgExt -ltaihen_stub -lSceShaccCg_stub -lSceLibKernel_stub -lSceAppMgr_stub -lSceAppUtil_stub -lSceCommonDialog_stub -lSceGxm_stub -lSceDisplay_stub -lSceSysmodule_stub -lSceKernelDmacMgr_stub -lSceCtrl_stub -lzip -lz -lm
ASSETS = sce_sys/icon0.png sce_sys/pic0.png $(addprefix sce_sys/livearea/contents/,bg.png startup.png template.xml)
CubeDash-1.02.vpk: gl/libvitaGL.a input.h $(ASSETS) render.h main.cpp game.h levels.inc gap.ld Makefile
	$(CXX) -std=c++17 -O3 -Wl,--strip-debug -Wall -Wextra main.cpp -Wl,-q,-T,gap.ld -o dash.elf -Wl,--start-group $(LIBS) -Wl,--end-group
	vita-elf-create dash.elf dash.velf
	vita-make-fself -s dash.velf eboot.bin
	vita-mksfoex -s TITLE_ID=CDSH00002 -s APP_VER=01.02 "CubeDash" param.sfo
	vita-pack-vpk -s param.sfo -b eboot.bin $(foreach f,$(ASSETS),-a $(f)=$(f)) $@
test: input.h test.cpp game.h levels.inc
	g++ -std=c++17 -O2 -Wall test.cpp -o checks
	./checks

gl/libvitaGL.a:
	sh build-gl.sh
