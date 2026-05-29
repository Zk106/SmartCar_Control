SmartCar_Control — Keil MDK-ARM 项目
========================================

硬件平台: STM32F103ZET6 (LQFP144, Cortex-M3, 72MHz, 512KB Flash, 64KB SRAM)

===== 快速开始 =====

1. 打开 CubeMX 工程 SmartCar.ioc（项目根目录）
2. Project Manager → Toolchain/IDE 确认设置为 MDK-ARM
3. Project Manager → Code Generator → 勾选
     "Copy only the necessary library files"
     "Generate peripheral initialization as a pair of .c/.h files per peripheral"
   -> 取消勾选 "Keep User Code when regenerating"（我们使用自定义源码）
4. 点 GENERATE CODE —— CubeMX 会在项目根目录生成 Drivers/ 文件夹
   （包含 STM32F1xx_HAL_Driver/ 和 CMSIS/）
5. 打开 Keil MDK v5，分别打开两个工程：

    SmartCar_App.uvprojx   —— 应用程序（48KB 引导偏移）
    SmartCar_BL.uvprojx    —— 引导加载器（起始地址 0x08000000）

===== 两个目标说明 =====

SmartCar_App (应用程序):
  - IROM: 0x08008000, size 0x78000 (480KB)
  - 定义宏: USE_HAL_DRIVER, STM32F103xE
  - 包含: App/ + Algorithm/ + Device/ + Driver/ + HAL_Driver/ + Startup/
  - 系统配置: SystemClock_Config 72MHz (HSE 8MHz x9 PLL)

SmartCar_Bootloader (引导加载器):
  - IROM: 0x08000000, size 0x8000 (32KB)
  - 定义宏: USE_HAL_DRIVER, STM32F103xE, BUILD_BOOTLOADER
  - 包含: Bootloader/src/ + Driver/(uart,gpio) + HAL_Driver/ + Startup/
  - VTOR 自动设为 0x08000000（由 BUILD_BOOTLOADER 控制）

===== 源文件分组 =====

SmartCar_App:
  ├── App/            main.c, car_control.c, debug.c
  ├── Algorithm/      mahony.c, attitude.c, pid.c, filter.c
  ├── Device/         motor.c, encoder.c, mpu6050.c, oled.c
  ├── Driver/         uart.c, iic.c, timer.c, gpio.c, adc.c
  ├── HAL_Driver/     自定义 stm32f1xx_hal_msp.c, stm32f1xx_it.c,
  │                      system_stm32f1xx.c
  │                  + CubeMX 生成的 HAL 库源文件
  └── Startup/        startup_stm32f103xe.s

SmartCar_Bootloader:
  ├── Bootloader/     boot_main.c, flash_if.c, ymodem.c, crc.c
  ├── Driver/         uart.c, gpio.c
  ├── HAL_Driver/     (同上，但不包含 stm32f1xx_it.c)
  └── Startup/        startup_stm32f103xe.s

===== 编译选项 (Keil ARMCC v5) =====

  Device:         STM32F103ZE
  CPU:            Cortex-M3, Little Endian
  FPU:            None (Cortex-M3 无硬件 FPU)
  Optimization:   Level 2 (-O2)
  One ELF per Source:  Yes (--split_sections)
  Warnings:       Level 1
  Linker:         Use Memory Layout from Target Dialog
                  Extra: --keep=*.o(init) --keep=*.o(Reset_Handler)

  Include Paths (App):
    App; Algorithm; Device; Driver; Inc; Src; MDK-ARM;
    Drivers\CMSIS\Include;
    Drivers\CMSIS\Device\ST\STM32F1xx\Include;
    Drivers\STM32F1xx_HAL_Driver\Inc

===== Flash 烧录说明 =====

首次烧录（出厂）:
  1. 编译 SmartCar_BL → 烧录到 0x08000000
  2. 编译 SmartCar_App → 烧录到 0x08008000
  3. 复位后先运行 Bootloader → 3s 超后跳转 App

后续升级:
  - USB-TTL 方式: 通过 USART3（115200）用 YModem 传输固件
  - 蓝牙方式: 通过 HC-06（USART2，9600）用 YModem 传输固件

===== 注意事项 =====

1. 必须先由 CubeMX 生成 HAL Driver 库（Drivers/ 目录），否则编译会报找不到头文件
2. 自定义的 Src/main.c / Src/stm32f1xx_it.c 等不会被 CubeMX 覆盖 ——
   工程显式引用 App/main.c 而非 CubeMX 生成的 main.c
3. Build Output 在 Keil 默认输出目录（Objects/, Listings/）
4. 如需使用 J-Link / ST-Link 调试，在 Options for Target → Debug 中选择对应的调试器
5. TIM1 使用了 Full Remap（CH1=PE9, CH2=PE11），硬件接线须对应
