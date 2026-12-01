TARGET = PSPPerfMEQual
OBJS = main.o
CFLAGS = -O2 -G0 -Wall -Wextra -Werror -std=gnu99
LDFLAGS = -Wl,-Map,PSPPerfMEQual.map
LIBS = -lpsppower
EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = PSPPerf ME Qualification
PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
