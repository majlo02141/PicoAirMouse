#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include "bsp/board.h"
#include "tusb.h"

// --- HARDWARE CONFIGURATION ---
#define I2C_PORT            i2c0
#define I2C_SDA_PIN         4
#define I2C_SCL_PIN         5
#define MPU6050_ADDR        0x68
#define BUTTON_LEFT_PIN     14
#define BUTTON_RIGHT_PIN    15

// --- SENSOR TUNING PARAMETERS ---
#define SENSOR_SCALE        400.0f  // Higher value = lower mouse sensitivity
#define DEADZONE_THRESHOLD  1       // Ignore movements smaller than this (pixels)
#define EMA_ALPHA           0.2f    // Exponential Moving Average weight (0.0 to 1.0)
#define CALIBRATION_SAMPLES 500     // Number of readings for initial offset calculation
#define POLLING_RATE_MS     1       // 1ms = 1000Hz USB reporting rate

// Global state variables
int32_t offset_x = 0;
int32_t offset_y = 0;
float filtered_x = 0.0f;
float filtered_y = 0.0f;

// --- TINYUSB HID CALLBACKS ---
// Required by TinyUSB, but unused for a pure mouse implementation
uint16_t tud_hid_get_report_cb(uint8_t instance, uint8_t report_id, hid_report_type_t report_type, uint8_t* buffer, uint16_t reqlen) { return 0; }
void tud_hid_set_report_cb(uint8_t instance, uint8_t report_id, hid_report_type_t report_type, uint8_t const* buffer, uint16_t bufsize) {}

int main() {
    board_init();
    tusb_init();

    // 1. Initialize I2C interface (400 kHz)
    i2c_init(I2C_PORT, 400 * 1000);
    gpio_set_function(I2C_SDA_PIN, GPIO_FUNC_I2C);
    gpio_set_function(I2C_SCL_PIN, GPIO_FUNC_I2C);
    gpio_pull_up(I2C_SDA_PIN);
    gpio_pull_up(I2C_SCL_PIN);

    // 2. Initialize GPIO for hardware buttons (Internal Pull-Up)
    gpio_init(BUTTON_LEFT_PIN);
    gpio_set_dir(BUTTON_LEFT_PIN, GPIO_IN);
    gpio_pull_up(BUTTON_LEFT_PIN); 

    gpio_init(BUTTON_RIGHT_PIN);
    gpio_set_dir(BUTTON_RIGHT_PIN, GPIO_IN);
    gpio_pull_up(BUTTON_RIGHT_PIN);

    // 3. Wake up MPU6050 (Write 0 to Power Management Register)
    uint8_t buf[2] = {0x6B, 0x00};
    i2c_write_blocking(I2C_PORT, MPU6050_ADDR, buf, 2, false);

    // 4. Silent Calibration Phase
    // The device must remain stationary during this phase to calculate the gravity offset.
    sleep_ms(500); 
    for (int i = 0; i < CALIBRATION_SAMPLES; i++) {
        uint8_t reg = 0x3B; // Start of accelerometer data registers
        i2c_write_blocking(I2C_PORT, MPU6050_ADDR, &reg, 1, true);
        
        uint8_t data[6];
        i2c_read_blocking(I2C_PORT, MPU6050_ADDR, data, 6, false);

        int16_t accel_x = (data[0] << 8) | data[1];
        int16_t accel_y = (data[2] << 8) | data[3];

        offset_x += accel_x;
        offset_y += accel_y;
        sleep_ms(2);
    }
    offset_x /= CALIBRATION_SAMPLES;
    offset_y /= CALIBRATION_SAMPLES;

    uint32_t last_time = board_millis();
    uint8_t last_buttons = 0;

    // --- MAIN DEVICE LOOP ---
    while (1) {
        tud_task(); // Maintain USB connection

        // Check if Windows is ready and polling interval has passed
        if (tud_hid_ready() && (board_millis() - last_time >= POLLING_RATE_MS)) {
            
            // 1. Read raw sensor data
            uint8_t reg = 0x3B;
            i2c_write_blocking(I2C_PORT, MPU6050_ADDR, &reg, 1, true);
            uint8_t data[6];
            i2c_read_blocking(I2C_PORT, MPU6050_ADDR, data, 6, false);

            // 2. Remove calibration offset
            int16_t clean_x = ((data[0] << 8) | data[1]) - offset_x;
            int16_t clean_y = ((data[2] << 8) | data[3]) - offset_y;

            // 3. Apply Exponential Moving Average (EMA) filter for jitter reduction
            filtered_x = (filtered_x * (1.0f - EMA_ALPHA)) + (clean_x * EMA_ALPHA);
            filtered_y = (filtered_y * (1.0f - EMA_ALPHA)) + (clean_y * EMA_ALPHA);

            // 4. Scale to pixel movement (Invert X-axis for natural handling)
            int8_t move_x = (int8_t)(-filtered_x / SENSOR_SCALE); 
            int8_t move_y = (int8_t)(filtered_y / SENSOR_SCALE);

            // 5. Apply Deadzone
            if (move_x >= -DEADZONE_THRESHOLD && move_x <= DEADZONE_THRESHOLD) move_x = 0;
            if (move_y >= -DEADZONE_THRESHOLD && move_y <= DEADZONE_THRESHOLD) move_y = 0;

            // 6. Read button states (Active LOW due to pull-ups)
            uint8_t buttons = 0;
            if (!gpio_get(BUTTON_LEFT_PIN))  buttons |= MOUSE_BUTTON_LEFT;
            if (!gpio_get(BUTTON_RIGHT_PIN)) buttons |= MOUSE_BUTTON_RIGHT;

            // 7. Send HID Report if movement occurred OR button state changed
            if (move_x != 0 || move_y != 0 || buttons != last_buttons) {
                tud_hid_mouse_report(0, buttons, move_x, move_y, 0, 0); 
            }
            
            // Update state trackers
            last_buttons = buttons; 
            last_time = board_millis();
        }
    }
    return 0;
}