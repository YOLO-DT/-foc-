#include "foc_mit_math.h"
#include <math.h>

#define FOC_MIT_IQ_LIMIT_A 1.0f

int foc_mit_request_valid(const foc_mit_request_t *request)
{
    return isfinite(request->q_ref) && isfinite(request->dq_ref) &&
           isfinite(request->kp) && isfinite(request->kd) &&
           isfinite(request->iq_ff) &&
           request->kp >= 0.0f && request->kp <= 10.0f &&
           request->kd >= 0.0f && request->kd <= 1.0f &&
           fabsf(request->dq_ref) <= 5.0f &&
           fabsf(request->iq_ff) <= FOC_MIT_IQ_LIMIT_A;
}

float foc_mit_iq_command(const foc_mit_request_t *request, float q, float dq)
{
    float iq = request->kp * (request->q_ref - q) +
               request->kd * (request->dq_ref - dq) + request->iq_ff;
    if (!isfinite(iq)) return 0.0f;
    if (iq > FOC_MIT_IQ_LIMIT_A) return FOC_MIT_IQ_LIMIT_A;
    if (iq < -FOC_MIT_IQ_LIMIT_A) return -FOC_MIT_IQ_LIMIT_A;
    return iq;
}
