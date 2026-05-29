#include "gpio.h"
#include "stm32f1xx_hal.h"

/* Pin mapping: GPIO_PIN_x are defined in stm32f1xx_hal_gpio.h */
static const struct {
    GPIO_TypeDef *port;
    uint16_t      pin;
} pin_map[] = {
    { GPIOC, GPIO_PIN_0 },  /* Motor1 DIR1 */
    { GPIOC, GPIO_PIN_1 },  /* Motor1 DIR2 */
    { GPIOC, GPIO_PIN_2 },  /* Motor2 DIR1 */
    { GPIOC, GPIO_PIN_3 },  /* Motor2 DIR2 */
    { GPIOC, GPIO_PIN_4 },  /* TB6612 STBY */
    { GPIOE, GPIO_PIN_0 },  /* KEY1 */
    { GPIOE, GPIO_PIN_1 },  /* KEY2 */
    { GPIOB, GPIO_PIN_0 },  /* MPU6050 INT */
};

void GPIO_Init(void)
{
    /* CubeMX generates all GPIO init in gpio.c */
}

void GPIO_Set(uint16_t pin, uint8_t level)
{
    for (int i = 0; i < sizeof(pin_map)/sizeof(pin_map[0]); i++) {
        if (pin_map[i].pin == pin) {
            HAL_GPIO_WritePin(pin_map[i].port, pin,
                              level ? GPIO_PIN_SET : GPIO_PIN_RESET);
            return;
        }
    }
}

uint8_t GPIO_Read(uint16_t pin)
{
    for (int i = 0; i < sizeof(pin_map)/sizeof(pin_map[0]); i++) {
        if (pin_map[i].pin == pin)
            return (HAL_GPIO_ReadPin(pin_map[i].port, pin) == GPIO_PIN_SET) ? 1 : 0;
    }
    return 0;
}

void GPIO_Toggle(uint16_t pin)
{
    for (int i = 0; i < sizeof(pin_map)/sizeof(pin_map[0]); i++) {
        if (pin_map[i].pin == pin) {
            HAL_GPIO_TogglePin(pin_map[i].port, pin);
            return;
        }
    }
}
