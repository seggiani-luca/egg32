#include "serial.h"

#include "esp_err.h"
#include "nvs.h"
#include "nvs_flash.h"

#include <string.h>

// nvs namespace for pet data
#define SERIAL_NAMESPACE "pet_data"

// nvs keys
#define SERIAL_KEY            "main_pet"       // main player pet
#define SERIAL_FURNITURE_KEY  "furniture"      // default furniture
#define SERIAL_ITEM_KEY       "item"           // default items
#define SERIAL_EDIBLE_ITM_KEY "edible_item"    // default items
#define SERIAL_SHOWER_ITM_KEY "shower_item"    // default items
#define SERIAL_FURN_ITM_KEY   "furniture_item" // default items

/* NVS handling */

void serial_init(void) {
	// initialize NVS
	esp_err_t err = nvs_flash_init();

	// reset NVS on errors / new version
	if (err == ESP_ERR_NVS_NO_FREE_PAGES ||
		err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
		ESP_ERROR_CHECK(nvs_flash_erase());
		ESP_ERROR_CHECK(nvs_flash_init());
	} else {
		ESP_ERROR_CHECK(err);
	}
}

/* pet serialization */

int serial_pet_defined(void) {
	// get NVS handle
	nvs_handle_t h;
	esp_err_t err = nvs_open(SERIAL_NAMESPACE, NVS_READONLY, &h);
	if (err != ESP_OK) return 0;

	// query main pet size
	size_t size = 0;
	err = nvs_get_blob(h, SERIAL_KEY, NULL, &size);
	nvs_close(h);

	// pet is there if size matches
	return (err == ESP_OK && size == sizeof(pet));
}

void serial_reset_pet(void) {
	// get NVS handle
	nvs_handle_t h;
	ESP_ERROR_CHECK(nvs_open(SERIAL_NAMESPACE, NVS_READWRITE, &h));

	// erase pet key
	esp_err_t err = nvs_erase_key(h, SERIAL_KEY);
	if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) {
		ESP_ERROR_CHECK(err);
	}

	// commit to NVS
	ESP_ERROR_CHECK(nvs_commit(h));
	nvs_close(h);
}

void serial_read_pet(pet *p) {
	// get NVS handle
	nvs_handle_t h;
	ESP_ERROR_CHECK(nvs_open(SERIAL_NAMESPACE, NVS_READONLY, &h));

	// read pet key
	size_t size = sizeof(*p);
	ESP_ERROR_CHECK(nvs_get_blob(h, SERIAL_KEY, p, &size));
	nvs_close(h);
}

void serial_write_pet(pet *p) {
	// get NVS handle
	nvs_handle_t h;
	ESP_ERROR_CHECK(nvs_open(SERIAL_NAMESPACE, NVS_READWRITE, &h));

	// write pet key
	ESP_ERROR_CHECK(nvs_set_blob(h, SERIAL_KEY, p, sizeof(*p)));

	// commit to NVS
	ESP_ERROR_CHECK(nvs_commit(h));
	nvs_close(h);
}

/* furniture serialization */

// struct for furniture data
typedef struct {
	int16_t slots[NUM_FURNITURE_SETS][3];
} furniture_serial_data;

void serial_read_furniture(void) {
	// get furniture items
	static int num_furniture_items;
	static furniture_item* furniture_items;
	furniture_items = serial_read_furniture_items(&num_furniture_items);

	// prepare data
	furniture_serial_data data;

	// get NVS handle
	nvs_handle_t h;
	ESP_ERROR_CHECK(nvs_open(SERIAL_NAMESPACE, NVS_READONLY, &h));

	// read furniture key
	size_t size = sizeof(data);
	esp_err_t err = nvs_get_blob(h, SERIAL_FURNITURE_KEY, &data, &size);

	// missingor incompatible saved data: keep current defaults
	if (err != ESP_OK || size != sizeof(data)) {
		nvs_close(h);
		return;
	}

	// read furniture data back
	for (int i = 0; i < NUM_FURNITURE_SETS; i++) {
		furniture_set *set = furniture_sets[i];
		furniture_item **slots[3] = {&set->left, &set->right, &set->bottom};

		for (int j = 0; j < 3; j++) {
			int idx = data.slots[i][j];

			if (idx == -1) {
				*slots[j] = NULL;
			} else if (idx >= 0 && idx < num_furniture_items) {
				*slots[j] = &furniture_items[idx];
			}
		}
	}

	nvs_close(h);
}

