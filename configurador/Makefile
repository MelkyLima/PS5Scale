ifndef PS5_PAYLOAD_SDK
PS5_PAYLOAD_SDK := $(HOME)/.local/opt/ps5-sdk-v0.50/ps5-payload-sdk
endif
export PS5_PAYLOAD_SDK
include $(PS5_PAYLOAD_SDK)/toolchain/prospero.mk

.DEFAULT_GOAL := ps5scale-opcoes.elf
ps5scale-opcoes.elf: main.c
	$(CC) -std=gnu11 -Wall -Wextra -Werror -O2 -o $@ $<

