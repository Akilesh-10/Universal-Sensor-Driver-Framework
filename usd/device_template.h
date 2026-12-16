#ifndef DEVICE_TEMPLATE_H
#define DEVICE_TEMPLATE_H

#include <stdint.h>
#include <stdbool.h>
#include "sensor_types.h"
#include "bus_interface.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    DEVICE_STATE_UNINITIALIZED = 0,
    DEVICE_STATE_READY,
    DEVICE_STATE_ACTIVE,
    DEVICE_STATE_ERROR,
    DEVICE_STATE_SLEEP
} device_state_t;

typedef struct {
    uint32_t last_error_code;
    uint32_t error_count;
    uint32_t last_error_timestamp;
    char error_msg[64];
} device_error_t;

typedef struct device_template_s {
    sensor_id_t device_id;
    sensor_type_t device_type;
    char name[32];

    bus_interface_t *bus;

    device_state_t state;
    device_error_t error;

    sensor_config_t config;
    sensor_capability_t capability;

    void *driver_data;

    sensor_status_t (*init)(struct device_template_s *self);
    sensor_status_t (*deinit)(struct device_template_s *self);
    sensor_status_t (*read)(struct device_template_s *self, sensor_data_t *data);
    sensor_status_t (*write)(struct device_template_s *self, const sensor_data_t *data);
    sensor_status_t (*reset)(struct device_template_s *self);
    sensor_status_t (*self_test)(struct device_template_s *self);
    sensor_status_t (*get_capability)(const struct device_template_s *self, sensor_capability_t *cap);
    sensor_status_t (*set_config)(struct device_template_s *self, const sensor_config_t *config);
} device_template_t;

typedef struct device_template_s device_template_s;

sensor_status_t device_init(device_template_t *device, sensor_id_t id, bus_interface_t *bus);
sensor_status_t device_read(device_template_t *device, sensor_data_t *data);
sensor_status_t device_write(device_template_t *device, const sensor_data_t *data);
sensor_status_t device_reset(device_template_t *device);
sensor_status_t device_self_test(device_template_t *device);
device_state_t device_get_state(const device_template_t *device);
sensor_status_t device_get_capability(const device_template_t *device, sensor_capability_t *cap);
sensor_status_t device_set_config(device_template_t *device, const sensor_config_t *config);
sensor_status_t device_deinit(device_template_t *device);
sensor_status_t device_read_register(device_template_t *device, uint8_t reg, uint8_t *data);
sensor_status_t device_write_register(device_template_t *device, uint8_t reg, uint8_t data);
sensor_status_t device_read_registers(device_template_t *device, uint8_t reg, uint8_t *data, uint16_t len);
sensor_status_t device_write_registers(device_template_t *device, uint8_t reg, const uint8_t *data, uint16_t len);

#ifdef __cplusplus
}
#endif

#endif
