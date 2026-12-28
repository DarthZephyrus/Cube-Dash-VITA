#!/bin/sh
set -eu
src=${VGL_SRC:-$HOME/vita-dev/toolkit/vitaGL}
mkdir -p gl
(cd "$src" && tar --exclude='*.o' -cf - source Makefile COPYING COPYING.LESSER) | tar -xf - -C gl
sed -i 's/$(shell git rev-parse --short HEAD)/local/' gl/Makefile
make -C gl -B -j4 NO_SPLASHSCREEN=1 NO_DEBUG=1 ENABLE_LEGACY_PIPELINE=1
