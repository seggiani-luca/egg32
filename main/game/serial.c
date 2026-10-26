#include "include/serial.h"
#include "esp_err.h"
#include "nvs.h"
#include "nvs_flash.h"

// NVS namespace for pet data
#define SERIAL_NAMESPACE "pet_data"

// NVS keys
#define SERIAL_KEY "main_pet"			 // main player pet
#define SERIAL_FURNITURE_KEY "furniture" // default furniture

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

int serial_pet_defined(void) {
	// get NVS handle
	nvs_handle_t h;
	esp_err_t err = nvs_open(SERIAL_NAMESPACE, NVS_READONLY, &h);
	if (err != ESP_OK)
		return 0;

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

// struct for furniture data
typedef struct {
	int16_t slots[NUM_FURNITURE_SETS][3];
} furniture_serial_data;

void serial_read_furniture(void) {
	// prepare data
	furniture_serial_data data;

	// get NVS handle
	nvs_handle_t h;
	ESP_ERROR_CHECK(nvs_open(SERIAL_NAMESPACE, NVS_READONLY, &h));

	// read furniture key
	size_t size = sizeof(data);
	esp_err_t err = nvs_get_blob(h, SERIAL_FURNITURE_KEY, &data, &size);

	// missing or incompatible saved data: keep current defaults
	if (err != ESP_OK || size != sizeof(data))
		return;

	// read furniture data back
	for (int i = 0; i < NUM_FURNITURE_SETS; i++) {
		furniture_set *set = furniture_sets[i];
		furniture_item **slots[3] = {&set->left, &set->right, &set->bottom};

		for (int j = 0; j < 3; j++) {
			int idx = data.slots[i][j];

			if (idx == -1) {
				*slots[j] = NULL;
			} else if (idx >= 0 && idx < NUM_FURNITURE_ITEMS) {
				*slots[j] = &furniture_items[idx];
			}
		}
	}

	nvs_close(h);
}

void serial_write_furniture(void) {
	// build furniture data
	furniture_serial_data data;
	for (int i = 0; i < NUM_FURNITURE_SETS; i++) {
		furniture_set *set = furniture_sets[i];

		furniture_item *items[3] = {set->left, set->right, set->bottom};

		for (int j = 0; j < 3; j++) {
			data.slots[i][j] = -1;

			if (!items[j])
				continue;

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