void serial_write_furniture(void) {
	// get furniture items
	static int num_furniture_items;
	static furniture_item* furniture_items;
	furniture_items = serial_read_furniture_items(&num_furniture_items);

	// build furniture data
	furniture_serial_data data;
	for (int i = 0; i < NUM_FURNITURE_SETS; i++) {
		furniture_set *set = furniture_sets[i];
		furniture_item *items[3] = {set->left, set->right, set->bottom};

		for (int j = 0; j < 3; j++) {
			data.slots[i][j] = -1;

			if (!items[j]) continue;

			for (int k = 0; k < NUM_FURNITURE_ITEMS; k++) {
				if (items[j] == &furniture_items[k]) {
					data.slots[i][j] = k;
					break;
				}
			}
		}
	}

	// get NVS handle
	nvs_handle_t h;
	ESP_ERROR_CHECK(nvs_open(SERIAL_NAMESPACE, NVS_READWRITE, &h));

	// write furniture data
	ESP_ERROR_CHECK(nvs_set_blob(h, SERIAL_FURNITURE_KEY, &data, sizeof(data)));

	// commit to NVS
	ESP_ERROR_CHECK(nvs_commit(h));
	nvs_close(h);
}

/* hiscore serialization */

// nvs minigame key prefix
#define SERIAL_HISCORE_PREFIX "hs_"

int serial_read_hiscore(const char *game) {
	// get NVS handle
	nvs_handle_t h;
	ESP_ERROR_CHECK(nvs_open(SERIAL_NAMESPACE, NVS_READONLY, &h));

	// build key
	char key[16];
	snprintf(key, sizeof(key), SERIAL_HISCORE_PREFIX "%s", game);

	// get high score
	int val = 0;
	esp_err_t err = nvs_get_i32(h, key, (int32_t *)&val);
	nvs_close(h);

	if (err == ESP_ERR_NVS_NOT_FOUND) return 0;

	ESP_ERROR_CHECK(err);
	return val;
}

void serial_write_hiscore(const char *game, int val) {
	// get NVS handle
	nvs_handle_t h;
	ESP_ERROR_CHECK(nvs_open(SERIAL_NAMESPACE, NVS_READWRITE, &h));

	// build key
	char key[16];
	snprintf(key, sizeof(key), SERIAL_HISCORE_PREFIX "%s", game);

	// read existing high score
	int32_t hiscore = 0;
	esp_err_t err = nvs_get_i32(h, key, &hiscore);

	if (err == ESP_ERR_NVS_NOT_FOUND) {
		hiscore = 0;
	} else {
		ESP_ERROR_CHECK(err);
	}

	// update only if new record
	if (val > hiscore) {
		ESP_ERROR_CHECK(nvs_set_i32(h, key, val));
		ESP_ERROR_CHECK(nvs_commit(h));
	}

	nvs_close(h);
}

/* minigame unlock serialization */

#define SERIAL_UNLOCK_PREFIX "u_"

int serial_read_minigame_unlocked(const char *game) {
	// get NVS handle
	nvs_handle_t h;
	esp_err_t err = nvs_open(SERIAL_NAMESPACE, NVS_READONLY, &h);
	if (err != ESP_OK) {
		return 0;
	}

	// build key
	char key[16];
	snprintf(key, sizeof(key), SERIAL_UNLOCK_PREFIX "%s", game);

	// read unlock flag
	int8_t unlocked = 0;
	err = nvs_get_i8(h, key, &unlocked);
	nvs_close(h);

	if (err == ESP_OK) {
		return unlocked != 0;
	}

	return 0;
}

void serial_write_minigame_unlocked(const char *game, int unlocked) {
	// get NVS handle
	nvs_handle_t h;
	ESP_ERROR_CHECK(nvs_open(SERIAL_NAMESPACE, NVS_READWRITE, &h));

	// build key
	char key[16];
	snprintf(key, sizeof(key), SERIAL_UNLOCK_PREFIX "%s", game);

	// write unlock flag
	ESP_ERROR_CHECK(nvs_set_i8(h, key, (int8_t)(unlocked ? 1 : 0)));
	ESP_ERROR_CHECK(nvs_commit(h));

	nvs_close(h);
}

void serial_unlock_minigame(const char *game) {
	serial_write_minigame_unlocked(game, 1);
}

/* item serialization */

// max size of item lists
#define MAX_ITEMS 64

