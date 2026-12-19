#ifndef __MESSAGE_H
#define __MESSAGE_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/*
 * USART3 wire format (16 bytes, little endian), extended with a 4th servo
 * for the 5-axis arm (base yaw is controlled by the RC link instead):
 *
 *   [0]      '#'   start
 *   [1..2]   servo0      uint16
 *   [3..4]   servo1      uint16
 *   [5..6]   servo2      uint16
 *   [7..8]   servo3      uint16
 *   [9..12]  mastertime  uint32
 *   [13]     cmd         uint8   (1 = gripper toggle request)
 *   [14]     checksum    uint8   (sum of bytes 0..13, truncated to 8 bit)
 *   [15]     '!'   end
 */

/* Payload carried by the USART3 (BlueTask) link and pushed into BlueQueue. */
typedef struct {
    uint8_t  cmd;
    uint16_t servo0;
    uint16_t servo1;
    uint16_t servo2;
    uint16_t servo3;
    uint32_t mastertime;
} SERVOBlue;

#ifdef __cplusplus
}
#endif

#endif
