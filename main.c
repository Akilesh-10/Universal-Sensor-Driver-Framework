#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include "stm32f407xx.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "system_clock.h"
#include "systick.h"
#include "gpio.h"
#include "uart.h"
#include "i2c.h"
#include "ring_buffer.h"
#include "sensor_task.h"
#include "app_sensors.h"
#include "app_cli.h"
#include "data_logger.h"
#include "sensor_init.h"

SemaphoreHandle_t g_sensor_data_mutex = NULL;

#define UART_RX_BUF_SIZE 256U
#define UART_TX_BUF_SIZE 512U
static uint8_t uart_rx_storage[UART_RX_BUF_SIZE];
static uint8_t uart_tx_storage[UART_TX_BUF_SIZE];
static ring_buffer_t uart_rx_rb;
static ring_buffer_t uart_tx_rb;

#define DATA_LOGGER_BUF_SIZE 2048U
static uint8_t data_logger_storage[DATA_LOGGER_BUF_SIZE];

static TaskHandle_t g_cli_task_handle = NULL;

static void boot_log(const char *message)
{
    uart_puts(UART_3, message);
}

static void board_gpio_early_init(void)
{
    gpio_init_subsystem();
    gpio_config_t cfg;

    cfg.port          = GPIO_PORT_B;
    cfg.pin           = GPIO_PIN_6;
    cfg.mode          = GPIO_MODE_ALTERNATE;
    cfg.output_type   = GPIO_OUTPUT_OPEN_DRAIN;
    cfg.pull          = GPIO_PULL_UP;
    cfg.speed         = GPIO_SPEED_HIGH;
    cfg.alternative   = GPIO_AF4;
    cfg.initial_value = false;
    gpio_configure(&cfg);

    cfg.pin = GPIO_PIN_7;
    gpio_configure(&cfg);
}

static bool board_uart_init(void)
{
    if (ring_buffer_init(
            &uart_rx_rb,
            uart_rx_storage,
            UART_RX_BUF_SIZE) != RING_BUFFER_OK) {
        return false;
    }

    if (ring_buffer_init(
            &uart_tx_rb,
            uart_tx_storage,
            UART_TX_BUF_SIZE) != RING_BUFFER_OK) {
        return false;
    }

    uart_config_t config = {
        .baudrate        = 9600U,
        .data_bits       = 8U,
        .stop_bits       = 1U,
        .parity          = 0U,
        .hw_flow_control = false,
        .use_interrupt   = true
    };

    return uart_init(
        UART_3,
        &config,
        &uart_rx_rb,
        &uart_tx_rb
    ) == UART_OK;
}

static bool board_i2c_init(void)
{
    i2c_config_t config = {
        .speed         = I2C_SPEED_STANDARD,
        .timeout_ms    = 100U,
        .enable_irq    = false,
        .analog_filter = true
    };

    return i2c_init(
        I2C_1,
        &config
    ) == I2C_OK;
}

static void app_fatal_error(void)
{
    __disable_irq();

    while (1) {
    }
}

