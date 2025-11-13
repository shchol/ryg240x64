/*
 * ryg24064.h
 *
 *  Created on: Oct 31, 2025
 *      Author: o.shcerbina
 */

#ifndef INC_RYG24064_H_
#define INC_RYG24064_H_

#include "u8g2.h"
//#include "FreeRTOS.h"

extern osThreadId ledDrawTaskHandle;

/* ryg240x64 */
void u8g2_Setup_st75256_ryg24064_f(u8g2_t *u8g2, const u8g2_cb_t *rotation, u8x8_msg_cb byte_cb, u8x8_msg_cb gpio_and_delay_cb);

/* Function implementing the led draw thread.*/
void StartledDrawTask(void const * argument);

#endif /* INC_RYG24064_H_ */
