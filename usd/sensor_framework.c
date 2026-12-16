#include "sensor_framework.h"
#include "sensor_registry.h"
#include "sensor_health.h"
#include "device_template.h"

#include <string.h>

static bool framework_initialized = false;
static sensor_framework_stats_t framework_stats;

static void update_stats(sensor_framework_result_t result, bool read_operation)
{
    framework_stats.total_operations++;

    if (read_operation)
    {
        if (result == SENSOR_FRAMEWORK_OK)
        {
            framework_stats.successful_reads++;
        }
        else
        {
            framework_stats.failed_reads++;
        }
    }

    sensor_registry_stats_t stats;
    sensor_registry_get_stats(&stats);

    framework_stats.total_sensors = stats.total_count;
    framework_stats.active_sensors = stats.active_count;
    framework_stats.initialized_sensors = stats.total_count;
}

sensor_framework_result_t sensor_framework_init(void)
{
    if (sensor_registry_init() != SENSOR_REGISTRY_OK)
    {
        return SENSOR_FRAMEWORK_ERROR_INIT_FAILED;
    }

    sensor_health_init();
    memset(&framework_stats, 0, sizeof(framework_stats));
    framework_initialized = true;

    return SENSOR_FRAMEWORK_OK;
}

sensor_framework_result_t sensor_framework_deinit(void)
{
    if (!framework_initialized)
    {
        return SENSOR_FRAMEWORK_ERROR_NOT_INITIALIZED;
    }

    sensor_registry_clear();
    framework_initialized = false;

    return SENSOR_FRAMEWORK_OK;
}

sensor_framework_result_t sensor_framework_register(device_template_t *device)
{
    if (!framework_initialized)
    {
        return SENSOR_FRAMEWORK_ERROR_NOT_INITIALIZED;
    }

    if (device == NULL)
    {
        return SENSOR_FRAMEWORK_ERROR_NULL;
    }

    if (sensor_registry_add(device) != SENSOR_REGISTRY_OK)
    {
        return SENSOR_FRAMEWORK_ERROR_INVALID_PARAM;
    }

    return SENSOR_FRAMEWORK_OK;
}

sensor_framework_result_t sensor_framework_unregister(sensor_id_t id)
{
    if (!framework_initialized)
    {
        return SENSOR_FRAMEWORK_ERROR_NOT_INITIALIZED;
    }

    if (sensor_registry_remove(id) != SENSOR_REGISTRY_OK)
    {
        return SENSOR_FRAMEWORK_ERROR_SENSOR_NOT_FOUND;
    }

    return SENSOR_FRAMEWORK_OK;
}

sensor_framework_result_t sensor_framework_initialize_all(void)
{
    if (!framework_initialized)
    {
        return SENSOR_FRAMEWORK_ERROR_NOT_INITIALIZED;
    }

    uint32_t count = sensor_registry_count();

    for (uint32_t i = 0U; i < count; i++)
    {
        device_template_t *device = sensor_registry_get_at(i);

        if (device == NULL)
        {
            continue;
        }

        if (device->init != NULL)
        {
            sensor_status_t status = device->init(device);

            if (status == SENSOR_STATUS_OK)
            {
                device->state = DEVICE_STATE_READY;
                sensor_health_record_success(device->device_id);
            }
            else if (status == SENSOR_STATUS_DEVICE_NOT_FOUND)
            {
                device->state = DEVICE_STATE_UNINITIALIZED;
            }
            else
            {
                device->state = DEVICE_STATE_ERROR;
                sensor_health_record_failure(device->device_id, status);
            }
        }
        else
        {
            device->state = DEVICE_STATE_READY;
        }
    }

    return SENSOR_FRAMEWORK_OK;
}

sensor_framework_result_t sensor_framework_read(sensor_id_t id, sensor_data_t *data)
{
    if (!framework_initialized)
    {
        return SENSOR_FRAMEWORK_ERROR_NOT_INITIALIZED;
    }

    if (data == NULL)
    {
        return SENSOR_FRAMEWORK_ERROR_NULL;
    }

    device_template_t *device = sensor_registry_lookup(id);

    if (device == NULL)
    {
        return SENSOR_FRAMEWORK_ERROR_SENSOR_NOT_FOUND;
    }

    sensor_status_t status = device_read(device, data);

    if (status != SENSOR_STATUS_OK)
    {
        data->sensor_id = id;
        data->status = status;
        data->valid = false;

        sensor_health_record_failure(id, status);
        update_stats(SENSOR_FRAMEWORK_ERROR_READ_FAILED, true);

        return SENSOR_FRAMEWORK_ERROR_READ_FAILED;
    }

    data->sensor_id = id;
    data->valid = true;
    data->status = SENSOR_STATUS_OK;

    sensor_health_record_success(id);
    update_stats(SENSOR_FRAMEWORK_OK, true);

    return SENSOR_FRAMEWORK_OK;
}

