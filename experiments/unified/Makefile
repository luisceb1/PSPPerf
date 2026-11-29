TARGET = PSPPerfUnified
OBJS = main.o baseline_suite.o pixel_suite.o bench.o storage.o vector.o vector_vfpu.o fixed.o ge_transfer.o pcm.o audio_timing.o audio_output.o
VPATH = ../../src
INCDIR = ../../src ../../accel/include ../pixels
LIBDIR = ../../accel/build-psp
CFLAGS = -O2 -G0 -Wall -Wextra -std=gnu99
LDFLAGS += -Wl,-Map,PSPPerfUnified.map
LIBS = -lpspperf_accel -lpspgu -lpspge -lpsppower -lpspaudio
EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = PSPPerf Unified Lab 0.7-dev
PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
baseline_suite.o: ../../src/main.c
	$(CC) $(CFLAGS) -DPSPPERF_SUITE_ONLY -c $< -o $@
pixel_suite.o: ../pixels/main.c ../pixels/fixture.h
	$(CC) $(CFLAGS) -DPSPPERF_SUITE_ONLY -c $< -o $@
$(TARGET).elf: ../../accel/build-psp/libpspperf_accel.a
