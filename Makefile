TARGET = PSPPerf
OBJS = src/main.o src/bench.o src/storage.o src/vector.o src/vector_vfpu.o src/fixed.o
CFLAGS = -O2 -G0 -Wall -Wextra -std=gnu99
LIBS = -lpsppower
EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = PSPPerf 0.3
PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
