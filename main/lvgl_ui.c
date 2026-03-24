/*
 * lvgl_ui.c
 *
 *  Created on: Mar 5, 2025
 *      Author: dav
 */

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include "core/lv_obj_pos.h"
#include "lvgl.h"
#include "widgets/lv_label.h"
#include <string.h>
#include <stdio.h>
#include "dataTransfer.h"

lv_disp_t * oled_init(void);

void toScreen(void *pvParameters)
{
	lv_disp_t * disp = oled_init();
	
	lv_obj_t *scr = lv_disp_get_scr_act(disp);
    lv_obj_t *label = lv_label_create(scr);
        
    //lv_label_set_long_mode(label, LV_LABEL_LONG_SCROLL_CIRCULAR); /* Circular scroll */
    lv_label_set_text(label, "DarbinX");  
    char st[10];
    char result_str[6];
    uint32_t receivedData;
    
  	while(1)
  	{
		xTaskNotifyWait(0, 0, &receivedData, portMAX_DELAY);
       
        int32_t signedData = (int32_t)receivedData;
        char* str = itoa(signedData, st, 10); // 10 - decimal;
        strcpy(result_str, str);
        
        // SD ready mark on screen
        if(gSD) strcat(result_str, "   SD");
        //vTaskDelay(pdMS_TO_TICKS(50));  
         		  
	    if( strcmp(str, "clean")) {
			
		    lv_label_set_text(label, result_str);
		   
		    /* Size of the screen (if you use rotation 90 or 270, please set disp->driver->ver_res) */
		    lv_obj_set_width(label, disp->driver->hor_res);
		    lv_obj_align(label, LV_ALIGN_TOP_MID, 0, 0);
	    }
	    else {
			label = lv_scr_act();  		// Get the active screen
	    	lv_obj_clean(label);    // Remove all children from the screen
		}
		vTaskDelay(pdMS_TO_TICKS(100));
	}
}


