ifndef PS5_PAYLOAD_SDK
$(error Defina PS5_PAYLOAD_SDK para o SDK instalado)
endif
include $(PS5_PAYLOAD_SDK)/toolchain/prospero.mk

.DEFAULT_GOAL := diagnostico.elf
diagnostico.elf: main.c
	$(CC) -std=c11 -Wall -Wextra -Werror -o $@ $< -lSceSystemService