// item read helper
int serial_read_items(
	const char *key,
	void *buffer,
	size_t item_size,
	size_t max_items,
	int *num
) {
	// get NVS handle
	nvs_handle_t h;
	ESP_ERROR_CHECK(nvs_open(SERIAL_NAMESPACE, NVS_READONLY, &h));

	// read item key
	size_t size = item_size * max_items;
	esp_err_t err = nvs_get_blob(h, key, buffer, &size);

	// missing or incompatible saved data: keep current defaults
	if (err != ESP_OK ||
		size > item_size * max_items ||
		size % item_size != 0) {
		*num = 0;
		nvs_close(h);
		return 0;
	}

	*num = size / item_size;

	nvs_close(h);
	return 1;
}

// item write helper
int serial_write_item(
	const char *key,
	void *buffer,
	size_t item_size,
	size_t max_items,
	const void *item
) {
	// get NVS handle
	nvs_handle_t h;
	ESP_ERROR_CHECK(nvs_open(SERIAL_NAMESPACE, NVS_READWRITE, &h));

	// read item key
	size_t size = item_size * max_items;
	esp_err_t err = nvs_get_blob(h, key, buffer, &size);

	// missing or incompatible saved data: keep current defaults
	int cur = 0;

	if (err == ESP_OK) {
		if (size > item_size * max_items || size % item_size != 0) {
			nvs_close(h);
			return 0;
		}

		cur = size / item_size;
	} else if (err != ESP_ERR_NVS_NOT_FOUND) {
		nvs_close(h);
		return 0;
	}

	// don't duplicate keys
	for (int i = 0; i < cur; i++) {
		void *existing = (char *)buffer + i * item_size;

		if (strcmp(get_item_name(existing), get_item_name(item)) == 0) {
			nvs_close(h);
			return 0;
		}
	}

	// add to next slot
	if (cur >= max_items) {
		nvs_close(h);
		return 0;
	}

	memcpy((char *)buffer + cur * item_size, item, item_size);

	// write item data
	err = nvs_set_blob(h, key, buffer, (cur + 1) * item_size);

	// commit to NVS
	if (err == ESP_OK) {
		err = nvs_commit(h);
	}

	nvs_close(h);
	return err == ESP_OK;
}

// loaded item arrays
edible_item loaded_edible_items[MAX_ITEMS];
shower_item loaded_shower_items[MAX_ITEMS];
furniture_item loaded_furniture_items[MAX_ITEMS];

edible_item *serial_read_edible_items(int *num) {
	return serial_read_items(
		SERIAL_EDIBLE_ITM_KEY,
		loaded_edible_items,
		sizeof(edible_item), MAX_ITEMS, num
	) ? loaded_edible_items : NULL;
}

shower_item *serial_read_shower_items(int *num) {
	return serial_read_items(
		SERIAL_SHOWER_ITM_KEY,
		loaded_shower_items,
		sizeof(shower_item), MAX_ITEMS, num
	) ? loaded_shower_items : NULL;
}

furniture_item *serial_read_furniture_items(int *num) {
	return serial_read_items(
		SERIAL_FURN_ITM_KEY,
		loaded_furniture_items,
		sizeof(furniture_item), MAX_ITEMS, num
	) ? loaded_furniture_items : NULL;
}

int serial_write_edible_item(edible_item itm) {
	return serial_write_item(
		SERIAL_EDIBLE_ITM_KEY, loaded_edible_items,
		sizeof(edible_item), MAX_ITEMS, &itm
	);
}

int serial_write_shower_item(shower_item itm) {
	return serial_write_item(
		SERIAL_SHOWER_ITM_KEY, loaded_shower_items,
		sizeof(shower_item), MAX_ITEMS, &itm
	);
}

int serial_write_furniture_item(furniture_item itm) {
	return serial_write_item(
		SERIAL_FURN_ITM_KEY, loaded_furniture_items,
		sizeof(furniture_item), MAX_ITEMS, &itm
	);
}

/* state wipe */

void serial_wipe_state(void) {
	// get NVS handle
	nvs_handle_t h;
	ESP_ERROR_CHECK(nvs_open(SERIAL_NAMESPACE, NVS_READWRITE, &h));

	// erase all key-value pairs in namespace
	ESP_ERROR_CHECK(nvs_erase_all(h));
	ESP_ERROR_CHECK(nvs_commit(h));

	nvs_close(h);

	// clear in-memory item caches
	memset(loaded_edible_items, 0, sizeof(loaded_edible_items));
	memset(loaded_shower_items, 0, sizeof(loaded_shower_items));
	memset(loaded_furniture_items, 0, sizeof(loaded_furniture_items));

	// clear main pet
	memset(&main_pet, 0, sizeof(pet));
}
