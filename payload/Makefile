PS5_PAYLOAD_SDK ?= /opt/ps5-payload-sdk
ifeq ($(wildcard $(PS5_PAYLOAD_SDK)/toolchain/prospero.mk),)
PS5_PAYLOAD_SDK := /opt/ps5-payload-sdk
endif
include $(PS5_PAYLOAD_SDK)/toolchain/prospero.mk

.DEFAULT_GOAL := all
.PHONY: all clean

all: build/bo3-zombies-setup.elf build/bo3-zombies-menu.elf

build/bo3-zombies-setup.elf: main.c Makefile
	mkdir -p build
	$(CC) -std=c17 -D_POSIX_C_SOURCE=200809L -O2 -Wall -Wextra -Werror -o $@ main.c

build/menu_html.h: menu.html
	mkdir -p build
	xxd -i -n bo3_menu_html $< > $@

build/bo3-zombies-menu.elf: menu.c build/menu_html.h Makefile
	$(CC) -std=c17 -O2 -Wall -Wextra -Werror -Ibuild -o $@ menu.c -levent -lScePad -lSceUserService -lSceSystemService

clean:
	rm -f build/bo3-zombies-setup.elf build/bo3-zombies-menu.elf build/menu_html.h
