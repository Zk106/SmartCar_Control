#include "filter.h"

void LPFilter_Init(LPFilter_Handle *f, float alpha)
{
    f->alpha = alpha;
    f->last  = 0.0f;
}

float LPFilter_Update(LPFilter_Handle *f, float input)
{
    f->last = f->alpha * input + (1.0f - f->alpha) * f->last;
    return f->last;
}

void LPFilter_Reset(LPFilter_Handle *f, float value)
{
    f->last = value;
}

void RateLimit_Init(RateLimit_Handle *r, float max_step, float init)
{
    r->max_step = max_step;
    r->last     = init;
}

float RateLimit_Apply(RateLimit_Handle *r, float input)
{
    float delta = input - r->last;
    if (delta >  r->max_step) delta =  r->max_step;
    if (delta < -r->max_step) delta = -r->max_step;
    r->last += delta;
    return r->last;
}
