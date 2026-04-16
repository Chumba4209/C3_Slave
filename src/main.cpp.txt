#include <Arduino.h>
#include "driver/i2c.h"

#define SLAVE_ADDR   0x10
#define SDA_PIN      6
#define SCL_PIN      7
#define I2C_PORT     I2C_NUM_0
#define BUF_SIZE     128

uint8_t payload[4] = { 0x03, 0xE8, 0x00, 0x32 };

void setup() {
  Serial.begin(115200);
  delay(3000);
  Serial.println("[SLAVE] Booting...");

  i2c_config_t conf = {};
  conf.mode                = I2C_MODE_SLAVE;
  conf.sda_io_num          = (gpio_num_t)SDA_PIN;
  conf.scl_io_num          = (gpio_num_t)SCL_PIN;
  conf.sda_pullup_en       = GPIO_PULLUP_ENABLE;
  conf.scl_pullup_en       = GPIO_PULLUP_ENABLE;
  conf.slave.addr_10bit_en = 0;
  conf.slave.slave_addr    = SLAVE_ADDR;

  esp_err_t err;

  err = i2c_param_config(I2C_PORT, &conf);
  Serial.printf("[SLAVE] i2c_param_config: %s\n", esp_err_to_name(err));

  err = i2c_driver_install(I2C_PORT, I2C_MODE_SLAVE, BUF_SIZE, BUF_SIZE, 0);
  Serial.printf("[SLAVE] i2c_driver_install: %s\n", esp_err_to_name(err));

  Serial.printf("[SLAVE] Listening at 0x%02X | SDA=GPIO%d SCL=GPIO%d\n",
                SLAVE_ADDR, SDA_PIN, SCL_PIN);
}

void loop() {
  uint8_t cmd;
  int len = i2c_slave_read_buffer(I2C_PORT, &cmd, 1, pdMS_TO_TICKS(100));

  if (len > 0) {
    Serial.printf("[SLAVE] Received command: 0x%02X\n", cmd);
    i2c_slave_write_buffer(I2C_PORT, payload, 4, pdMS_TO_TICKS(100));
    Serial.println("[SLAVE] Sent 4 bytes");
  }
}