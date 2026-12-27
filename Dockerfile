# What ./build compiles in: Debian's compilers and the libraries the engine uses.
# Debian 12 has the same C library as the Flip, glibc 2.36. Anything built on a
# newer system wouldn't start there.
FROM debian:bookworm-slim@sha256:8fc23199a66929a35c183c2592c022cd5a99f07fd512fc0e1b9cee4b7329fe2c

# The X11 packages let SDL also open a window on a desktop, to try a build there.
RUN apt-get update \
 && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
      build-essential bzip2 ca-certificates ccache clang-16 cmake curl git lld-16 \
      ninja-build patch pkg-config rsync xz-utils \
      libasound2-dev libdrm-dev libegl1-mesa-dev libgbm-dev libgles2-mesa-dev libudev-dev \
      libx11-dev libxcursor-dev libxext-dev libxfixes-dev libxi-dev libxkbcommon-dev \
      libxrandr-dev libxss-dev zlib1g-dev \
 && rm -rf /var/lib/apt/lists/*

ENV CC=clang-16 CXX=clang++-16 CFLAGS=-mtune=cortex-a55 CXXFLAGS=-mtune=cortex-a55
SHELL ["/bin/bash", "-euo", "pipefail", "-c"]
COPY unpack sdl-licenses /usr/local/bin/
COPY sdl-egl.patch /tmp/
WORKDIR /tmp

# Screen, sound and buttons. Debian's SDL is older than what the engine needs.
RUN unpack sdl f3bb06f55bed9557227a700af2ea62e49497ebdf58037732a731a5fb3ef8581f \
      https://github.com/libsdl-org/SDL/releases/download/release-3.4.20/SDL3-3.4.20.tar.gz \
 && patch -p1 -d sdl < sdl-egl.patch \
 && cmake -S sdl -B obj -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/deps \
      -DCMAKE_POSITION_INDEPENDENT_CODE=ON \
      -DSDL_SHARED=ON -DSDL_STATIC=OFF -DSDL_EXAMPLES=OFF -DSDL_TESTS=OFF \
      -DSDL_TEST_LIBRARY=OFF -DSDL_KMSDRM=ON -DSDL_OPENGL=OFF -DSDL_OPENGLES=ON \
      -DSDL_X11=ON -DSDL_X11_XTEST=OFF -DSDL_WAYLAND=OFF -DSDL_ALSA=ON -DSDL_IBUS=OFF \
      -DSDL_FCITX=OFF -DSDL_LIBUDEV=ON -DSDL_DEPS_SHARED=ON \
 && cmake --build obj \
 && cmake --install obj \
 && mkdir /deps/licenses \
 && sdl-licenses sdl > /deps/licenses/SDL.txt \
 && rm -rf sdl obj

# Music and movies: only the MP3 and Bink decoders, and nothing under the GPL.
RUN unpack ffmpeg 8c3850283eb25fa026482078a04051e0be17347b09ef81a0849bec15a96e002e \
      https://ffmpeg.org/releases/ffmpeg-9.0.2.tar.xz \
 && cd ffmpeg \
 && ./configure --prefix=/deps --cc="$CC" --enable-static --disable-shared --enable-pic \
      --disable-programs --disable-doc --disable-everything --disable-autodetect --disable-network \
      --disable-avdevice --disable-avfilter --enable-avformat --enable-avcodec --enable-swscale \
      --enable-swresample --enable-decoder=mp3,mp3float,bink,binkaudio_rdft,binkaudio_dct \
      --enable-parser=mpegaudio --enable-demuxer=bink,mp3 --enable-protocol=file \
      > configure.log \
 && grep 'License: LGPL' configure.log \
 && make -j"$(nproc)" \
 && make install \
 && install -D -m 644 COPYING.LGPLv2.1 /deps/licenses/FFmpeg-LGPL-2.1.txt \
 && sed '/\*\//q' libavutil/avsscanf.c > /deps/licenses/FFmpeg-avsscanf-MIT.txt \
 && sed -i 's/-latomic/-l:libatomic.a/g' /deps/lib/pkgconfig/*.pc \
 && cd .. && rm -rf ffmpeg

# The engine can install the game from GOG's installer. The Flip never does, but
# the engine doesn't build without that part, and brings its own patches for it.
RUN unpack xz 507825b599356c10dca1cd720c9d0d0c9d5400b9de300af00e4d1ea150795543 \
      https://github.com/tukaani-project/xz/releases/download/v5.8.1/xz-5.8.1.tar.gz \
 && cmake -S xz -B obj -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/deps \
      -DCMAKE_POSITION_INDEPENDENT_CODE=ON -DBUILD_SHARED_LIBS=OFF -DBUILD_TESTING=OFF \
      -DXZ_NLS=OFF -DXZ_DOC=OFF -DXZ_TOOL_XZ=OFF -DXZ_TOOL_XZDEC=OFF -DXZ_TOOL_LZMADEC=OFF \
      -DXZ_TOOL_LZMAINFO=OFF -DXZ_TOOL_SCRIPTS=OFF -DXZ_SANDBOX=no -DXZ_THREADS=posix \
 && cmake --build obj \
 && cmake --install obj \
 && install -D -m 644 xz/COPYING.0BSD /deps/licenses/liblzma.txt \
 && mkdir /sources && mv xz /sources/ && rm -rf obj
RUN cd /sources \
 && unpack innoextract 6344a69fc1ed847d4ed3e272e0da5998948c6b828cb7af39c6321aba6cf88126 \
      https://constexpr.org/innoextract/files/innoextract-1.9.tar.gz \
 && unpack bzip2 ab5a03176ee106d3f0fa90e381da478ddae405918153cca248e682cd0c4a2269 \
      https://sourceware.org/pub/bzip2/bzip2-1.0.8.tar.gz \
 && unpack boost 85a33fa22621b4f314f8e85e1a5e2a9363d22e4f4992925d4bb3bc631b5a0c7a \
      https://archives.boost.io/release/1.89.0/source/boost_1_89_0.tar.bz2 \
      boost_1_89_0/{boost,libs/filesystem/src,libs/iostreams/src,LICENSE_1_0.txt} \
 && cp innoextract/LICENSE /deps/licenses/innoextract.txt \
 && cp bzip2/LICENSE /deps/licenses/bzip2.txt \
 && cp boost/LICENSE_1_0.txt /deps/licenses/Boost.txt

# x86recomp turns the game's program into C++, and stands in for Windows. The
# engine patches it, so it stays packed until ./build. The versions are the ones
# that the engine and x86recomp ask for.
RUN cd /deps \
 && unpack softfloat 8e3a710fb61480efc13d81e86d61d3fa9a065502843fd94e8c07bd0e51738640 \
      https://codeload.github.com/ucb-bar/berkeley-softfloat-3/legacy.tar.gz/5c06db33fc1e2130f67c045327b0ec949032df1d \
 && unpack zydis dcc31180a31e7f568d79d55f8181bd961981559a5666bf6fac43a69ad8b406bf \
      https://codeload.github.com/zyantific/zydis/legacy.tar.gz/a2278f1d254e492f6a6b39f6cb5d1f5d515659dc \
 && rmdir zydis/dependencies/zycore \
 && unpack zydis/dependencies/zycore 828f2e2e502c4a339c53162b865afd13de80fdfa068a9ba18032e743243027ea \
      https://codeload.github.com/zyantific/zycore-c/legacy.tar.gz/0b2432ced0884fd152b471d97ecf0258ff4d859f \
 && cp softfloat/COPYING.txt licenses/SoftFloat.txt \
 && curl -fsSL --retry 3 -o x86recomp.tar.gz \
      https://codeload.github.com/JTM-rootstorm/x86recomp/legacy.tar.gz/1c90fe3a5dad37d0cca551fc9c8ab66a106ede1e \
 && curl -fsSL --retry 3 -o stb_truetype.h \
      https://raw.githubusercontent.com/nothings/stb/9f755b604db3492df2cbeb39bf84b81e3e3932e3/stb_truetype.h \
 && printf '%s  %s\n' \
      0b8dcb1d281a7e898af106d83a0c58b17c83edb84b65a31063a7b4b04ab421a4 x86recomp.tar.gz \
      428cfe93520f2aed5e413a220b0db5bba5b17e2ebe5a64e4a8efa9eeeb67ec5f stb_truetype.h \
    | sha256sum -c - \
 && sed -n '/^This software is available under 2 licenses/,/^\*\//p' stb_truetype.h | grep -v '^\*/' > licenses/stb_truetype.txt

