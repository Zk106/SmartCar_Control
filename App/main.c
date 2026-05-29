/**
 * @file    main.c
 * @brief   SmartCar main — time-slice round-robin scheduler
 *
 * Task schedule (10ms base tick from SysTick):
 *   10ms  — PID control loop (CarControl_Tick)
 *   50ms  — Sensor data → telemetry (placeholder)
 *   100ms — OLED display refresh
 *   500ms — UART debug output
 */
#include "stm32f1xx_hal.h"
#include "Driver/timer.h"
#include "Driver/uart.h"
#include "Driver/iic.h"
#include "Driver/adc.h"
#include "Driver/gpio.h"
#include "Device/motor.h"
#include "Device/encoder.h"
#include "Device/mpu6050.h"
#include "Device/oled.h"
#include "App/car_control.h"
#include <stdio.h>

/* ------------------------------------------------------------------ */
/*  Timing (driven by SysTick_1ms)                                    */
/* ------------------------------------------------------------------ */
static volatile uint32_t sys_tick = 0;

void SysTick_Handler(void)
{
    sys_tick++;
    HAL_IncTick();
}

static uint32_t millis(void) { return sys_tick; }

/* Forward declarations for task handlers */
static void on_sensor_tick(void);
static void on_display_tick(void);
static void on_debug_tick(void);

/* ------------------------------------------------------------------ */
/*  Main                                                               */
/* ------------------------------------------------------------------ */
int main(void)
{
    /* ---- HAL & System ---- */
    HAL_Init();
    SystemClock_Config();
    GPIO_Init();

    /* ---- Driver init ---- */
    UART_Init(115200, 115200);
    TIM_PWM_Init(7199, 0);      /* 72MHz / (7199+1) = 10kHz PWM */
    IIC_Init();
    ADC_Init();

    /* ---- Device init ---- */
    Motor_Init();
    Encoder_Init();
    MPU6050_Init();
    OLED_Init();

    /* ---- Control init ---- */
    CarControl_Init();

    /* ---- Bootloader check ---- */
    UART_Printf("\n=== SmartCar Control System v1.0 ===\n");
    OLED_ShowString(0, 0, "SmartCar v1.0");
    OLED_Refresh();

    /* ---- Task timestamps ---- */
    uint32_t ts_ctrl  = 0;
    uint32_t ts_sense = 0;
    uint32_t ts_disp  = 0;
    uint32_t ts_debug = 0;

    /* ---- Main loop ---- */
    while (1) {
        uint32_t now = millis();

        if (now - ts_ctrl >= 10)    { ts_ctrl  = now; CarControl_Tick(); }
        if (now - ts_sense >= 50)   { ts_sense = now; on_sensor_tick();  }
        if (now - ts_disp >= 100)   { ts_disp  = now; on_display_tick(); }
        if (now - ts_debug >= 500)  { ts_debug = now; on_debug_tick();   }
    }
}

/* ================================================================== */
/*  Task handlers                                                      */
/* ================================================================== */

static void on_sensor_tick(void)
{
    /* Sensor telemetry collected in CarControl_Tick at 10ms */
}

static void on_display_tick(void)
{
    CarTelemetry *tel = CarControl_GetTelemetry();
    char line[22];

    /* Line 0: mode + speed */
    sprintf(line, "SPD:%5.1f", (double)tel->actual_speed);
    OLED_ShowString(0, 0, line);

    /* Line 1: angle */
    sprintf(line, "ANG:%5.1f", (double)tel->actual_angle);
    OLED_ShowString(0, 2, line);

    /* Line 2: PWM */
    sprintf(line, "PWM:%4d %4d", tel->pwm_left, tel->pwm_right);
    OLED_ShowString(0, 4, line);

    OLED_Refresh();
}

static void on_debug_tick(void)
{
    CarTelemetry *tel = CarControl_GetTelemetry();
    UART_Printf("SPD=%.1f ANG=%.1f GZ=%.1f PWM=%d,%d\n",
                (double)tel->actual_speed,
                (double)tel->actual_angle,
                (double)tel->gyro_z,
                tel->pwm_left, tel->pwm_right);
}

/* ================================================================== */
/*  System Clock: HSE 8MHz → PLL → 72MHz                               */
/* ================================================================== */
void SystemClock_Config(void)
{
    /* Enable HSE */
    RCC->CR |= RCC_CR_HSEON;
    while (!(RCC->CR & RCC_CR_HSERDY));

    /* Flash: 2 wait states for 72MHz */
    FLASH->ACR = FLASH_ACR_PRFTBE | FLASH_ACR_LATENCY_2;

    /* PLL: HSE × 9 = 72MHz (HSE=8MHz, PLLMUL=9) */
    RCC->CFGR &= ~RCC_CFGR_PLLSRC;
    RCC->CFGR |= RCC_CFGR_PLLSRC_HSE_PREDIV;
    RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_PLLMULL) | RCC_CFGR_PLLMULL9;
    RCC->CR  |= RCC_CR_PLLON;
    while (!(RCC->CR & RCC_CR_PLLRDY));

    /* Switch SYSCLK to PLL */
    RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW) | RCC_CFGR_SW_PLL;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL);

    /* APB prescalers: APB1 = 36MHz, APB2 = 72MHz */
    RCC->CFGR |= RCC_CFGR_PPRE2_DIV1;   /* APB2 = SYSCLK / 1 = 72MHz */
    RCC->CFGR |= RCC_CFGR_PPRE1_DIV2;   /* APB1 = SYSCLK / 2 = 36MHz */

    SystemCoreClock = 72000000;
}

void Error_Handler(void) { while (1); }
