#ifndef FOC_MIT_MATH_H
#define FOC_MIT_MATH_H

typedef struct {
    float q_ref;
    float dq_ref;
    float kp;       /* A/rad */
    float kd;       /* A*s/rad */
    float iq_ff;    /* A */
} foc_mit_request_t;

int foc_mit_request_valid(const foc_mit_request_t *request);
float foc_mit_iq_command(const foc_mit_request_t *request, float q, float dq);

#endif
