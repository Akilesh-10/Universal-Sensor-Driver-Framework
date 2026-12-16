#ifndef SENSOR_INIT_H
#define SENSOR_INIT_H

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    SENSOR_INIT_OK = 0,
    SENSOR_INIT_PARTIAL
} sensor_init_result_t;

sensor_init_result_t sensor_init_register_all(void);

#ifdef __cplusplus
}
#endif

#endif
