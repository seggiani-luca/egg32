#include "include/display.h"
#include "esp_lcd_panel_dev.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_ssd1306.h"
#include "driver/i2c_master.h"
#include "esp_err.h"
#include "esp_log.h"
#include <string.h>

// framebuffer 
#define LCD_BUF_SIZE (LCD_H_RES * LCD_V_RES / 8)
static uint8_t fbuf[LCD_BUF_SIZE];

// I2C bus handles
static i2c_master_bus_handle_t i2c_bus = NULL;     // bus handle
static esp_lcd_panel_io_handle_t io_handle = NULL; // display handle
static esp_lcd_panel_handle_t panel_handle = NULL; // display panel handle

void display_init() {
	// initialize I2C bus
	ESP_LOGI("display", "initializing I2C bus");
	i2c_master_bus_config_t bus_config = {
		.clk_source = I2C_CLK_SRC_DEFAULT,
		.glitch_ignore_cnt = 7,
		.i2c_port = I2C_BUS_PORT,
		.sda_io_num = I2C_SDA_PIN,
		.scl_io_num = I2C_SCL_PIN,
		.flags.enable_internal_pullup = true,
	};
	ESP_ERROR_CHECK(
		i2c_new_master_bus(&bus_config, &i2c_bus)
	);

	// install panel IO
	ESP_LOGI("display", "installing panel IO");
	esp_lcd_panel_io_i2c_config_t io_config = {
		.dev_addr = I2C_HW_ADDR,
		.scl_speed_hz = LCD_PIXEL_CLOCK_HZ,
		.transaction_timeout_ms = I2C_TRANSACTION_TIMEOUT_MS,
		.control_phase_bytes = 1,
		.lcd_cmd_bits = LCD_CMD_BITS,
		.lcd_param_bits = LCD_PARAM_BITS,
		.dc_bit_offset = 6,
	};
	ESP_ERROR_CHECK(esp_lcd_new_panel_io_i2c(i2c_bus, &io_config, &io_handle));

	// install SSD1306 panel driver
	ESP_LOGI("display", "installing SSD1306 panel driver");
	esp_lcd_panel_dev_config_t panel_config = {
		.bits_per_pixel = 1,
		.reset_gpio_num = I2C_RST_PIN,
	};
	esp_lcd_panel_ssd1306_config_t ssd1306_config = {
		.height = LCD_V_RES,
	};
	panel_config.vendor_config = &ssd1306_config;
	ESP_ERROR_CHECK(esp_lcd_new_panel_ssd1306(
		io_handle,
		&panel_config,
		&panel_handle)
	);
	ESP_ERROR_CHECK(esp_lcd_panel_reset(panel_handle));
	ESP_ERROR_CHECK(esp_lcd_panel_init(panel_handle));
	ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel_handle, true));

	// set orientation
	esp_lcd_panel_io_tx_param(io_handle, 0xA1, NULL, 0);
	esp_lcd_panel_io_tx_param(io_handle, 0xC8, NULL, 0);
}

void display_off() {
	if(!i2c_bus) return;
	ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel_handle, false));
}

void display_clear(uint8_t byte) {
	memset(fbuf, byte, LCD_BUF_SIZE);
}

void display_flush() {
	ESP_ERROR_CHECK(esp_lcd_panel_draw_bitmap(
		panel_handle,
		0, 0,
		LCD_H_RES, LCD_V_RES,
		fbuf
	));
}

void display_cell(
	int x, int y,
	int u, int v, int w, int h
) {
	// check for cell alignment
	if((v | y | h) & (ATLAS_CELL_SIZE - 1))
        return;

	// copy bytes
    for(int j = 0; j < h / 8; j++) {
        for(int i = 0; i < w; i++) {
            int sx = u + i;
			int sy = v / 8 + j;
            int dx = x + i;
            int dy = y / 8 + j;

			// check bounds, allow partial writes
            if(sx < 0 || sx >= ATLAS_WIDTH
			|| sy < 0 || sy >= ATLAS_HEIGHT / 8
			|| dx < 0 || dx >= LCD_H_RES
			|| dy < 0 || dy >= LCD_V_RES / 8) {
                continue;
			}

            fbuf[dy * LCD_H_RES + dx] = atlas_data[sy * ATLAS_WIDTH + sx];
        }
    }
}

void display_text(
	int x, int y,
	const char* fmt,
	...
) {
	// format
	char buf[16]; // not getting any longer on 128px

    va_list args;
    va_start(args, fmt);
    int len = vsnprintf(buf, sizeof(buf), fmt, args);
	if (len >= sizeof(buf)) len = sizeof(buf) - 1;
    va_end(args);

	// go through string
    for (int i = 0; i < len; i++) {
        unsigned char c = (unsigned char)buf[i];

		// only valid characters
		if (c < 32 || c > 128) continue;
		c -= 32; // don't waste space on control characters

		// display character
        int sx = (c % CHARS_PER_ROW) * CHAR_WIDTH;
        int sy = (c / CHARS_PER_ROW) * CHAR_HEIGHT;
        display_cell(
            x + i * CHAR_WIDTH, y,
            sx, sy,
            CHAR_WIDTH, CHAR_HEIGHT
        );
    }
}
