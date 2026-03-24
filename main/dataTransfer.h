/*
 * dataTransfer.h
 *
 *  Created on: Mar 20, 2025
 *      Author: dav
 */




#ifndef MAIN_DATATRANSFER_H_
#define MAIN_DATATRANSFER_H_

#define GPIO_START_STOP_PIN 32   

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

extern QueueHandle_t queue;
extern bool gRecord;
extern bool gSD;

typedef struct Data
{
	int64_t time;
	int64_t force;	
}tmpData;

#endif /* MAIN_DATATRANSFER_H_ */
