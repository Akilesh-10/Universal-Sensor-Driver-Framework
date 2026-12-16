#include "ring_buffer.h"
#include <stdio.h>
#include <string.h>

#define TEST_BUFFER_SIZE 64

static uint8_t test_buffer[TEST_BUFFER_SIZE];
static ring_buffer_t rb;

static int tests_passed = 0;
static int tests_failed = 0;

static void test_print_result(const char* test_name, int passed,
                              const char* expected, const char* actual)
{
    printf("\n--- %s ---\n", test_name);
    if (passed) {
        printf("RESULT: PASS\n");
        tests_passed++;
    } else {
        printf("RESULT: FAIL\n");
        printf("EXPECTED: %s\n", expected ? expected : "NULL");
        printf("ACTUAL: %s\n", actual ? actual : "NULL");
        tests_failed++;
    }
}

static void test_init(void)
{
    ring_buffer_result_t result;
    const char *expected = "RING_BUFFER_OK";

    result = ring_buffer_init(&rb, test_buffer, TEST_BUFFER_SIZE);

    test_print_result("test_init",
                      result == RING_BUFFER_OK ? 1 : 0,
                      expected,
                      result == RING_BUFFER_OK ? "RING_BUFFER_OK" : "OTHER");
}

static void test_init_null(void)
{
    ring_buffer_result_t result;
    const char *expected = "RING_BUFFER_ERROR_INVALID";

    result = ring_buffer_init(NULL, test_buffer, TEST_BUFFER_SIZE);

    test_print_result("test_init_null",
                      result == RING_BUFFER_ERROR_INVALID ? 1 : 0,
                      expected,
                      result == RING_BUFFER_OK ? "RING_BUFFER_OK" :
                      "RING_BUFFER_ERROR_INVALID");
}

static void test_push_pop(void)
{
    int passed = 1;
    const char *expected = "PASS";
    char actual[32];

    ring_buffer_init(&rb, test_buffer, TEST_BUFFER_SIZE);

    if (ring_buffer_push(&rb, 0xAA) != RING_BUFFER_OK) {
        passed = 0;
    }
    if (ring_buffer_push(&rb, 0xBB) != RING_BUFFER_OK) {
        passed = 0;
    }

    uint8_t data;
    if (ring_buffer_pop(&rb, &data) != RING_BUFFER_OK || data != 0xAA) {
        passed = 0;
    }
    if (ring_buffer_pop(&rb, &data) != RING_BUFFER_OK || data != 0xBB) {
        passed = 0;
    }

    sprintf(actual, "%s", passed ? "PASS" : "FAIL");
    test_print_result("test_push_pop", passed, expected, actual);
}

static void test_wraparound(void)
{
    int passed = 1;
    const char *expected = "PASS";
    char actual[32];

    ring_buffer_init(&rb, test_buffer, 4);

    ring_buffer_push(&rb, 1);
    ring_buffer_push(&rb, 2);
    ring_buffer_push(&rb, 3);
    ring_buffer_push(&rb, 4);

    if (!ring_buffer_is_full(&rb)) {
        passed = 0;
    }

    if (ring_buffer_push(&rb, 5) != RING_BUFFER_FULL) {
        passed = 0;
    }

    uint8_t data;
    ring_buffer_pop(&rb, &data);
    ring_buffer_pop(&rb, &data);
    ring_buffer_pop(&rb, &data);
    ring_buffer_pop(&rb, &data);

    if (data != 4) {
        passed = 0;
    }

    if (!ring_buffer_is_empty(&rb)) {
        passed = 0;
    }

    ring_buffer_push(&rb, 0xAA);
    ring_buffer_pop(&rb, &data);

    if (data != 0xAA) {
        passed = 0;
    }

    sprintf(actual, "%s", passed ? "PASS" : "FAIL");
    test_print_result("test_wraparound", passed, expected, actual);
}

