/*
 * hx711.h
 *
 *  Created on: Feb 22, 2025
 *      Author: dav
 */

#ifndef __HX711_H__
#define __HX711_H__

#include <driver/gpio.h>
#include <stdbool.h>
#include <esp_err.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define CONFIG_EXAMPLE_PD_SCK_GPIO	5
#define CONFIG_EXAMPLE_DOUT_GPIO	15
#define CONFIG_EXAMPLE_AVG_TIMES	5

//#define OFFSET 0;
//#define SCALE  1;

/**
 * Gain/channel
 */
typedef enum {
    HX711_GAIN_A_128 = 0, //!< Channel A, gain factor 128
    HX711_GAIN_B_32,      //!< Channel B, gain factor 32
    HX711_GAIN_A_64       //!< Channel A, gain factor 64
} hx711_gain_t;

/**
 * Device descriptor
 */
typedef struct
{
    gpio_num_t dout;
    gpio_num_t pd_sck;
    hx711_gain_t gain;
    int32_t OFFSET;		// used for tare weight
	float SCALE;		// used to return weight in grams, kg, ounces, whatever
} hx711_t;

/**
 * @brief Initialize device
 *
 * Prepare GPIO pins, power up device and set gain
 *
 * @param dev Device descriptor
 * @return `ESP_OK` on success, `ESP_ERR_TIMEOUT` if device not found
 */
esp_err_t hx711_init(hx711_t *dev);

/**
 * @brief Set device power up/down
 *
 * @param dev Device descriptor
 * @param down Set device power down if true, power up otherwise
 * @return `ESP_OK` on success
 */
esp_err_t hx711_power_down(hx711_t *dev, bool down);

/**
 * @brief Set device gain and channel
 *
 * @param dev Device descriptor
 * @param gain Gain + channel value
 * @return `ESP_OK` on success, `ESP_ERR_TIMEOUT` if device not found
 */
esp_err_t hx711_set_gain(hx711_t *dev, hx711_gain_t gain);

/**
 * @brief Check if device ready to send data
 *
 * @param dev Device descriptor
 * @param[out] ready true if data ready
 * @return `ESP_OK` on success
 */
esp_err_t hx711_is_ready(hx711_t *dev, bool *ready);

/**
 * @brief Wait for device to become ready
 *
 * @param dev Device descriptor
 * @param timeout_ms Maximum time to wait, milliseconds
 * @return `ESP_OK` on success
 */
esp_err_t hx711_wait(hx711_t *dev, size_t timeout_ms);

/**
 * @brief Read raw data from device.
 *
 * Please call this function only when device is ready,
 * otherwise communication errors may occur
 *
 * @param dev Device descriptor
 * @param[out] data Raw ADC data
 * @return `ESP_OK` on success
 */
esp_err_t hx711_read_data(hx711_t *dev, int32_t *data);

/**
 * @brief Read average data
 *
 * @param dev Device descriptor
 * @param times Count of samples to read
 * @param[out] data Average ADC data
 * @return `ESP_OK` on success
 */
esp_err_t hx711_read_average(hx711_t *dev, size_t times, int32_t *data);


esp_err_t set_offset(hx711_t *dev, long offset);

esp_err_t tare(hx711_t *dev, size_t times, int32_t *data);

esp_err_t get_average_value_before_calibration(hx711_t *dev, int32_t times, int32_t *data);

esp_err_t get_average_value(hx711_t *dev, int32_t times, float *data);

esp_err_t get_value(hx711_t *dev, float *data);


#ifdef __cplusplus
}
#endif

/**@}*/

#endif /* __HX711_H__ */