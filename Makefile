# ====================================================================
#  SmartCar_Control — GNU ARM GCC Makefile
# ====================================================================
#  Usage:
#    make boot        — Build bootloader image
#    make app         — Build application image
#    make all         — Build both
#    make clean       — Remove build artifacts
# ====================================================================

# ---- Toolchain ----
TOOLCHAIN  ?= arm-none-eabi-
CC         := $(TOOLCHAIN)gcc
AS         := $(TOOLCHAIN)gcc -x assembler-with-cpp
LD         := $(TOOLCHAIN)gcc
OBJCOPY    := $(TOOLCHAIN)objcopy
SIZE       := $(TOOLCHAIN)size
GDB        := $(TOOLCHAIN)gdb
RM         := rm -f

# ---- Device ----
MCU        := cortex-m3
FPU        :=
FLOAT_ABI  :=

# ---- Directories ----
BUILD_DIR  := build
HAL_DIR    := Drivers/STM32F1xx_HAL_Driver
CMSIS_DIR  := Drivers/CMSIS

# ---- Include paths ----
INCLUDES   := -I Inc \
              -I App \
              -I Algorithm \
              -I Driver \
              -I Device \
              -I Bootloader/inc \
              -I $(HAL_DIR)/Inc \
              -I $(CMSIS_DIR)/Device/ST/STM32F1xx/Include \
              -I $(CMSIS_DIR)/Include

# ---- Source files (shared) ----
DRIVER_SRC := Driver/gpio.c Driver/iic.c Driver/uart.c Driver/timer.c Driver/adc.c

ALGO_SRC   := Algorithm/filter.c Algorithm/pid.c Algorithm/mahony.c \
              Algorithm/attitude.c

DEVICE_SRC := Device/motor.c Device/encoder.c Device/mpu6050.c Device/oled.c

APP_SRC    := App/car_control.c App/debug.c

BL_SRC     := Bootloader/src/flash_if.c Bootloader/src/ymodem.c \
              Bootloader/src/crc.c

HAL_SRC    := $(HAL_DIR)/Src/stm32f1xx_hal.c \
              $(HAL_DIR)/Src/stm32f1xx_hal_gpio.c \
              $(HAL_DIR)/Src/stm32f1xx_hal_rcc.c \
              $(HAL_DIR)/Src/stm32f1xx_hal_tim.c \
              $(HAL_DIR)/Src/stm32f1xx_hal_uart.c \
              $(HAL_DIR)/Src/stm32f1xx_hal_adc.c \
              $(HAL_DIR)/Src/stm32f1xx_hal_flash.c \
              $(HAL_DIR)/Src/stm32f1xx_hal_flash_ex.c \
              $(HAL_DIR)/Src/stm32f1xx_hal_pwr.c \
              $(HAL_DIR)/Src/stm32f1xx_hal_cortex.c \
              $(HAL_DIR)/Src/stm32f1xx_hal_dma.c \
              $(HAL_DIR)/Src/stm32f1xx_hal_gpio_ex.c

CMSIS_SRC  := $(CMSIS_DIR)/Device/ST/STM32F1xx/Source/Templates/system_stm32f1xx.c

STARTUP    := Startup/startup_stm32f103xe.s

LINKER_APP := Linker/STM32F103ZETx_FLASH.ld
LINKER_BL  := Linker/STM32F103ZETx_BOOT.ld

# ---- Compiler flags ----
CFLAGS     := -mcpu=$(MCU) -mthumb $(FPU) $(FLOAT_ABI) \
              -DSTM32F103xE -DUSE_HAL_DRIVER \
              -Wall -Werror -Wno-unused-function -Wno-unused-variable \
              -O2 -ffunction-sections -fdata-sections \
              $(INCLUDES)

# ---- Linker flags ----
LDFLAGS    := -mcpu=$(MCU) -mthumb $(FPU) $(FLOAT_ABI) \
              -Wl,--gc-sections -Wl,-Map=$(BUILD_DIR)/$@.map \
              -specs=nano.specs -u _printf_float -u _scanf_float

# ====================================================================
#  Application build
# ====================================================================
APP_OBJS   := $(BUILD_DIR)/app/startup.o \
              $(addprefix $(BUILD_DIR)/app/, \
                system_stm32f1xx.o main.o \
                $(notdir $(APP_SRC:.c=.o)) \
                $(notdir $(DRIVER_SRC:.c=.o)) \
                $(notdir $(ALGO_SRC:.c=.o)) \
                $(notdir $(DEVICE_SRC:.c=.o)) \
                $(notdir $(HAL_SRC:.c=.o)))

app: $(BUILD_DIR)/app/SmartCar_App.elf

$(BUILD_DIR)/app/SmartCar_App.elf: $(APP_OBJS) $(LINKER_APP)
	@mkdir -p $(@D)
	$(LD) $(APP_OBJS) $(LDFLAGS) -T $(LINKER_APP) -o $@
	$(OBJCOPY) -O ihex $@ $(BUILD_DIR)/app/SmartCar_App.hex
	$(OBJCOPY) -O binary $@ $(BUILD_DIR)/app/SmartCar_App.bin
	$(SIZE) $@

