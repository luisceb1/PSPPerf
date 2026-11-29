TARGET = PSPPixel
OBJS = main.o
INCDIR = ../../accel/include ../../src
LIBDIR = ../../accel/build-psp
CFLAGS = -O2 -G0 -Wall -Wextra -Werror -std=gnu99
LDFLAGS += -Wl,-Map,PSPPixel.map
LIBS = -lpspperf_accel -lpsppower
EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = PSPPerf Pixel Lab v1
PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
$(TARGET).elf: ../../accel/build-psp/libpspperf_accel.a
