#include "bus.h"
#include "board.h"
#include "esp_check.h"

i2c_master_bus_handle_t bus_init(void)
{
    i2c_master_bus_config_t b = {
        .i2c_port = I2C_NUM_0, .sda_io_num = PIN_SDA, .scl_io_num = PIN_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT, .glitch_ignore_cnt = 7,
    };
    i2c_master_bus_handle_t bus;
    ESP_ERROR_CHECK(i2c_new_master_bus(&b, &bus));
    return bus;
}
