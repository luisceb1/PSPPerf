# SPDX-License-Identifier: MIT
# Link check only. No PRX/PBP packaging targets.
TARGET = PSPPerfMELink
OBJS = link_probe.o me-with-bridge.o
CFLAGS = -O2 -G0 -Wall -Wextra -Werror -std=gnu99
LDFLAGS = -Wl,-Map,PSPPerfMELink.map
# The upstream MIST objects contain kernel-only imports. Resolving their
# symbols does not grant user-mode access or qualify the module lifecycle.
LIBS = -lpspsdk -lpspkernel
PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
