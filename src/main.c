/*
Motor SG90 com FreeRTOS no Raspberry Pi Pico - BitDogLabv7
******************************************************************************
@file           : main.c
@author         : Chao Ho Chih
@date           : 14/11/2025 - Versão 1
@brief          : Desafio RTOS com semáforo, event group e queue
******************************************************************************
*/

#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include "hardware/pwm.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "event_groups.h"
#include "queue.h"
#include "ssd1306.h"

// ==== Definições de pinos (BitDogLab V7 presumidos) ====
#define BTN_A 5
#define BTN_B 6

#define SDA_PIN 2
#define SCL_PIN 3
#define OLED_ADDR 0x3C
#define I2C_PORT i2c1

#define SERVO_PIN 8 // GP14 para SG90 (PWM)

// ==== Event Group bits ====
#define BUTTON_A_PRESSED_BIT    (1 << 0)
#define BUTTON_B_PRESSED_BIT    (1 << 1)
#define OLED_A_PRESSED_BIT      (1 << 2)
#define OLED_B_PRESSED_BIT      (1 << 3)

#define ANG_MIN    0
#define ANG_MAX    180

// ==== Handles globais ====
EventGroupHandle_t signalEventGroup;
SemaphoreHandle_t xOledMutex;
QueueHandle_t xQueue;
ssd1306_t disp;

// ==== Estado compartilhado ====
volatile bool buttonA_state = true; // true = solto (pull-up)
volatile bool buttonB_state = true; // true = solto

// ==== PWM (servo) parâmetros ====
const float PWM_CLKDIV = 125.0f;     // clock div para alcançar ~50 Hz
const uint32_t PWM_WRAP = 20000 - 1; // wrap = 19999
int angulo = 0;                      // ângulo atual do servo
// freq = 125MZ / ((20000) * 125) = 50 Hz

// -----------------------------------------------------------------------------
// Funções utilitárias PWM / Servo
// -----------------------------------------------------------------------------
void servo_pwm_init() {
    gpio_set_function(SERVO_PIN, GPIO_FUNC_PWM);
    uint slice = pwm_gpio_to_slice_num(SERVO_PIN);
    pwm_set_clkdiv(slice, PWM_CLKDIV);
    pwm_set_wrap(slice, PWM_WRAP);
    pwm_set_enabled(slice, true);
}

void servo_write(uint gpio_pin, float angulo) {
    if (angulo < ANG_MIN) angulo = ANG_MIN;
    if (angulo > ANG_MAX) angulo = ANG_MAX;

    // Conversão ângulo → pulso (0.5–2.5 ms)
    float min_pulse = 0.5f;  // ms
    float max_pulse = 2.5f;  // ms
    float period_ms = 20.0f; // ms
    float pulse = min_pulse + ((angulo - ANG_MIN) / (ANG_MAX - ANG_MIN)) * (max_pulse - min_pulse);

    // Converte tempo de pulso em nível PWM proporcional ao wrap
    uint16_t level = (uint16_t)((pulse / period_ms) * PWM_WRAP);
    pwm_set_gpio_level(gpio_pin, level);
}

// -----------------------------------------------------------------------------
// Inicializações básicas (OLED, botões, servo)
// -----------------------------------------------------------------------------
void setup_i2c_display(void) {
    i2c_init(I2C_PORT, 400000);
    gpio_set_function(SDA_PIN, GPIO_FUNC_I2C);
    gpio_set_function(SCL_PIN, GPIO_FUNC_I2C);
    gpio_pull_up(SDA_PIN);
    gpio_pull_up(SCL_PIN);

    disp.external_vcc = false;
    ssd1306_init(&disp, 128, 64, OLED_ADDR, I2C_PORT);
    ssd1306_clear(&disp);
    ssd1306_draw_string(&disp, 0, 0, 1, "BOTAO: nenhum");
    ssd1306_draw_string(&disp, 0, 16, 1, "ANGULO: 0");
    ssd1306_show(&disp);
}

void config_buttons(void) {
    gpio_init(BTN_A);
    gpio_set_dir(BTN_A, GPIO_IN);
    gpio_pull_up(BTN_A);

    gpio_init(BTN_B);
    gpio_set_dir(BTN_B, GPIO_IN);
    gpio_pull_up(BTN_B);
}

// -----------------------------------------------------------------------------
// Tarefa 1: Monitora botões A e B e sinaliza evento (borda de descida)
// -----------------------------------------------------------------------------
void button_task(void *pvParameters) {
    char c = (char)(uintptr_t) pvParameters;
    while (1) {
        if (c == 'A') {
            static bool last_state_A = 1;
            bool current_A = gpio_get(BTN_A);
            if (last_state_A == 1 && current_A == 0) {
                xEventGroupSetBits(signalEventGroup, BUTTON_A_PRESSED_BIT);
            }
            last_state_A = current_A;
        } 
        else if (c == 'B') {
            static bool last_state_B = 1;
            bool current_B = gpio_get(BTN_B);
            if (last_state_B == 1 && current_B == 0) {
                xEventGroupSetBits(signalEventGroup, BUTTON_B_PRESSED_BIT);
            }
            last_state_B = current_B;
        }
    }
}

