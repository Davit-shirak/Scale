#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <esp_timer.h>
#include <rom/ets_sys.h>
#include <stdint.h>
//#include <esp_idf_lib_helpers.h>
#include "hx711.h"
#include "esp_err.h"
#include "esp_log.h"


#define CHECK(x) do { esp_err_t __; if ((__ = x) != ESP_OK) return __; } while (0)
#define CHECK_ARG(VAL) do { if (!(VAL)) return ESP_ERR_INVALID_ARG; } while (0)

static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;

#ifndef BIT64
#define BIT64 BIT
#endif

static uint32_t read_raw(gpio_num_t dout, gpio_num_t pd_sck, hx711_gain_t gain)
{
	// Disables interrupts (Enter critical section)
	portENTER_CRITICAL(&mux);
	
    // read data
    uint32_t data = 0;
    for (size_t i = 0; i < 24; i++)
    {
        gpio_set_level(pd_sck, 1);
        ets_delay_us(1);
        data |= gpio_get_level(dout) << (23 - i);
        gpio_set_level(pd_sck, 0);
        ets_delay_us(1);
    }

    // config gain + channel for next read
    for (size_t i = 0; i <= gain; i++)
    {
        gpio_set_level(pd_sck, 1);
        ets_delay_us(1);
        gpio_set_level(pd_sck, 0);
        ets_delay_us(1);
    }

	// Re-enables interrupts (Exit critical section)
    portEXIT_CRITICAL(&mux);

    return data;
}

///////////////////////////////////////////////////////////////////////////////

esp_err_t hx711_init(hx711_t *dev)
{
    CHECK_ARG(dev);

    gpio_config_t conf = {
        .pin_bit_mask = BIT64(dev->dout),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = 0,
        .pull_down_en = 0,
        .intr_type = GPIO_INTR_DISABLE,
    };
    CHECK(gpio_config(&conf));

    conf.pin_bit_mask = BIT64(dev->pd_sck);
    conf.mode = GPIO_MODE_OUTPUT;
    CHECK(gpio_config(&conf));

    CHECK(hx711_power_down(dev, false));
    dev->OFFSET = 0;	// used for tare weight
	dev->SCALE = 1115;	// used for calibrate
    

    return hx711_set_gain(dev, dev->gain);
}

esp_err_t hx711_power_down(hx711_t *dev, bool down)
{
    CHECK_ARG(dev);

    CHECK(gpio_set_level(dev->pd_sck, down));
    vTaskDelay(1);

    return ESP_OK;
}

esp_err_t hx711_set_gain(hx711_t *dev, hx711_gain_t gain)
{
    CHECK_ARG(dev && gain <= HX711_GAIN_A_64);

    CHECK(hx711_wait(dev, 200)); // 200 ms timeout

    read_raw(dev->dout, dev->pd_sck, gain);
    dev->gain = gain;

    return ESP_OK;
}

esp_err_t hx711_is_ready(hx711_t *dev, bool *ready)
{
	CHECK_ARG(dev && ready);
		
    *ready = !gpio_get_level(dev->dout);
	
	int res;
	if(ready) { res = ESP_OK; }
	else {res = ESP_ERR_NOT_SUPPORTED;}
	
	return res;
}

esp_err_t hx711_wait(hx711_t *dev, size_t timeout_ms)
{
    uint64_t started = esp_timer_get_time() / 1000;
    while (esp_timer_get_time() / 1000 - started < timeout_ms)
    {
        if (!gpio_get_level(dev->dout))
            return ESP_OK;
        vTaskDelay(1);
    }

    return ESP_ERR_TIMEOUT;
}

esp_err_t hx711_read_data(hx711_t *dev, int32_t *data)
{
    CHECK_ARG(dev && data);

    uint32_t raw = read_raw(dev->dout, dev->pd_sck, dev->gain);
    if (raw & 0x800000)
        raw |= 0xff000000;
    *data = *((int32_t *)&raw);
    
    return ESP_OK;
}

// using for tare
esp_err_t hx711_read_average(hx711_t *dev, size_t times, int32_t *data)
{
    CHECK_ARG(dev && times && data);

    int32_t v=0;
    *data = 0;
    for (size_t i = 0; i < times; i++)
    {
        CHECK(hx711_wait(dev, 200));
        CHECK(hx711_read_data(dev, &v));
        *data += v;
    }
    *data /= (int32_t) times;

    return ESP_OK;
}

esp_err_t tare(hx711_t *dev, size_t times, int32_t *data) {
	hx711_read_average(dev, times, data);
	dev->OFFSET = *data;
	ESP_LOGI("tari mijic", "offset %" PRIi32, dev->OFFSET);
	
	return ESP_OK;
}

esp_err_t get_average_value_before_calibration(hx711_t *dev, int32_t times, int32_t *data) {
	int32_t tmpData = 0;
	hx711_read_average(dev, times, &tmpData);
	*data = tmpData - dev->OFFSET;

	return ESP_OK;
}

esp_err_t get_average_value(hx711_t *dev, int32_t times, float *data) {
	float tmpData = 0;
	
	for (size_t i = 0; i < times; i++)
    {
		CHECK(hx711_wait(dev, 30));
		get_value(dev, &tmpData);
		*data += tmpData;
    }
    *data /= times;

	return ESP_OK;
}

esp_err_t get_value(hx711_t *dev, float *data) {
	int32_t tmpData = 0;
	hx711_read_data(dev, &tmpData);
	*data = (tmpData - dev->OFFSET) / dev->SCALE;

	return ESP_OK;
}



