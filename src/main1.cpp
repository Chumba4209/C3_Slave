#include <Arduino.h>
#include "driver/i2c.h"

// Pi-facing I²C (slave)
#define SLAVE_ADDR      0x10
#define SDA_SLAVE       6
#define SCL_SLAVE       7
#define I2C_SLAVE_PORT  I2C_NUM_0
#define BUF_SIZE        128

// SGP30-facing I²C (master)
#define SDA_MASTER      8
#define SCL_MASTER      10
#define I2C_MASTER_PORT I2C_NUM_1
#define SGP30_ADDR      0x58

uint16_t eco2 = 400;  // cache — updated every second

// SGP30 helpers
void sgp30_write(uint16_t cmd) {
  uint8_t buf[2] = { (uint8_t)(cmd >> 8), (uint8_t)(cmd & 0xFF) };
  i2c_master_write_to_device(I2C_MASTER_PORT, SGP30_ADDR, buf, 2, pdMS_TO_TICKS(100));
}

void sgp30_read(uint8_t *out, size_t len) {
  i2c_master_read_from_device(I2C_MASTER_PORT, SGP30_ADDR, out, len, pdMS_TO_TICKS(100));
}

void setup() {
  Serial.begin(115200);
  delay(3000);
  Serial.println("[SLAVE] Booting...");

  // Init slave I²C (Pi-facing)
  i2c_config_t slave_conf = {};
  slave_conf.mode                = I2C_MODE_SLAVE;
  slave_conf.sda_io_num          = (gpio_num_t)SDA_SLAVE;
  slave_conf.scl_io_num          = (gpio_num_t)SCL_SLAVE;
  slave_conf.sda_pullup_en       = GPIO_PULLUP_ENABLE;
  slave_conf.scl_pullup_en       = GPIO_PULLUP_ENABLE;
  slave_conf.slave.addr_10bit_en = 0;
  slave_conf.slave.slave_addr    = SLAVE_ADDR;
  i2c_param_config(I2C_SLAVE_PORT, &slave_conf);
  i2c_driver_install(I2C_SLAVE_PORT, I2C_MODE_SLAVE, BUF_SIZE, BUF_SIZE, 0);
  Serial.println("[SLAVE] I²C slave ready on GPIO6/7");

  // Init master I²C (SGP30-facing)
  i2c_config_t master_conf = {};
  master_conf.mode             = I2C_MODE_MASTER;
  master_conf.sda_io_num       = (gpio_num_t)SDA_MASTER;
  master_conf.scl_io_num       = (gpio_num_t)SCL_MASTER;
  master_conf.sda_pullup_en    = GPIO_PULLUP_ENABLE;
  master_conf.scl_pullup_en    = GPIO_PULLUP_ENABLE;
  master_conf.master.clk_speed = 100000;
  i2c_param_config(I2C_MASTER_PORT, &master_conf);
  i2c_driver_install(I2C_MASTER_PORT, I2C_MODE_MASTER, 0, 0, 0);
  Serial.println("[MASTER] I²C master ready on GPIO8/10");

  // Init SGP30
  sgp30_write(0x2003);  // Init Air Quality command
  Serial.println("[SGP30] Init sent — warming up (15s)...");
  delay(15000);
  Serial.println("[SGP30] Ready");
}

void loop() {
  // Poll SGP30 every 1 second
  sgp30_write(0x2008);  // Measure Air Quality command
  delay(12);            // SGP30 needs 12ms to respond
  uint8_t buf[6];
  sgp30_read(buf, 6);
  eco2 = (buf[0] << 8) | buf[1];  // bytes 0-1 = eCO₂
  Serial.printf("[SGP30] eCO2: %d ppm\n", eco2);

  // Serve Pi requests
  uint8_t cmd;
  int len = i2c_slave_read_buffer(I2C_SLAVE_PORT, &cmd, 1, pdMS_TO_TICKS(10));
  if (len > 0 && cmd == 0x01) {
    uint8_t response[2] = { (uint8_t)(eco2 >> 8), (uint8_t)(eco2 & 0xFF) };
    i2c_slave_write_buffer(I2C_SLAVE_PORT, response, 2, pdMS_TO_TICKS(100));
    Serial.printf("[SLAVE] Sent eCO2=%d to Pi\n", eco2);
  }

  delay(988);  // remainder of 1 second loop
}