// -----------------------------------------------------------------------------
// Tarefa 2: Motor task - executa movimento do servo baseado nos botões A/B
// -----------------------------------------------------------------------------
void motor_task(void *pvParameters) {
    EventBits_t bits;
    char msg[16];

    while (1) {
        bits = xEventGroupWaitBits(signalEventGroup,
                                   OLED_A_PRESSED_BIT | OLED_B_PRESSED_BIT,
                                   pdFALSE,
                                   pdFALSE,
                                   portMAX_DELAY);

        if (bits & (OLED_A_PRESSED_BIT | OLED_B_PRESSED_BIT)) {
            if (bits & OLED_A_PRESSED_BIT) {
                angulo = 0;
                servo_write(SERVO_PIN, angulo);
                printf("Angulo: %d\n", angulo);
            } 
            else if (bits & OLED_B_PRESSED_BIT) {
                angulo = 180;
                servo_write(SERVO_PIN, angulo);
                printf("Angulo: %d\n", angulo);
            }

            sprintf(msg, "%d", angulo);
            xQueueSend(xQueue, &msg, pdMS_TO_TICKS(100));

            xEventGroupClearBits(signalEventGroup,
                                 OLED_A_PRESSED_BIT |
                                 OLED_B_PRESSED_BIT);
        }
    }
}

// -----------------------------------------------------------------------------
// Tarefa 3: Exibe no OLED qual botão foi pressionado (linha 1)
// -----------------------------------------------------------------------------
void oled_button_task(void *pvParameters) {
    EventBits_t bits;
    while (1) {
        bits = xEventGroupWaitBits(signalEventGroup,        // Espera por evento de botão
                                   BUTTON_A_PRESSED_BIT |
                                   BUTTON_B_PRESSED_BIT,
                                   pdTRUE,
                                   pdFALSE,
                                   portMAX_DELAY);

        if (xSemaphoreTake(xOledMutex, portMAX_DELAY) == pdTRUE) {
            ssd1306_clear_square(&disp, 0, 0, disp.width, 8);
            if (bits & BUTTON_A_PRESSED_BIT) {
                ssd1306_draw_string(&disp, 0, 0, 1, "BOTAO: A");
                xEventGroupSetBits(signalEventGroup, OLED_A_PRESSED_BIT);
            } 
            else if (bits & BUTTON_B_PRESSED_BIT) {
                ssd1306_draw_string(&disp, 0, 0, 1, "BOTAO: B");
                xEventGroupSetBits(signalEventGroup, OLED_B_PRESSED_BIT);
            } 
            else {
                ssd1306_draw_string(&disp, 0, 0, 1, "BOTAO: -");
            }
            ssd1306_show(&disp);
            xSemaphoreGive(xOledMutex);
        }
    }
}

// -----------------------------------------------------------------------------
// Tarefa 4: Lê a queue (ângulo) e mostra no OLED (linha 2)
// -----------------------------------------------------------------------------
void oled_queue_task(void *pvParameters) {
    char receivedMessage[16];
    while (1) {
        if (xQueueReceive(xQueue, &receivedMessage, portMAX_DELAY) == pdTRUE) {     // Espera por mensagem
            if (xSemaphoreTake(xOledMutex, portMAX_DELAY) == pdTRUE) {
                ssd1306_clear_square(&disp, 0, 16, disp.width, 8);
                ssd1306_draw_string(&disp, 0, 16, 1, "Angulo: ");
                ssd1306_draw_string(&disp, 45, 16, 1, receivedMessage);
                ssd1306_show(&disp);
                xSemaphoreGive(xOledMutex);
            }
        }
    }
}

// ======= Programa principal =======
int main() {
    stdio_init_all();
    sleep_ms(1000);
    setup_i2c_display();
    config_buttons();
    servo_pwm_init();

    signalEventGroup = xEventGroupCreate();         // Cria event group
    xOledMutex = xSemaphoreCreateMutex();           // Cria mutex para OLED
    xQueue = xQueueCreate(5, sizeof(char[16]));     // Cria queue para mensagens de ângulo

    servo_write(SERVO_PIN, angulo); // posição inicial

    // Cria tarefas
    xTaskCreate(button_task, "ButtonTaskA", 256, (void *)'A', 1, NULL);
    xTaskCreate(button_task, "ButtonTaskB", 256, (void *)'B', 1, NULL);
    xTaskCreate(motor_task, "MotorTask", 2048, NULL, 2, NULL);
    xTaskCreate(oled_button_task, "OLEDTask1", 512, NULL, 2, NULL);
    xTaskCreate(oled_queue_task, "OLEDTask2", 512, NULL, 2, NULL);

    vTaskStartScheduler();

    while (1) {
        tight_loop_contents();
    }
    return 0;
}
