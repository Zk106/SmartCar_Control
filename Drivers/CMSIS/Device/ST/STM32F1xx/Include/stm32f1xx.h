/**
 * @file    stm32f1xx.h
 * @brief   CMSIS device wrapper — maps HAL-style stm32f1xx.h to
 *          Keil.STM32F1xx_DFP pack's stm32f10x.h (XL-density = STM32F103ZET6)
 */
#ifndef __STM32F1XX_H
#define __STM32F1XX_H

#ifdef __cplusplus
extern "C" {
#endif

/* Select XL-density device variant before including pack header */
#define STM32F10X_XL

/* Keil pack provides stm32f10x.h — add its Device/Include path in project */
#include "stm32f10x.h"

#ifdef __cplusplus
}
#endif

#endif /* __STM32F1XX_H */
