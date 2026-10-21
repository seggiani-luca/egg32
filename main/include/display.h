#ifndef DISPLAY_H
#define DISPLAY_H

#include "../../data/atlas.h"
#include <stdint.h>

// I2C parameters 
#define I2C_BUS_PORT               0          // internal I2C bus
#define I2C_SCL_PIN                GPIO_NUM_5 // I2C SCL pin
#define I2C_SDA_PIN                GPIO_NUM_6 // I2C SDA pin
#define I2C_RST_PIN                -1         // I2C reset pin (none)
#define I2C_HW_ADDR                0x3C       // display I2C address
#define I2C_TRANSACTION_TIMEOUT_MS 1000       // I2C transaction timeout

// display parameters
#define LCD_PIXEL_CLOCK_HZ         (400 * 1000) // I2C display clock
#define LCD_CMD_BITS               8            // display command bits
#define LCD_PARAM_BITS             8            // display parameter bits
#define LCD_V_RES                  64           // vertical resolution
#define LCD_H_RES                  128          // horizontal resolution

// initializes display
void display_init();

// shutds down display
void display_off();

// clears framebuffer with given byte
void display_clear(uint8_t byte);

// flushes framebuffer to display
void display_flush();

// atlas parameters
#define ATLAS_CELL_SIZE 8                                // size of atlas cell
#define ATLAS_CELL_COLS (ATLAS_WIDTH / ATLAS_CELL_SIZE)  // atlas cell columns
#define ATLAS_CELL_ROWS (ATLAS_HEIGHT / ATLAS_CELL_SIZE) // atlas cell rows

// writes a set of atlas cells, starting at (x, y) with size (u, v), at (x, y),
// to the framebuffer
void display_cell(
	int x, int y,
	int u, int v, int w, int h
);

// tetx parameters
#define CHAR_HEIGHT   16                         // font character height
#define CHAR_WIDTH    8                          // font character width
#define CHARS_PER_ROW (ATLAS_WIDTH / CHAR_WIDTH) // font characters per row

// writes a line of text, starting at (x, y), to the framebuffer
void display_text(
	int x, int y,
	const char* fmt,
	...
);

#endif
