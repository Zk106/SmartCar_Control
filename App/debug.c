#include "debug.h"
#include "Driver/uart.h"

void Debug_Init(void)
{
    UART_Printf("--- SmartCar Debug ---\n");
}

void Debug_PrintTelemetry(void)
{
    /* Print real-time data */
    /* UART_Printf("L:%d R:%d\n", enc_left, enc_right); */
}