static void test_full_empty(void)
{
    int passed = 1;
    const char *expected = "PASS";
    char actual[32];

    ring_buffer_init(&rb, test_buffer, TEST_BUFFER_SIZE);

    if (!ring_buffer_is_empty(&rb)) {
        passed = 0;
    }

    if (ring_buffer_count(&rb) != 0) {
        passed = 0;
    }

    for (int i = 0; i < TEST_BUFFER_SIZE; i++) {
        if (ring_buffer_push(&rb, (uint8_t)i) != RING_BUFFER_OK) {
            passed = 0;
            break;
        }
    }

    if (!ring_buffer_is_full(&rb)) {
        passed = 0;
    }

    if (ring_buffer_count(&rb) != TEST_BUFFER_SIZE) {
        passed = 0;
    }

    for (int i = 0; i < TEST_BUFFER_SIZE; i++) {
        uint8_t data;
        if (ring_buffer_pop(&rb, &data) != RING_BUFFER_OK || data != (uint8_t)i) {
            passed = 0;
            break;
        }
    }

    if (!ring_buffer_is_empty(&rb)) {
        passed = 0;
    }

    sprintf(actual, "%s", passed ? "PASS" : "FAIL");
    test_print_result("test_full_empty", passed, expected, actual);
}

static void test_overflow(void)
{
    int passed = 1;
    const char *expected = "PASS";
    char actual[32];

    ring_buffer_init(&rb, test_buffer, 4);

    ring_buffer_push(&rb, 1);
    ring_buffer_push(&rb, 2);
    ring_buffer_push(&rb, 3);
    ring_buffer_push(&rb, 4);

    ring_buffer_push(&rb, 5);

    if (ring_buffer_get_overflow_count(&rb) != 1) {
        passed = 0;
    }

    sprintf(actual, "%s", passed ? "PASS" : "FAIL");
    test_print_result("test_overflow", passed, expected, actual);
}

static void test_peek(void)
{
    int passed = 1;
    const char *expected = "PASS";
    char actual[32];

    ring_buffer_init(&rb, test_buffer, TEST_BUFFER_SIZE);

    ring_buffer_push(&rb, 0xAA);
    ring_buffer_push(&rb, 0xBB);

    uint8_t data;
    if (ring_buffer_peek(&rb, &data) != RING_BUFFER_OK || data != 0xAA) {
        passed = 0;
    }

    if (ring_buffer_count(&rb) != 2) {
        passed = 0;
    }

    sprintf(actual, "%s", passed ? "PASS" : "FAIL");
    test_print_result("test_peek", passed, expected, actual);
}

static void test_clear(void)
{
    int passed = 1;
    const char *expected = "PASS";
    char actual[32];

    ring_buffer_init(&rb, test_buffer, TEST_BUFFER_SIZE);

    ring_buffer_push(&rb, 1);
    ring_buffer_push(&rb, 2);

    ring_buffer_clear(&rb);

    if (!ring_buffer_is_empty(&rb)) {
        passed = 0;
    }

    if (ring_buffer_count(&rb) != 0) {
        passed = 0;
    }

    sprintf(actual, "%s", passed ? "PASS" : "FAIL");
    test_print_result("test_clear", passed, expected, actual);
}

static void test_pop_empty(void)
{
    int passed = 1;
    const char *expected = "RING_BUFFER_EMPTY";

    ring_buffer_init(&rb, test_buffer, TEST_BUFFER_SIZE);

    uint8_t data;
    ring_buffer_result_t result = ring_buffer_pop(&rb, &data);

    test_print_result("test_pop_empty",
                      result == RING_BUFFER_EMPTY ? 1 : 0,
                      expected,
                      result == RING_BUFFER_EMPTY ? "RING_BUFFER_EMPTY" : "OK");
}

int main(void)
{
    printf("\n========================================\n");
    printf("Ring Buffer Unit Tests\n");
    printf("========================================\n");

    test_init();
    test_init_null();
    test_push_pop();
    test_wraparound();
    test_full_empty();
    test_overflow();
    test_peek();
    test_clear();
    test_pop_empty();

    printf("\n========================================\n");
    printf("Test Results:\n");
    printf("PASSED: %d\n", tests_passed);
    printf("FAILED: %d\n", tests_failed);
    printf("========================================\n");

    return (tests_failed > 0) ? 1 : 0;
}