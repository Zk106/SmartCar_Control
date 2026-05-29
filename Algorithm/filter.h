#ifndef __FILTER_H
#define __FILTER_H

#include <stdint.h>

/**
 * @brief  First-order low-pass filter
 *         y[n] = α * x[n] + (1-α) * y[n-1]
 */
typedef struct {
    float alpha;    /* Filter coefficient [0..1], lower = smoother */
    float last;     /* Previous output */
} LPFilter_Handle;

void LPFilter_Init(LPFilter_Handle *f, float alpha);
float LPFilter_Update(LPFilter_Handle *f, float input);
void LPFilter_Reset(LPFilter_Handle *f, float value);

/**
 * @brief  Limiting filter (rate limiter)
 */
typedef struct {
    float max_step; /* Max change per sample */
    float last;
} RateLimit_Handle;

void RateLimit_Init(RateLimit_Handle *r, float max_step, float init);
float RateLimit_Apply(RateLimit_Handle *r, float input);

#endif /* __FILTER_H */
