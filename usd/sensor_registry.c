#include "sensor_registry.h"
#include <string.h>

static sensor_registry_entry_t
registry_entries[SENSOR_REGISTRY_MAX_SENSORS];

static uint32_t registry_count = 0U;
static bool registry_initialized = false;

static int find_entry(sensor_id_t id)
{
    for (uint32_t i = 0U; i < registry_count; i++)
    {
        if (registry_entries[i].id == id)
        {
            return (int)i;
        }
    }

    return -1;
}

sensor_registry_result_t sensor_registry_init(void)
{
    memset(
        registry_entries,
        0,
        sizeof(registry_entries)
    );

    registry_count = 0U;
    registry_initialized = true;

    return SENSOR_REGISTRY_OK;
}

sensor_registry_result_t sensor_registry_add(
    device_template_t *device)
{
    if (!registry_initialized)
    {
        return SENSOR_REGISTRY_ERROR_INVALID_PARAM;
    }

    if (device == NULL)
    {
        return SENSOR_REGISTRY_ERROR_NULL;
    }

    if (registry_count >= SENSOR_REGISTRY_MAX_SENSORS)
    {
        return SENSOR_REGISTRY_ERROR_FULL;
    }

    if (find_entry(device->device_id) >= 0)
    {
        return SENSOR_REGISTRY_ERROR_DUPLICATE;
    }

    registry_entries[registry_count].id =
        device->device_id;

    registry_entries[registry_count].type =
        device->device_type;

    registry_entries[registry_count].device =
        device;

    registry_entries[registry_count].active = true;

    registry_count++;

    return SENSOR_REGISTRY_OK;
}

sensor_registry_result_t sensor_registry_remove(
    sensor_id_t id)
{
    if (!registry_initialized)
    {
        return SENSOR_REGISTRY_ERROR_INVALID_PARAM;
    }

    int index = find_entry(id);

    if (index < 0)
    {
        return SENSOR_REGISTRY_ERROR_NOT_FOUND;
    }

    for (uint32_t i = (uint32_t)index;
         i < registry_count - 1U;
         i++)
    {
        registry_entries[i] =
            registry_entries[i + 1U];
    }

    registry_count--;

    memset(
        &registry_entries[registry_count],
        0,
        sizeof(sensor_registry_entry_t)
    );

    return SENSOR_REGISTRY_OK;
}

device_template_t *sensor_registry_lookup(
    sensor_id_t id)
{
    if (!registry_initialized)
    {
        return NULL;
    }

    int index = find_entry(id);

    if (index < 0)
    {
        return NULL;
    }

    if (!registry_entries[index].active)
    {
        return NULL;
    }

    return registry_entries[index].device;
}

device_template_t *sensor_registry_lookup_by_type(
    sensor_type_t type)
{
    if (!registry_initialized)
    {
        return NULL;
    }

    for (uint32_t i = 0U; i < registry_count; i++)
    {
        if (registry_entries[i].type == type &&
            registry_entries[i].active)
        {
            return registry_entries[i].device;
        }
    }

    return NULL;
}

device_template_t *sensor_registry_get_at(
    uint32_t index)
{
    if (!registry_initialized)
    {
        return NULL;
    }

    if (index >= registry_count)
    {
        return NULL;
    }

    if (!registry_entries[index].active)
    {
        return NULL;
    }

    return registry_entries[index].device;
}

uint32_t sensor_registry_count(void)
{
    if (!registry_initialized)
    {
        return 0U;
    }

    return registry_count;
}

void sensor_registry_get_stats(
    sensor_registry_stats_t *stats)
{
    if (stats == NULL)
    {
        return;
    }

    stats->total_count = registry_count;
    stats->active_count = 0U;
    stats->inactive_count = 0U;

    for (uint32_t i = 0U; i < registry_count; i++)
    {
        if (registry_entries[i].active)
        {
            stats->active_count++;
        }
        else
        {
            stats->inactive_count++;
        }
    }
}

sensor_registry_result_t sensor_registry_clear(void)
{
    if (!registry_initialized)
    {
        return SENSOR_REGISTRY_ERROR_INVALID_PARAM;
    }

    memset(
        registry_entries,
        0,
        sizeof(registry_entries)
    );

    registry_count = 0U;

    return SENSOR_REGISTRY_OK;
}

bool sensor_registry_exists(sensor_id_t id)
{
    if (!registry_initialized)
    {
        return false;
    }

    return find_entry(id) >= 0;
}

sensor_registry_result_t sensor_registry_set_active(
    sensor_id_t id,
    bool enable)
{
    if (!registry_initialized)
    {
        return SENSOR_REGISTRY_ERROR_INVALID_PARAM;
    }

    int index = find_entry(id);

    if (index < 0)
    {
        return SENSOR_REGISTRY_ERROR_NOT_FOUND;
    }

    registry_entries[index].active = enable;

    return SENSOR_REGISTRY_OK;
}