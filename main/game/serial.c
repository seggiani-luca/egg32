#include "include/serial.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "esp_err.h"

#define SERIAL_NAMESPACE "pet_data"
#define SERIAL_KEY       "main_pet"

void serial_init(void) {
    esp_err_t err = nvs_flash_init();

    if (err == ESP_ERR_NVS_NO_FREE_PAGES ||
        err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ESP_ERROR_CHECK(nvs_flash_init());
    } else {
        ESP_ERROR_CHECK(err);
    }
}

int serial_pet_defined() {
	// access namespace
	nvs_handle_t h;
	esp_err_t err = nvs_open(
		SERIAL_NAMESPACE,
		NVS_READONLY,
		&h
	);
	if(err != ESP_OK) return 0;

	// query pet size
	size_t size = 0;
	err = nvs_get_blob(h, SERIAL_KEY, NULL, &size);
	nvs_close(h);

	// check that it's an actual pet
    return err == ESP_OK && size == sizeof(pet);
}

void serial_reset_pet() {
	// access namespace
	nvs_handle_t h;
	ESP_ERROR_CHECK(nvs_open(
		SERIAL_NAMESPACE,
		NVS_READWRITE,
		&h
	));

	// erase key
	esp_err_t err = nvs_erase_key(h, SERIAL_KEY);
	if(err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND)
		ESP_ERROR_CHECK(err);

	// commit
    ESP_ERROR_CHECK(nvs_commit(h));
    nvs_close(h);
}

void serial_read_pet(pet* p) {
	// access namespace
	nvs_handle_t h;
	ESP_ERROR_CHECK(nvs_open(
		SERIAL_NAMESPACE,
		NVS_READONLY,
		&h
	));

	// query pet
	size_t size = sizeof(*p);
	ESP_ERROR_CHECK(nvs_get_blob(h, SERIAL_KEY, p, &size));
	nvs_close(h);
}

void serial_write_pet(pet* p) {
	// access namespace
	nvs_handle_t h;
	ESP_ERROR_CHECK(nvs_open(
		SERIAL_NAMESPACE,
		NVS_READWRITE,
		&h
	));

	// write pet
	ESP_ERROR_CHECK(nvs_set_blob(h, SERIAL_KEY, p, sizeof(*p)));

	// commit
    ESP_ERROR_CHECK(nvs_commit(h));
    nvs_close(h);
}
