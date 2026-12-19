#ifndef __CONTROL_H__
#define __CONTROL_H__

#include <cmsis_os2.h>
#include <stdio.h>
#include <stdint.h>

#define MIN_PACKET_LEN 9
#define  MAX_PACKET_LEN 20
void StartRecTask02(void *argument);
uint8_t is_valid_packet(uint8_t* packet, uint32_t length);
void parse_packet(uint8_t* packet, uint32_t length);
#endif

