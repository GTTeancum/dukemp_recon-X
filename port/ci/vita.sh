#!/bin/sh
# For .github/workflows/port.yml: SDL3 and vitaGL for the Vita, and the licences of what the program has inside.  sh port/ci/vita.sh COMMIT OF VITAGL
# SDL without its OpenGL: that needs a driver whose source says "all rights reserved" (PVR_PSP2). vitaGL is free and draws beside SDL. The one in VitaSDK does not keep the
# compiled shaders, so the game would stop for a moment at each new one, every time it is started.
set -e
make_quiet() { "$@" > ../deps/log.txt 2>&1 || { tail -50 ../deps/log.txt; exit 1; }; }
make_quiet cmake -S ../deps/SDL -B ../deps/b -G Ninja -DCMAKE_TOOLCHAIN_FILE="$VITASDK/share/vita.toolchain.cmake" -DCMAKE_C_FLAGS=-fno-short-enums -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$PWD/../deps/sdl" -DSDL_TEST_LIBRARY=OFF -DSDL_SHARED=OFF -DSDL_STATIC=ON
make_quiet ninja -C ../deps/b install
git init -q ../deps/vitaGL
git -C ../deps/vitaGL fetch -q --depth 1 https://github.com/Rinnegatamante/vitaGL "$1"
git -C ../deps/vitaGL checkout -q FETCH_HEAD
make_quiet make -C ../deps/vitaGL -j4 HAVE_SHADER_CACHE=1 HAVE_SHARK_LOG=1 LOG_ERRORS=2 NO_SPLASHSCREEN=1 install
mkdir -p ../deps/licences
get() { curl -sSfL "https://raw.githubusercontent.com/$1" -o "../deps/licences/$2.txt"; }
cat ../deps/vitaGL/COPYING.LESSER ../deps/vitaGL/COPYING > ../deps/licences/vitaGL.txt
get Rinnegatamante/vitaShaRK/master/LICENSE vitaShaRK
get bythos14/SceShaccCgExt/main/LICENSE SceShaccCgExt
get yifanlu/taiHEN/master/LICENSE taiHEN
get vitasdk/newlib/vita/COPYING.NEWLIB newlib
get vitasdk/vita-headers/master/LICENSE.md vita-headers
curl -sSfL https://raw.githubusercontent.com/Rinnegatamante/math-neon/0faab814782c071ff4015527f1ca955ab1ccc470/source/math_sinf.c | sed -n '2,/^\*\//p' | sed '$d' > ../deps/licences/math-neon.txt