# App specific: main.c
$(BUILD_DIR)/app/main.o: App/main.c
	@mkdir -p $(@D)
	$(CC) -c $(CFLAGS) -o $@ $<

# ====================================================================
#  Bootloader build
# ====================================================================
BL_OBJS    := $(BUILD_DIR)/bl/boot_startup.o \
              $(addprefix $(BUILD_DIR)/bl/, \
                system_stm32f1xx.o boot_main.o \
                $(notdir $(BL_SRC:.c=.o)) \
                $(notdir $(filter-out iic.o timer.o adc.o, $(notdir $(DRIVER_SRC:.c=.o)))) \
                $(notdir $(HAL_SRC:.c=.o)))

# Bootloader uses a subset of drivers: gpio, uart (no iic/timer/adc)
BL_DRIVER  := Driver/gpio.c Driver/uart.c

boot: $(BUILD_DIR)/bl/SmartCar_BL.elf

$(BUILD_DIR)/bl/SmartCar_BL.elf: $(BL_OBJS) $(LINKER_BL)
	@mkdir -p $(@D)
	$(LD) $(BL_OBJS) $(LDFLAGS) -T $(LINKER_BL) -o $@
	$(OBJCOPY) -O ihex $@ $(BUILD_DIR)/bl/SmartCar_BL.hex
	$(OBJCOPY) -O binary $@ $(BUILD_DIR)/bl/SmartCar_BL.bin
	$(SIZE) $@

# Bootloader specific: boot_main.c
$(BUILD_DIR)/bl/boot_main.o: Bootloader/src/boot_main.c
	@mkdir -p $(@D)
	$(CC) -c $(CFLAGS) -DBUILD_BOOTLOADER -o $@ $<

# ====================================================================
#  Generic compilation rules
# ====================================================================

# Start-up
$(BUILD_DIR)/app/startup.o: $(STARTUP)
	@mkdir -p $(@D)
	$(AS) -c $(CFLAGS) -o $@ $<

$(BUILD_DIR)/bl/boot_startup.o: $(STARTUP)
	@mkdir -p $(@D)
	$(AS) -c $(CFLAGS) -DBUILD_BOOTLOADER -o $@ $<

# CMSIS system file
$(BUILD_DIR)/app/system_stm32f1xx.o: $(CMSIS_SRC)
	@mkdir -p $(@D)
	$(CC) -c $(CFLAGS) -o $@ $<

$(BUILD_DIR)/bl/system_stm32f1xx.o: $(CMSIS_SRC)
	@mkdir -p $(@D)
	$(CC) -c $(CFLAGS) -o $@ $<

# HAL sources
$(BUILD_DIR)/app/%.o: $(HAL_DIR)/Src/%.c
	@mkdir -p $(@D)
	$(CC) -c $(CFLAGS) -o $@ $<

$(BUILD_DIR)/bl/%.o: $(HAL_DIR)/Src/%.c
	@mkdir -p $(@D)
	$(CC) -c $(CFLAGS) -o $@ $<

# Driver sources
$(BUILD_DIR)/app/%.o: Driver/%.c
	@mkdir -p $(@D)
	$(CC) -c $(CFLAGS) -o $@ $<

$(BUILD_DIR)/bl/%.o: Driver/%.c
	@mkdir -p $(@D)
	$(CC) -c $(CFLAGS) -DBUILD_BOOTLOADER -o $@ $<

# Algorithm sources
$(BUILD_DIR)/app/%.o: Algorithm/%.c
	@mkdir -p $(@D)
	$(CC) -c $(CFLAGS) -o $@ $<

# Device sources
$(BUILD_DIR)/app/%.o: Device/%.c
	@mkdir -p $(@D)
	$(CC) -c $(CFLAGS) -o $@ $<

# Bootloader sources
$(BUILD_DIR)/bl/%.o: Bootloader/src/%.c
	@mkdir -p $(@D)
	$(CC) -c $(CFLAGS) -DBUILD_BOOTLOADER -o $@ $<

# App sources
$(BUILD_DIR)/app/%.o: App/%.c
	@mkdir -p $(@D)
	$(CC) -c $(CFLAGS) -o $@ $<

# ====================================================================
#  Utilities
# ====================================================================

.PHONY: all clean boot app flash_app flash_bl

all: boot app

clean:
	$(RM) -r $(BUILD_DIR)

flash_app: app
	$(GDB) -batch -ex "target extended-remote $(JLINK)"
	$(GDB) -batch -ex "monitor reset" -ex "load $(BUILD_DIR)/app/SmartCar_App.hex" -ex "reset run"

flash_bl: boot
	$(GDB) -batch -ex "target extended-remote $(JLINK)"
	$(GDB) -batch -ex "monitor reset" -ex "load $(BUILD_DIR)/bl/SmartCar_BL.hex" -ex "reset run"