sensor_framework_result_t sensor_framework_read_all(sensor_data_t *data, uint32_t max_count, uint32_t *out_count)
{
    if (!framework_initialized)
    {
        return SENSOR_FRAMEWORK_ERROR_NOT_INITIALIZED;
    }

    if (data == NULL || out_count == NULL || max_count == 0U)
    {
        return SENSOR_FRAMEWORK_ERROR_NULL;
    }

    *out_count = 0U;
    uint32_t count = sensor_registry_count();

    for (uint32_t i = 0U; i < count && *out_count < max_count; i++)
    {
        device_template_t *device = sensor_registry_get_at(i);

        if (device == NULL)
        {
            continue;
        }

        if (sensor_framework_read(device->device_id, &data[*out_count]) == SENSOR_FRAMEWORK_OK)
        {
            (*out_count)++;
        }
    }

    return SENSOR_FRAMEWORK_OK;
}

sensor_handle_t sensor_framework_get_handle(sensor_id_t id)
{
    if (!framework_initialized)
    {
        return NULL;
    }

    return (sensor_handle_t)sensor_registry_lookup(id);
}

sensor_state_t sensor_framework_get_state(sensor_id_t id)
{
    device_template_t *device = sensor_registry_lookup(id);

    if (device == NULL)
    {
        return SENSOR_STATE_UNINITIALIZED;
    }

    switch (device->state)
    {
        case DEVICE_STATE_READY:
            return SENSOR_STATE_READY;

        case DEVICE_STATE_ACTIVE:
            return SENSOR_STATE_MEASURING;

        case DEVICE_STATE_ERROR:
            return SENSOR_STATE_ERROR;

        default:
            return SENSOR_STATE_UNINITIALIZED;
    }
}

sensor_framework_result_t sensor_framework_get_health(sensor_id_t id, sensor_health_state_t *health)
{
    if (!framework_initialized)
    {
        return SENSOR_FRAMEWORK_ERROR_NOT_INITIALIZED;
    }

    if (health == NULL)
    {
        return SENSOR_FRAMEWORK_ERROR_NULL;
    }

    if (!sensor_registry_exists(id))
    {
        return SENSOR_FRAMEWORK_ERROR_SENSOR_NOT_FOUND;
    }

    *health = sensor_health_get_state(id);
    return SENSOR_FRAMEWORK_OK;
}

sensor_framework_result_t sensor_framework_enable(sensor_id_t id, bool enable)
{
    if (!framework_initialized)
    {
        return SENSOR_FRAMEWORK_ERROR_NOT_INITIALIZED;
    }

    if (sensor_registry_set_active(id, enable) != SENSOR_REGISTRY_OK)
    {
        return SENSOR_FRAMEWORK_ERROR_SENSOR_NOT_FOUND;
    }

    return SENSOR_FRAMEWORK_OK;
}

sensor_framework_result_t sensor_framework_reset(sensor_id_t id)
{
    device_template_t *device = sensor_registry_lookup(id);

    if (device == NULL)
    {
        return SENSOR_FRAMEWORK_ERROR_SENSOR_NOT_FOUND;
    }

    return device_reset(device) == SENSOR_STATUS_OK
        ? SENSOR_FRAMEWORK_OK
        : SENSOR_FRAMEWORK_ERROR_INIT_FAILED;
}

void sensor_framework_get_stats(sensor_framework_stats_t *stats)
{
    if (stats != NULL)
    {
        *stats = framework_stats;
    }
}

device_state_t sensor_framework_get_device_state(sensor_id_t id)
{
    device_template_t *device = sensor_registry_lookup(id);

    if (device == NULL)
    {
        return DEVICE_STATE_UNINITIALIZED;
    }

    return device->state;
}
