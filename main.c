#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include "bsp/board.h"
#include "tusb.h"

// Konfiguracja I2C
#define I2C_PORT i2c0
#define MPU6050_ADDR 0x68

// Konfiguracja Przycisków (Nasze nowe piny!)
#define BUTTON_LEFT_PIN 14
#define BUTTON_RIGHT_PIN 15

// Zmienne globalne do czujnika
int32_t offset_x = 0;
int32_t offset_y = 0;
float filtered_x = 0.0f;
float filtered_y = 0.0f;

// Wymagane funkcje biblioteki TinyUSB
uint16_t tud_hid_get_report_cb(uint8_t instance, uint8_t report_id, hid_report_type_t report_type, uint8_t* buffer, uint16_t reqlen) { return 0; }
void tud_hid_set_report_cb(uint8_t instance, uint8_t report_id, hid_report_type_t report_type, uint8_t const* buffer, uint16_t bufsize) {}

int main() {
    board_init();
    tusb_init();

    // 1. Inicjalizacja magistrali I2C
    i2c_init(I2C_PORT, 400 * 1000);
    gpio_set_function(4, GPIO_FUNC_I2C);
    gpio_set_function(5, GPIO_FUNC_I2C);
    gpio_pull_up(4);
    gpio_pull_up(5);

    // ==========================================
    // 2. INICJALIZACJA PRZYCISKÓW
    // ==========================================
    gpio_init(BUTTON_LEFT_PIN);
    gpio_set_dir(BUTTON_LEFT_PIN, GPIO_IN);
    gpio_pull_up(BUTTON_LEFT_PIN); // Włączamy podciąganie do 3.3V

    gpio_init(BUTTON_RIGHT_PIN);
    gpio_set_dir(BUTTON_RIGHT_PIN, GPIO_IN);
    gpio_pull_up(BUTTON_RIGHT_PIN);

    // Wybudzenie MPU6050
    uint8_t buf[2] = {0x6B, 0x00};
    i2c_write_blocking(I2C_PORT, MPU6050_ADDR, buf, 2, false);

    // Kalibracja
    sleep_ms(500); 
    const int calibration_samples = 500;
    for (int i = 0; i < calibration_samples; i++) {
        uint8_t reg = 0x3B;
        i2c_write_blocking(I2C_PORT, MPU6050_ADDR, &reg, 1, true);
        uint8_t data[6];
        i2c_read_blocking(I2C_PORT, MPU6050_ADDR, data, 6, false);

        int16_t accel_x = (data[0] << 8) | data[1];
        int16_t accel_y = (data[2] << 8) | data[3];

        offset_x += accel_x;
        offset_y += accel_y;
        sleep_ms(2);
    }
    offset_x /= calibration_samples;
    offset_y /= calibration_samples;

    uint32_t last_time = board_millis();
    uint8_t last_buttons = 0; // Pamięć stanu przycisków z poprzedniego kroku

    // ==========================================
    // Pętla Główna Myszki
    // ==========================================
    while (1) {
        tud_task(); 

        if (tud_hid_ready() && (board_millis() - last_time > 1)) {
            
            // ODCZYT I CZYSZCZENIE I2C
            uint8_t reg = 0x3B;
            i2c_write_blocking(I2C_PORT, MPU6050_ADDR, &reg, 1, true);
            uint8_t data[6];
            i2c_read_blocking(I2C_PORT, MPU6050_ADDR, data, 6, false);

            int16_t clean_x = ((data[0] << 8) | data[1]) - offset_x;
            int16_t clean_y = ((data[2] << 8) | data[3]) - offset_y;

            filtered_x = (filtered_x * 0.8f) + (clean_x * 0.2f);
            filtered_y = (filtered_y * 0.8f) + (clean_y * 0.2f);

            // SKALOWANIE I STREFA MARTWA (z inwersją osi X)
            int8_t move_x = (int8_t)(-filtered_x / 400.0f); 
            int8_t move_y = (int8_t)(filtered_y / 400.0f);
            if (move_x >= -1 && move_x <= 1) move_x = 0;
            if (move_y >= -1 && move_y <= 1) move_y = 0;

            // ==========================================
            // ODCZYT PRZYCISKÓW
            // ==========================================
            uint8_t buttons = 0;
            
            // Zauważ '!': funkcja gpio_get zwraca 0 gdy wciśnięty, my chcemy wtedy przypisać flagę.
            if (!gpio_get(BUTTON_LEFT_PIN)) {
                buttons |= MOUSE_BUTTON_LEFT;  // Dodaj flagę lewego kliknięcia
            }
            if (!gpio_get(BUTTON_RIGHT_PIN)) {
                buttons |= MOUSE_BUTTON_RIGHT; // Dodaj flagę prawego kliknięcia
            }

            // ==========================================
            // WYSYŁANIE RAPORTU DO USB
            // ==========================================
            // Ważne: musimy wysłać raport nie tylko gdy ruszamy myszką, ale też 
            // za każdym razem, gdy stan przycisków ulegnie zmianie (naciśnięcie LUB puszczenie!)
            if (move_x != 0 || move_y != 0 || buttons != last_buttons) {
                
                // Zauważ, że wstawiliśmy naszą nową zmienną 'buttons' na drugie miejsce!
                tud_hid_mouse_report(0, buttons, move_x, move_y, 0, 0); 
            }
            
            last_buttons = buttons; // Zapamiętujemy stan na następny cykl
            last_time = board_millis();
        }
    }
    return 0;
}