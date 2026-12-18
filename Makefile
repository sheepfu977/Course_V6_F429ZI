# NUCLEO-F429ZI, CMSIS
OUT = build_F429ZI
APP = $(OUT)/STM32F429ZI
DEV = CMSIS/Devices/STM32F4xx
CHIP = STMDevices/STM32F429xx
SRC = Core/Src/main.c Core/Src/board.c Core/Src/meter.c \
      CMSIS/Devices/Src/syscalls.c CMSIS/Devices/Src/sysmem.c $(DEV)/Src/system_stm32f4xx.c $(CHIP)/startup_stm32f429xx.s
FLAGS = -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard \
        -DSTM32F429xx -ICMSIS/Include -I$(DEV)/Inc -I$(DEV)/Inc/STM32F429xx \
        -ICore/Inc -Og -g3 -Wall -ffunction-sections -fdata-sections
LD = $(CHIP)/STM32F429ZITx_FLASH.ld
.PHONY: all flash
all: $(APP).elf
	arm-none-eabi-size $<
	arm-none-eabi-objcopy -O binary $< $(APP).bin
	arm-none-eabi-objcopy -O ihex $< $(APP).hex

$(APP).elf: $(SRC) $(wildcard Core/Inc/*.h) $(LD) Makefile | $(OUT)
	arm-none-eabi-gcc $(FLAGS) $(SRC) -T$(LD) --specs=nano.specs --specs=nosys.specs \
	    -Wl,--gc-sections,--no-warn-rwx-segment,-Map=$(APP).map -o $@

$(OUT):
	if not exist $(OUT) mkdir $(OUT)

flash: all
	openocd -f interface/stlink.cfg -f target/stm32f4x.cfg -c "program $(APP).elf verify reset exit"


