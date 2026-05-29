#ifndef __ATTITUDE_H
#define __ATTITUDE_H

#include <stdint.h>

typedef struct {
    float roll;
    float pitch;
    float yaw;
    int   data_ready;
} Attitude_Data;

/**
 * @brief  Initialize attitude estimation (DMP)
 * @return 0 on success
 */
int Attitude_Init(void);

/**
 * @brief  Update attitude data from MPU6050
 * @param  out  Output attitude angles (degrees)
 * @return 0 on success, -1 if no new data
 */
int Attitude_Update(Attitude_Data *out);

#endif /* __ATTITUDE_H */
