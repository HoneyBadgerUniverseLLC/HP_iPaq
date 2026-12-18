CC ?= cc
CE_CC ?= arm-mingw32ce-gcc
CE_OBJDUMP ?= arm-mingw32ce-objdump
CFLAGS = -std=c99 -O2 -Wall -Wextra -Werror
CEFLAGS = -std=gnu99 -march=armv4 -marm -Os -Wall -Wextra -Werror -D_WIN32_WCE=0x420 -DUNICODE -D_UNICODE
COMMON = src/engine.c src/appliance.c src/patterns.c
HEADERS = src/engine.h src/appliance.h src/patterns.h
.PHONY: all test inspect
all: build/TesseraGrid.exe
build:
	mkdir -p build
build/host-test: $(COMMON) $(HEADERS) tests/test.c | build
	$(CC) $(CFLAGS) -Isrc $(COMMON) tests/test.c -o $@
build/ce-view-test: tests/ce_view_test.c platform/wince/view.c platform/wince/view.h $(HEADERS) | build
	$(CC) $(CFLAGS) -Isrc -Iplatform/wince platform/wince/view.c tests/ce_view_test.c -o $@
test: build/host-test build/ce-view-test
	./build/host-test
	./build/ce-view-test
build/TesseraGrid.exe: $(COMMON) $(HEADERS) platform/wince/main.c platform/wince/view.c platform/wince/view.h | build
	$(CE_CC) $(CEFLAGS) -Isrc $(COMMON) platform/wince/main.c platform/wince/view.c -static -Wl,--subsystem,wince:4.0 -s -o $@
inspect: build/TesseraGrid.exe
	$(CE_OBJDUMP) -p $<
