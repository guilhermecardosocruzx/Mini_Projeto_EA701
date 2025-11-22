#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include "hardware/pwm.h"

#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

// ====================================================================
// CONFIGURAÇÃO
// ====================================================================
#define I2C_PORT    i2c0
#define I2C_SDA     0
#define I2C_SCL     1
#define I2C_ADDR    0x38


// Pino do LED
#define LED_PIN     13


// ==== PWM (servo) parâmetros ====
const float PWM_CLKDIV = 125.0f;     // clock div para alcançar ~50 Hz
const uint32_t PWM_WRAP = 20000 - 1; // wrap = 19999
// freq = 125MZ / ((20000) * 125) = 50 Hz
#define ANG_MIN    0
#define ANG_MAX    180


// Variáveis globais protegidas por mutex
float temperature = 0;
float humidity = 0;
SemaphoreHandle_t temp_mutex;

// ====================================================================
// CONFIG I2C
// ====================================================================
void config_i2c(void)
{
    i2c_init(I2C_PORT, 400 * 1000);

    gpio_set_function(I2C_SDA, GPIO_FUNC_I2C);
    gpio_set_function(I2C_SCL, GPIO_FUNC_I2C);

    gpio_pull_up(I2C_SDA);
    gpio_pull_up(I2C_SCL);
}

// ====================================================================
// INIT SENSOR
// ====================================================================
void init_sensor(void)
{
    uint8_t init_cmd[3] = {0xE1, 0x08, 0x00};
    i2c_write_blocking(I2C_PORT, I2C_ADDR, init_cmd, 3, false);
    sleep_ms(20);
}

// ====================================================================
// READ MEASUREMENT
// ====================================================================
void read_measurement(uint8_t *data)
{
    uint8_t trigger_cmd[3] = {0xAC, 0x33, 0x00};
    i2c_write_blocking(I2C_PORT, I2C_ADDR, trigger_cmd, 3, false);

    sleep_ms(80); // tempo de conversão

    i2c_read_blocking(I2C_PORT, I2C_ADDR, data, 6, false);
}

// ====================================================================
// LED CONTROLE
// ====================================================================
void led_control(float temp)
{
    if (temp > 29.0f) {
        gpio_put(LED_PIN, 1);  // Liga o LED se a temperatura for maior que 28°C
    } else {
        gpio_put(LED_PIN, 0);  // Desliga o LED caso contrário
    }
}



// ====================================================================
// SERVO – 50 Hz PWM
// ====================================================================
#define SERVO_PIN  14

void servo_init()
{
    gpio_set_function(SERVO_PIN, GPIO_FUNC_PWM);
    uint slice = pwm_gpio_to_slice_num(SERVO_PIN);
    pwm_set_clkdiv(slice, PWM_CLKDIV);
    pwm_set_wrap(slice, PWM_WRAP);
    pwm_set_enabled(slice, true);
    

}

void servo_set_angle(float angle)
{
    //uint slice = pwm_gpio_to_slice_num(SERVO_PIN);

 // Conversão ângulo → pulso (0.5–2.5 ms)
    float min_pulse = 0.5f;  // ms
    float max_pulse = 2.5f;  // ms
    float period_ms = 20.0f; // ms
    float pulse = min_pulse + ((angle - ANG_MIN) / (ANG_MAX - ANG_MIN)) * (max_pulse - min_pulse);
    uint16_t level = (uint16_t)((pulse / period_ms) * PWM_WRAP);
    pwm_set_gpio_level(SERVO_PIN, level);
}

// ====================================================================
// TASK: SENSOR
// ====================================================================
void sensor_task(void *pv)
{
    uint8_t data[6];

    while (1) {
        read_measurement(data);

        uint32_t raw_h = (data[1] << 12) | (data[2] << 4) | (data[3] >> 4);
        uint32_t raw_t = ((data[3] & 0x0F) << 16) | (data[4] << 8) | data[5];

        float hum = (raw_h * 100.0f) / 1048576.0f;
        float temp = (raw_t * 200.0f / 1048576.0f) - 50;

        //if (xSemaphoreTake(temp_mutex, portMAX_DELAY)) {
            humidity = hum;
            temperature = temp;
            //xSemaphoreGive(temp_mutex);
        //}
        led_control(temperature);
        //printf("Umi: %.2f %%  Temp: %.2f C\n", hum, temp);
        //vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

// ====================================================================
// TASK: SERVO
// ====================================================================
void servo_task(void *pv)
{

    while (1) {
        float t;

        //if (xSemaphoreTake(temp_mutex, portMAX_DELAY)) {
            t = temperature;
            //xSemaphoreGive(temp_mutex);
        //}
        

        float angle;

        if (t < 29.0f) angle = 0.f;
        else if (t >= 29.0f) angle = 180.f;
        servo_set_angle(angle);
        printf("temp: %.2f C, angle: %.2f\n", t, angle);
        vTaskDelay(pdMS_TO_TICKS(30));
    }
}

// ====================================================================
// MAIN
// ====================================================================
int main()
{
    stdio_init_all();
    config_i2c();
    init_sensor();
    servo_init();

    gpio_init(LED_PIN);
    gpio_set_dir(LED_PIN, GPIO_OUT);

    temp_mutex = xSemaphoreCreateMutex();

    xTaskCreate(sensor_task, "Sensor", 512, NULL, 2, NULL);
    xTaskCreate(servo_task,  "Servo",  512, NULL, 2, NULL);

    vTaskStartScheduler();

    while (1) { }
}