# x86recomp also lists CORE-MATH, for 64-bit programs. This game isn't one, so
# nothing of it is compiled, but CMake wants to see that its files are there.
RUN mkdir -p /deps/coremath/src/binary{32,64} && cd /deps/coremath/src \
 && for function in acos asin atan atan2 cos log log2 log10 pow sin tan; do \
      mkdir binary32/$function && touch binary32/$function/${function}f.c; \
    done \
 && for function in atan cos exp log pow sin; do \
      mkdir binary64/$function && touch binary64/$function/$function.c; \
    done

# Licenses that nothing above brings along. Two of the engine's fonts are from
# another Noto project than the license beside them. And every program gets
# small pieces of the compiler and the C library.
RUN cd /deps/licenses \
 && curl -fsSL --retry 3 -o Noto-symbols-OFL.txt \
      https://raw.githubusercontent.com/notofonts/symbols/c42cbaee99cb13013814864f8081d8c18656ec02/OFL.txt \
 && echo 'b118dd41337806a5d4797052c77caf3bd096aed783e5eb21b4d11154351e1ac0  Noto-symbols-OFL.txt' | sha256sum -c - \
 && cp /usr/share/doc/gcc-12-base/copyright GCC-runtime.txt \
 && cp /usr/share/common-licenses/GPL-3 GPL-3.txt \
 && cp /usr/share/doc/libc6-dev/copyright glibc.txt
