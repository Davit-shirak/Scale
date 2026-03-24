/*
 * main.c
 *
 *  Created on: Feb 22, 2025
 *      Author: dav
 */
#include <driver/gpio.h>
#include <inttypes.h>
#include <esp_log.h>
#include <stdint.h>
#include <sys/types.h>
#include "esp_err.h"
#include "freertos/projdefs.h"
#include "esp_timer.h"
#include "hx711.h"
#include "dataTransfer.h"


#define TARE_BUTTON_PIN  33

#define CHAPUM_QANAK 1000		// Varkyanum 50Hz * 20 vrk mot 1000 
#define SHEGHUM 1				// Ksherqi tuylatreli sheghum@

QueueHandle_t queue;
TaskHandle_t screenTaskHandle;
QueueHandle_t switchInterruptQueue;

//void sd (void* pvParameters);
void toScreen(void *pvParameters);
bool gRecord = false;
bool gSD = false;

static char *TAG;


void calibrate(void *pvParameters)
{
	TAG = "calibrate";
	
	hx711_t dev = {
        .dout = CONFIG_EXAMPLE_DOUT_GPIO,
        .pd_sck = CONFIG_EXAMPLE_PD_SCK_GPIO,
        .gain = HX711_GAIN_A_64
    };

    // initialize device
    ESP_ERROR_CHECK(hx711_init(&dev));
   
    int32_t data;
    esp_err_t res = ESP_ERR_INVALID_STATE;
    
   
	char str[40];
	while (res)
    { 
        
        res = hx711_wait(&dev, 100);
        if (res == ESP_OK)
        {
			ESP_LOGI("Calibrate ", "Remove any weights from the scale.");
			vTaskDelay(pdMS_TO_TICKS(5000));
			
			tare(&dev, 200, &data);
			
        	ESP_LOGI("Calibrate ", "Place a known weight on the scale");
			vTaskDelay(pdMS_TO_TICKS(10000));
			
			get_average_value_before_calibration(&dev, 200, &data);
			ESP_LOGI("Calibrate ", "calibration factor will be the (reading)/(known weight) ");
			
			
    		ESP_LOGI("Calibrate ", "reading: %" PRIi32, data);
			sprintf(str, "%d", (int)data);
			
			
			vTaskDelay(pdMS_TO_TICKS(1000));
    	}else 
    	{
  		   	ESP_LOGI("Calibrate ", " HX711 not found.");
	    	vTaskDelay(pdMS_TO_TICKS(1000));
	  	}
	} 
	
	// Delete the current task
  	ESP_LOGI("Calibrate ", "Task finished, deleting itself...\n");
	vTaskDelete(NULL);  
}


void force_read(void *pvParameters)
{
	TAG = "force";
	gpio_set_direction(TARE_BUTTON_PIN, GPIO_MODE_INPUT);
	
	
    hx711_t dev = {
        .dout = CONFIG_EXAMPLE_DOUT_GPIO,
        .pd_sck = CONFIG_EXAMPLE_PD_SCK_GPIO,
        .gain = HX711_GAIN_A_64
    };

   
    ESP_ERROR_CHECK(hx711_init(&dev));
    float current_data = 0;
    //int miss_count = 0; 
    
	
    // read from device
    while(1)
    {
		tmpData dat;
		dat.force = 0;
		current_data = 0;
				
		esp_err_t res = hx711_wait(&dev, 20);
		
        if (res != ESP_OK) { 
			ESP_LOGE(TAG, "Device not found: %d (%s)\n", res, esp_err_to_name(res));
		}	
        else 
        {
			//res = get_value(&dev, &current_data); 
	        res = get_average_value(&dev, 10, &current_data);  	
	        if (res == ESP_OK) {
	            dat.force = current_data;
	            ESP_LOGI(TAG, " %.2f ",  current_data);
	        } 
	        else ESP_LOGE(TAG, "Could not read data: %d (%s)\n", res, esp_err_to_name(res));
	    }
	  	
	  	xTaskNotify(screenTaskHandle, (uint32_t)current_data, eSetValueWithOverwrite); // Send to oled screen task
		 
		
		if(gpio_get_level(TARE_BUTTON_PIN) == 1) 
        {
			int32_t data = 0;
			tare(&dev, 100, &data);
		}
				      
 		vTaskDelay(pdMS_TO_TICKS(50));
    }
    
    // Delete the current task
  	ESP_LOGI(TAG, "Task finished, deleting itself...\n");
	vTaskDelete(NULL); 
}


void IRAM_ATTR gpio_isr_handler(void* arg) {
	uint32_t gpio_num = (uint32_t)GPIO_START_STOP_PIN;
	xQueueSendFromISR(switchInterruptQueue, &gpio_num, NULL);
}


void startStopSwitchTask(void *params)
{
    int pinNumber, count = 0;
    while (true)
    {
        if (xQueueReceive(switchInterruptQueue, &pinNumber, portMAX_DELAY))
        {
            gpio_isr_handler_remove(pinNumber);

            // wait some time while we check 
            do
            {
				vTaskDelay(pdMS_TO_TICKS(50));
            } while (gpio_get_level(pinNumber) == gRecord);

            gRecord = !gRecord;
            printf("GPIO %d was pressed %d times. The state is %d\n", pinNumber, count++, gpio_get_level(GPIO_START_STOP_PIN));

            // re-enable the interrupt
            gpio_isr_handler_add(pinNumber, gpio_isr_handler, (void *)pinNumber);
        }
    }
}


void init_switch()
{
	// Configure GPIO_START_STOP PIN interrupt
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << GPIO_START_STOP_PIN),
        .mode = GPIO_MODE_INPUT,
        .intr_type = GPIO_INTR_NEGEDGE,  // Trigger on falling edge
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
    };
    gpio_config(&io_conf);
    
    switchInterruptQueue = xQueueCreate(10, sizeof(int));
    gpio_install_isr_service(ESP_INTR_FLAG_LEVEL1);  // Medium priority
    gpio_isr_handler_add(GPIO_START_STOP_PIN, gpio_isr_handler, NULL);
}


void app_main()
{	
	queue = xQueueCreate(CHAPUM_QANAK, sizeof(tmpData));
	vTaskDelay(pdMS_TO_TICKS(500));	
	
	//init_switch();
    
    //xTaskCreate(startStopSwitchTask, "Switch", 2048, NULL, 10, NULL);	
		
	xTaskCreate(toScreen, "toScreen", configMINIMAL_STACK_SIZE * 5, NULL, 1, &screenTaskHandle);
	vTaskDelay(pdMS_TO_TICKS(5000));
	
	//xTaskCreate(sd, "writeSD", configMINIMAL_STACK_SIZE * 10, NULL, 4, NULL);
	vTaskDelay(pdMS_TO_TICKS(1000));
	
	xTaskCreate(force_read, "force_read", configMINIMAL_STACK_SIZE * 10, NULL, 5, NULL);
	
	//xTaskCreate(calibrate, "calibrate", configMINIMAL_STACK_SIZE * 2, (void*) disp,  5, NULL);	
	
}

