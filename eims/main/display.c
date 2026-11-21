#include "include/display.h"

#include "driver/i2c_master.h"
#include "esp_err.h"
#include "esp_lcd_panel_dev.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_ssd1306.h"
#include "esp_log.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#define LCD_BUF_SIZE (LCD_H_RES * LCD_V_RES / 8)

// display framebuffer
static uint8_t fbuf[LCD_BUF_SIZE];

// i2c bus and display panel handles
static i2c_master_bus_handle_t i2c_bus = NULL;
static esp_lcd_panel_io_handle_t io_handle = NULL;
static esp_lcd_panel_handle_t panel_handle = NULL;

void display_init(void) {
	ESP_LOGI("display", "initializing I2C bus");
	i2c_master_bus_config_t bus_config = {
		.clk_source = I2C_CLK_SRC_DEFAULT,
		.glitch_ignore_cnt = 7,
		.i2c_port = I2C_BUS_PORT,
		.sda_io_num = I2C_SDA_PIN,
		.scl_io_num = I2C_SCL_PIN,
		.flags.enable_internal_pullup = true,
	};
	ESP_ERROR_CHECK(i2c_new_master_bus(&bus_config, &i2c_bus));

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

	ESP_LOGI("display", "installing SSD1306 panel driver");
	esp_lcd_panel_dev_config_t panel_config = {
		.bits_per_pixel = 1,
		.reset_gpio_num = I2C_RST_PIN,
	};
	esp_lcd_panel_ssd1306_config_t ssd1306_config = {
		.height = LCD_V_RES,
	};
	panel_config.vendor_config = &ssd1306_config;
	ESP_ERROR_CHECK(esp_lcd_new_panel_ssd1306(io_handle, &panel_config, &panel_handle));
	ESP_ERROR_CHECK(esp_lcd_panel_reset(panel_handle));
	ESP_ERROR_CHECK(esp_lcd_panel_init(panel_handle));
	ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel_handle, true));

	// configure panel orientation
	esp_lcd_panel_io_tx_param(io_handle, 0xA1, NULL, 0);
	esp_lcd_panel_io_tx_param(io_handle, 0xC8, NULL, 0);
}

void display_off(void) {
	if (!i2c_bus) return;
	ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel_handle, false));
}

void display_clear(uint8_t byte) {
	memset(fbuf, byte, LCD_BUF_SIZE);
}

void display_flush(void) {
	ESP_ERROR_CHECK(esp_lcd_panel_draw_bitmap(
		panel_handle,
		0, 0,
		LCD_H_RES, LCD_V_RES,
		fbuf
	));
}

void display_cell(
	int x, int y,
	int u, int v,
	int w, int h
) {
	// blit sprite from bit-packed atlas with 1-bit alpha transparency
	for (int j = 0; j < h; j++) {
		for (int i = 0; i < w; i++) {
			int sx = u + i;
			int sy = v + j;

			int dx = x + i;
			int dy = y + j;

			if (sx < 0 || sx >= ATLAS_WIDTH || sy < 0 || sy >= ATLAS_HEIGHT ||
				dx < 0 || dx >= LCD_H_RES || dy < 0 || dy >= LCD_V_RES) {
				continue;
			}

			// atlas and fbuf are arranged in 8-pixel vertical pages
			int src = (sy / 8) * ATLAS_WIDTH + sx;
			int src_bit = sy % 8;

			int dst = (dy / 8) * LCD_H_RES + dx;
			int dst_bit = dy % 8;

			uint8_t pixel = (atlas_color[src] >> src_bit) & 1;
			uint8_t alpha = (atlas_alpha[src] >> src_bit) & 1;
			uint8_t mask = (uint8_t)(1 << dst_bit);

			// composite pixel onto framebuffer when alpha is 1
			fbuf[dst] = (fbuf[dst] & ~((uint8_t)(mask * alpha))) |
						((uint8_t)(mask * pixel * alpha));
		}
	}
}

void display_text(int x, int y, const char *fmt, ...) {
	char buf[17]; // max 16 chars fit across 128px screen (16 * 8px) + null terminator

	va_list args;
	va_start(args, fmt);
	int len = vsnprintf(buf, sizeof(buf), fmt, args);
	if (len >= (int)sizeof(buf)) {
		len = (int)sizeof(buf) - 1;
	}
	va_end(args);

	for (int i = 0; i < len; i++) {
		unsigned char c = (unsigned char)buf[i];

		// skip non-printable characters
		if (c < 32 || c > 128) {
			continue;
		}
		c -= 32;

		int sx = (c % CHARS_PER_ROW) * GLYPH_WIDTH;
		int sy = (c / CHARS_PER_ROW) * GLYPH_HEIGHT;
		display_cell(
			x + i * GLYPH_WIDTH, y,
			sx, sy,
			GLYPH_WIDTH, GLYPH_HEIGHT
		);
	}
}
