#ifndef __DEBUG_H
#define __DEBUG_H

#include <stdint.h>

/**
 * @brief  Periodic debug output via UART
 */
void Debug_Init(void);

/**
 * @brief  Output a formatted telemetry line
 */
void Debug_PrintTelemetry(void);

#endif /* __DEBUG_H */
