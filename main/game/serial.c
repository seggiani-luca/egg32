#include "include/serial.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "esp_err.h"

// NVS namespace for pet data
#define SERIAL_NAMESPACE "pet_data"

// NVS key for main pet
#define SERIAL_KEY       "main_pet"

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

void serial_read_pet(pet* p) {
	// get NVS handle
	nvs_handle_t h;
	ESP_ERROR_CHECK(nvs_open(SERIAL_NAMESPACE, NVS_READONLY, &h));

	// read pet key
	size_t size = sizeof(*p);
	ESP_ERROR_CHECK(nvs_get_blob(h, SERIAL_KEY, p, &size));

	nvs_close(h);
}

void serial_write_pet(pet* p) {
	// get NVS handle
	nvs_handle_t h;
	ESP_ERROR_CHECK(nvs_open(SERIAL_NAMESPACE, NVS_READWRITE, &h));

	// write pet key
	ESP_ERROR_CHECK(nvs_set_blob(h, SERIAL_KEY, p, sizeof(*p)));

	// commit to NVS
	ESP_ERROR_CHECK(nvs_commit(h));

	nvs_close(h);
}