int main(void)
{
    uint32_t reset_cause = RCC->CSR;
    RCC->CSR |= RCC_CSR_RMVF;

    if (system_clock_init() != SYSTEM_CLOCK_OK) {
        app_fatal_error();
    }

    systick_init(true);

    g_sensor_data_mutex = xSemaphoreCreateMutex();
    if (g_sensor_data_mutex == NULL) {
        app_fatal_error();
    }

    board_gpio_early_init();

    if (!board_uart_init()) {
        app_fatal_error();
    }

    boot_log("\r\n");
    boot_log("========================================\r\n");
    boot_log("       UNIVERSAL SENSOR DRIVER\r\n");
    boot_log("========================================\r\n");
    boot_log("[BOOT] main() entered\r\n");

    {
        char reset_msg[96];

        if (reset_cause & RCC_CSR_PORRSTF) {
            boot_log("[RESET CAUSE] POWER-ON / POWER-DOWN RESET (POR/PDR)\r\n");
        }

        if (reset_cause & RCC_CSR_BORRSTF) {
            boot_log("[RESET CAUSE] BROWN-OUT RESET (BOR) - VDD dipped below threshold\r\n");
        }

        if (reset_cause & RCC_CSR_PINRSTF) {
            boot_log("[RESET CAUSE] NRST PIN RESET (external reset line pulled low)\r\n");
        }

        if (reset_cause & RCC_CSR_SFTRSTF) {
            boot_log("[RESET CAUSE] SOFTWARE RESET (NVIC_SystemReset() was called)\r\n");
        }

        if (reset_cause & RCC_CSR_IWDGRSTF) {
            boot_log("[RESET CAUSE] INDEPENDENT WATCHDOG RESET (IWDG)\r\n");
        }

        if (reset_cause & RCC_CSR_WWDGRSTF) {
            boot_log("[RESET CAUSE] WINDOW WATCHDOG RESET (WWDG)\r\n");
        }

        if (reset_cause & RCC_CSR_LPWRRSTF) {
            boot_log("[RESET CAUSE] LOW-POWER RESET\r\n");
        }

        snprintf(
            reset_msg,
            sizeof(reset_msg),
            "[RESET CAUSE] raw RCC->CSR = 0x%08lX\r\n",
            (unsigned long)reset_cause
        );
        boot_log(reset_msg);
    }

    boot_log("[1] System clock : 168 MHz\r\n");
    boot_log("[2] SysTick      : OK\r\n");

    uint32_t t1 = systick_get_ms();
    systick_delay_ms(50);
    uint32_t t2 = systick_get_ms();

    char buf[64];
    snprintf(
        buf,
        sizeof(buf),
        "SysTick check: t1=%lu t2=%lu (delta=%lu)\r\n",
        (unsigned long)t1,
        (unsigned long)t2,
        (unsigned long)(t2 - t1)
    );
    boot_log(buf);

    boot_log("[3] Mutex        : OK\r\n");
    boot_log("[4] GPIO         : OK\r\n");
    boot_log("[5] USART3       : OK\r\n");
    boot_log("----------------------------------------\r\n");
    boot_log("UART CONFIGURATION\r\n");
    boot_log("  USART : USART3\r\n");
    boot_log("  TX    : PB10\r\n");
    boot_log("  RX    : PB11\r\n");
    boot_log("  Baud  : 9600\r\n");
    boot_log("  Format: 8N1\r\n");
    boot_log("----------------------------------------\r\n");

    if (!board_i2c_init()) {
        boot_log("[FATAL] I2C initialization failed\r\n");
        app_fatal_error();
    }
    boot_log("[6] I2C1 initialization OK\r\n");

    if (data_logger_init(
            DATA_LOGGER_BUF_SIZE,
            data_logger_storage) != DATA_LOGGER_OK) {
        boot_log("[FATAL] data logger failed\r\n");
        app_fatal_error();
    }
    boot_log("[7] Data logger initialization OK\r\n");

    if (app_sensors_init() != APP_SENSORS_OK) {
        boot_log("[FATAL] sensor framework failed\r\n");
        app_fatal_error();
    }
    boot_log("[8] Sensor framework initialization OK\r\n");

    sensor_init_result_t sensor_init_status = sensor_init_register_all();
    if (sensor_init_status == SENSOR_INIT_OK) {
        boot_log("[8b] All sensors registered OK\r\n");
    } else {
        boot_log("[8b] WARNING: one or more sensors not detected "
                 "(check wiring) - continuing with what was found\r\n");
    }

    if (app_cli_init() != APP_CLI_OK) {
        boot_log("[FATAL] CLI initialization failed\r\n");
        app_fatal_error();
    }
    boot_log("[9] CLI initialization OK\r\n");

    if (sensor_task_init() != SENSOR_TASK_OK) {
        boot_log("[FATAL] Sensor task initialization failed\r\n");
        app_fatal_error();
    }
    boot_log("[10] Sensor task initialization OK\r\n");

    BaseType_t status;
    status = xTaskCreate(
        cli_task_entry,
        "CliTask",
        CLI_TASK_STACK_SIZE,
        NULL,
        CLI_TASK_PRIORITY,
        &g_cli_task_handle
    );

    if (status != pdPASS) {
        boot_log("[FATAL] CLI task creation failed\r\n");
        app_fatal_error();
    }
    boot_log("[11] CLI task created\r\n");

    boot_log("----------------------------------------\r\n");
    boot_log("[12] Starting FreeRTOS...\r\n");
    boot_log("----------------------------------------\r\n");

    vTaskStartScheduler();

    boot_log("[FATAL] FreeRTOS scheduler returned\r\n");
    app_fatal_error();

    return 0;
}
