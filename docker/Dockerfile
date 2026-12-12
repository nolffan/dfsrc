# The build image: Ubuntu 24.04 with its distro Wine (32-bit) and Python 3,
# objdump (binutils), which the reconstruction tools disassemble with, and
# what the scripted playtest needs (Xvfb, xdotool, xwd, ImageMagick, Mesa),
# and the mingw-w64 cross compiler (32-bit, win32 threads) that builds the
# modern build's binkw32.dll and its FFmpeg libraries (build/bink.sh).
#
# The Makefile builds it as `dfsrc-build` and runs every step in a throwaway
# container with the checkout mounted at /repo, as the invoking user.
# Nothing from the repository, the toolchain or the game is in the image.
#
# Why a container: Wine is the only way to run the 2000-era compilers, and
# Ubuntu 24.04's Wine 9.0 is the one our other projects' builds are known to
# work with.
FROM ubuntu:24.04

ENV DEBIAN_FRONTEND=noninteractive PYTHONDONTWRITEBYTECODE=1
RUN dpkg --add-architecture i386 \
 && apt-get update -qq \
 && apt-get install -y -qq \
        wine wine32:i386 \
        python3 binutils \
        xvfb xauth xdotool x11-apps imagemagick \
        libgl1:i386 libglu1-mesa:i386 libgl1-mesa-dri:i386 \
        procps make \
        gcc-mingw-w64-i686-win32 \
 && rm -rf /var/lib/apt/lists/*

COPY entry.sh /usr/local/bin/dfsrc-entry
RUN chmod 755 /usr/local/bin/dfsrc-entry
ENTRYPOINT ["/usr/local/bin/dfsrc-entry"]
CMD ["bash"]
