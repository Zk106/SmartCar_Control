/**
 * @file    motor.c
 * @brief   Motor driver — TB6612FNG dual H-bridge
 *
 * Left motor:  PWM=PA8(TIM1_CH1), DIR1=PC0, DIR2=PC1
 * Right motor: PWM=PA9(TIM1_CH2), DIR1=PC2, DIR2=PC3
 * STBY=PC4 (TB6612 standby, high = enable)
 */
#include "motor.h"
#include "Driver/timer.h"
#include "Driver/gpio.h"
#include "stm32f1xx.h"

static const struct {
    uint8_t ch;     /* TIM channel */
    uint16_t pin1;  /* DIR1 GPIO pin */
    uint16_t pin2;  /* DIR2 GPIO pin */
} motor_cfg[2] = {
    { 1, GPIO_PIN_0, GPIO_PIN_1 },  /* Left */
    { 2, GPIO_PIN_2, GPIO_PIN_3 }   /* Right */
};

void Motor_Init(void)
{
    /* Enable GPIOC clock */
    RCC->APB2ENR |= RCC_APB2ENR_IOPCEN;

    /* PC0-PC3: push-pull output, 2MHz */
    GPIOC->CRL &= ~(GPIO_CRL_CNF0  | GPIO_CRL_MODE0  |
                    GPIO_CRL_CNF1  | GPIO_CRL_MODE1  |
                    GPIO_CRL_CNF2  | GPIO_CRL_MODE2  |
                    GPIO_CRL_CNF3  | GPIO_CRL_MODE3);
    GPIOC->CRL |= (GPIO_CRL_MODE0_1 | GPIO_CRL_MODE1_1 |
                   GPIO_CRL_MODE2_1 | GPIO_CRL_MODE3_1);
    /* CNF=00 (push-pull), MODE=10 (2MHz) */

    /* PC4 (TB6612 STBY): push-pull output, high = enable */
    GPIOC->CRL &= ~(GPIO_CRL_CNF4 | GPIO_CRL_MODE4);
    GPIOC->CRL |= GPIO_CRL_MODE4_1;
    GPIOC->ODR |= GPIO_ODR_ODR4;

    /* TIM1 PWM init */
    TIM_PWM_Init(7199, 0);
}

void Motor_SetSpeed(uint8_t idx, MotorDir dir, uint16_t speed)
{
    if (idx > 1) return;

    switch (dir) {
    case MOTOR_FORWARD:
        GPIO_Set(motor_cfg[idx].pin1, 1);
        GPIO_Set(motor_cfg[idx].pin2, 0);
        break;
    case MOTOR_BACKWARD:
        GPIO_Set(motor_cfg[idx].pin1, 0);
        GPIO_Set(motor_cfg[idx].pin2, 1);
        break;
    case MOTOR_STOP:
        GPIO_Set(motor_cfg[idx].pin1, 0);
        GPIO_Set(motor_cfg[idx].pin2, 0);
        speed = 0;
        break;
    }
    TIM_PWM_SetChannel(motor_cfg[idx].ch, speed);
}

void Motor_SetBoth(int16_t left_speed, int16_t right_speed)
{
    MotorDir dl = (left_speed  >= 0) ? MOTOR_FORWARD : MOTOR_BACKWARD;
    MotorDir dr = (right_speed >= 0) ? MOTOR_FORWARD : MOTOR_BACKWARD;
    Motor_SetSpeed(0, dl, (uint16_t)(left_speed  < 0 ? -left_speed  : left_speed));
    Motor_SetSpeed(1, dr, (uint16_t)(right_speed < 0 ? -right_speed : right_speed));
}

void Motor_Brake(void)
{
    Motor_SetSpeed(0, MOTOR_STOP, 0);
    Motor_SetSpeed(1, MOTOR_STOP, 0);
}
