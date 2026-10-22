#include "include/gui.h"
#include "include/menu.h"
#include "include/display.h"

// draw upper option menu
void draw_option_menu(void* menu, size_t stride, int cur, int max) {
	if (!menu || stride < sizeof(menu_option)
	|| cur < 0 || cur >= max)
		return;

	// 4 per row
	int s = (cur / 4) * 4;

	// render options
	for(int i = 0; i < 4; i++) {
		int idx = i + s;
		if(idx > max) break;

		const menu_option *opt =
			(const menu_option *)((const char *)menu + idx * stride);
		int hpos = (idx % 4) * 4 * ATLAS_CELL_SIZE;

		// bracket if selected
		if(idx == cur) {
			display_text(hpos, 0, "[  ]");
		}

		// render icon
		display_cell(
			hpos + ATLAS_CELL_SIZE,
			0, 
			opt->u * ATLAS_CELL_SIZE,
			opt->v * ATLAS_CELL_SIZE, 
			2 * ATLAS_CELL_SIZE,
			2 * ATLAS_CELL_SIZE
		);
	}
}
