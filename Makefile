TARGET = PSPPerf
OBJS = src/main.o src/bench.o src/storage.o src/vector.o src/vector_vfpu.o src/fixed.o src/ge_transfer.o src/pcm.o src/audio_timing.o src/audio_output.o
CFLAGS = -O2 -G0 -Wall -Wextra -std=gnu99
# Optional user-supplied pthread archive search path, ahead of SDK libraries.
LIBDIR := $(PSPPERF_PTHREAD_DIR)
LDFLAGS += -Wl,-Map,PSPPerf.map
LIBS = -lpspgu -lpspge -lpsppower -lpspaudio
EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = PSPPerf 0.6 RC1
PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
