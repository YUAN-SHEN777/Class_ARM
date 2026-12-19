#ifndef __CONTROL_H
#define __CONTROL_H

#ifdef __cplusplus
extern "C" {
#endif

#include <cmsis_os2.h>
#include <stdio.h>
#include <stdint.h>

#define PI 3.141592653589793f

/* Servo control task (created from MX_FREERTOS_Init as ARMTask). */
void ARMTask(void *argument);

/* Q15 smoothing filter working on angles expressed in 0.01 degree. */
int32_t angle_fliter(int32_t angle_q, int32_t lastangle_q, int32_t alpha_q);

#ifdef __cplusplus
}
#endif

#endif /* __CONTROL_H */
