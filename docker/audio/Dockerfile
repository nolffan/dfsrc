# A test image for the comparison of the sound (build/cmp/README.md): the
# build image and a PulseAudio server. build/run.sh (RUN_AUDIO=pulse) starts
# PulseAudio with a null sink, which has a clock, and records its monitor:
# the sound of the game in real time. Build it with
#   docker build -t dfsrc-audio docker/audio
FROM dfsrc-build
RUN apt-get update -qq \
 && apt-get install -y -qq --no-install-recommends pulseaudio pulseaudio-utils libpulse0:i386 \
 && rm -rf /var/lib/apt/lists/*
