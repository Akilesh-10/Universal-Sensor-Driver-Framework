#include "sensor_filters.h"
#include <stdio.h>
#include <math.h>

static int tests_passed = 0;
static int tests_failed = 0;

static void test_print(const char *test_name, int passed)
{
    printf("TEST: %-40s %s\n", test_name, passed ? "[PASS]" : "[FAIL]");
    if (passed) {
        tests_passed++;
    } else {
        tests_failed++;
    }
}

static void test_filter_init_null_params(void)
{
    int passed = 1;
    sensor_filter_state_t state;

    if (filter_init(NULL, NULL) == true) {
        passed = 0;
    }

    sensor_filter_config_t config = {0};
    if (filter_init(&state, NULL) == true) {
        passed = 0;
    }

    if (filter_init(NULL, &config) == true) {
        passed = 0;
    }

    test_print("test_filter_init_null_params", passed);
}

static void test_filter_none(void)
{
    int passed = 1;

    sensor_filter_state_t state;
    sensor_filter_config_t config = {
        .type = FILTER_TYPE_NONE,
        .alpha = 0.5f,
        .window_size = 0
    };

    if (!filter_init(&state, &config)) {
        passed = 0;
    }

    float input = 10.5f;
    float output = filter_update(&state, input);

    if (fabs(output - input) > 0.001f) {
        passed = 0;
    }

    test_print("test_filter_none", passed);
}

static void test_exponential_filter(void)
{
    int passed = 1;

    sensor_filter_state_t state;
    sensor_filter_config_t config = {
        .type = FILTER_TYPE_EXPONENTIAL,
        .alpha = 0.5f
    };

    if (!filter_init(&state, &config)) {
        passed = 0;
    }

    float output1 = filter_update(&state, 10.0f);
    if (fabs(output1 - 10.0f) > 0.1f) {
        passed = 0;
    }

    float output2 = filter_update(&state, 20.0f);
    float expected = 0.5f * 20.0f + 0.5f * 10.0f;

    if (fabs(output2 - expected) > 0.1f) {
        passed = 0;
    }

    test_print("test_exponential_filter", passed);
}

static void test_moving_average_filter(void)
{
    int passed = 1;

    sensor_filter_state_t state;
    sensor_filter_config_t config = {
        .type = FILTER_TYPE_MOVING_AVERAGE,
        .alpha = 0.0f,
        .window_size = 5
    };

    if (!filter_init(&state, &config)) {
        passed = 0;
    }

    for (int i = 0; i < 5; i++) {
        float output = filter_update(&state, 10.0f);
        if (fabs(output - 10.0f) > 0.1f) {
            passed = 0;
        }
    }

    float output = filter_update(&state, 20.0f);
    float expected = (10.0f * 4.0f + 20.0f) / 5.0f;

    if (fabs(output - expected) > 0.1f) {
        passed = 0;
    }

    test_print("test_moving_average_filter", passed);
}

static void test_filter_reset(void)
{
    int passed = 1;

    sensor_filter_state_t state;
    sensor_filter_config_t config = {
        .type = FILTER_TYPE_EXPONENTIAL,
        .alpha = 0.5f
    };

    filter_init(&state, &config);

    filter_update(&state, 10.0f);
    filter_update(&state, 20.0f);

    filter_reset(&state);

    float output = filter_update(&state, 10.0f);
    if (fabs(output - 10.0f) > 0.1f) {
        passed = 0;
    }

    test_print("test_filter_reset", passed);
}

static void test_filter_steady_state(void)
{
    int passed = 1;

    sensor_filter_state_t state;
    sensor_filter_config_t config = {
        .type = FILTER_TYPE_EXPONENTIAL,
        .alpha = 0.5f
    };

    filter_init(&state, &config);

    for (int i = 0; i < 10; i++) {
        float output = filter_update(&state, 5.0f);
        if (fabs(output - 5.0f) > 0.1f) {
            passed = 0;
        }
    }

    test_print("test_filter_steady_state", passed);
}

static void test_filter_changing_input(void)
{
    int passed = 1;

    sensor_filter_state_t state;
    sensor_filter_config_t config = {
        .type = FILTER_TYPE_EXPONENTIAL,
        .alpha = 0.5f
    };

    filter_init(&state, &config);

    float output1 = filter_update(&state, 0.0f);
    float output2 = filter_update(&state, 100.0f);

    if (output2 < 25.0f || output2 > 75.0f) {
        passed = 0;
    }

    test_print("test_filter_changing_input", passed);
}

static void test_filter_invalid_params(void)
{
    int passed = 1;

    sensor_filter_state_t state;
    sensor_filter_config_t config = {
        .type = FILTER_TYPE_EXPONENTIAL,
        .alpha = 1.5f
    };

    if (filter_init(&state, &config)) {
        passed = 0;
    }

    test_print("test_filter_invalid_params", passed);
}

static void test_filter_get_type(void)
{
    int passed = 1;

    sensor_filter_state_t state;
    sensor_filter_config_t config = {
        .type = FILTER_TYPE_MOVING_AVERAGE,
        .alpha = 0.5f,
        .window_size = 5
    };

    filter_init(&state, &config);

    if (filter_get_type(&state) != FILTER_TYPE_MOVING_AVERAGE) {
        passed = 0;
    }

    if (filter_get_type(NULL) != FILTER_TYPE_NONE) {
        passed = 0;
    }

    test_print("test_filter_get_type", passed);
}

int main(void)
{
    printf("\n========================================\n");
    printf("Sensor Filters Unit Tests\n");
    printf("========================================\n\n");

    test_filter_init_null_params();
    test_filter_none();
    test_exponential_filter();
    test_moving_average_filter();
    test_filter_reset();
    test_filter_steady_state();
    test_filter_changing_input();
    test_filter_invalid_params();
    test_filter_get_type();

    printf("\n========================================\n");
    printf("Test Results:\n");
    printf("PASSED: %d\n", tests_passed);
    printf("FAILED: %d\n", tests_failed);
    printf("========================================\n");

    return (tests_failed > 0) ? 1 : 0;
}
