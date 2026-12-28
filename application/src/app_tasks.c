#include "app.h"
#include "app_tasks.h"
#include "app_hooks.h"
#include "app_protocol.h"
#include "board.h"
#include "bsp_uart.h"
#include "bsp_i2c.h"
#include "bsp_can.h"
#include "bsp_spi.h"
#include "bsp_tim.h"
#include "bsp_log.h"
#include "bsp_compiler.h"
#include "mod_gray.h"

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "event_groups.h"

#include <string.h>

/* F407 最小移植可在工程预定义符号中设置这些宏为 0。 */
#ifndef APP_USE_I2C
#define APP_USE_I2C 1
#endif
#ifndef APP_USE_CAN
#define APP_USE_CAN 1
#endif
#ifndef APP_USE_SPI
#define APP_USE_SPI 1
#endif
#ifndef APP_USE_MOTOR
#define APP_USE_MOTOR 1
#endif
#ifndef APP_USE_ENCODER
#define APP_USE_ENCODER 1
#endif
#ifndef APP_USE_GRAY
#define APP_USE_GRAY 1
#endif

typedef struct {
    char text[160];
} app_log_msg_t;

static const board_t *s_board = NULL;
static bsp_uart_t s_debug_uart;
static bsp_uart_t s_sensor_uart;
static bsp_i2c_t s_i2c;
static bsp_can_t s_can;
static bsp_spi_t s_spi;
static bsp_tim_t s_tim;
static mod_gray_t s_gray;
static mod_motor_t s_motor;
static mod_encoder_t s_encoder;
static volatile uint8_t s_motor_ready = 0;
static uint8_t s_debug_rx_buf[128];
static uint8_t s_sensor_rx_buf[128];

static QueueHandle_t s_cmd_queue = NULL;
static QueueHandle_t s_can_queue = NULL;
static QueueHandle_t s_log_queue = NULL;
static SemaphoreHandle_t s_uart_rx_sem = NULL;
static SemaphoreHandle_t s_uart_tx_sem = NULL;
static SemaphoreHandle_t s_tim_sem = NULL;
static EventGroupHandle_t s_events = NULL;

static TaskHandle_t s_control_task_handle = NULL;
static TaskHandle_t s_comm_task_handle = NULL;
static TaskHandle_t s_logger_task_handle = NULL;
static TaskHandle_t s_display_task_handle = NULL;
static TaskHandle_t s_health_task_handle = NULL;

static app_protocol_t s_protocol;
static app_cmd_t s_last_cmd;
static volatile TickType_t s_last_control_tick = 0;
static volatile uint8_t s_fault_latched = 0;
static volatile uint8_t s_hw_started = 0;
static TickType_t s_last_debug_rx_tick = 0;
static TickType_t s_last_gray_frame_tick = 0;
static volatile uint32_t s_can_drop_count = 0;
static volatile uint32_t s_uart_overflow_count = 0;
static volatile uint32_t s_log_send_fail_count = 0;

/* 默认急停：如果电机模块已初始化，直接停止 TB6612。业务层可以强符号覆盖。 */
BSP_WEAK void app_fault_stop(void)
{
#if APP_USE_MOTOR
    if (s_motor_ready != 0u) {
        (void)mod_motor_stop(&s_motor);
    }
#endif
}

mod_motor_t *app_get_motor(void)
{
#if APP_USE_MOTOR
    return (s_motor_ready != 0u) ? &s_motor : NULL;
#else
    return NULL;
#endif
}

mod_encoder_t *app_get_encoder(void)
{
#if APP_USE_ENCODER
    return (s_encoder.inited != 0u) ? &s_encoder : NULL;
#else
    return NULL;
#endif
}

mod_gray_t *app_get_gray(void)
{
#if APP_USE_GRAY
    return (s_gray.inited != 0u) ? &s_gray : NULL;
#else
    return NULL;
#endif
}

bsp_i2c_t *app_get_i2c(void)
{
#if APP_USE_I2C
    return (s_i2c.inited != 0u) ? &s_i2c : NULL;
#else
    return NULL;
#endif
}

bsp_spi_t *app_get_spi(void)
{
#if APP_USE_SPI
    return (s_spi.inited != 0u) ? &s_spi : NULL;
#else
    return NULL;
#endif
}

/* ---- 日志后端：先入队，由 logger task 阻塞发送 ---- */
static bsp_err_t app_logger_backend(const char *buf, size_t len)
{
    app_log_msg_t msg;
    size_t copy_len;

    if (s_log_queue == NULL || buf == NULL) return BSP_ERR_NOT_INIT;

    copy_len = len;
    if (copy_len >= sizeof(msg.text)) copy_len = sizeof(msg.text) - 1u;
    memcpy(msg.text, buf, copy_len);
    msg.text[copy_len] = '\0';

    if (xQueueSend(s_log_queue, &msg, 0) != pdTRUE) {
        return BSP_ERR_BUSY;
    }
    return BSP_OK;
}

/* ---- UART RX 是 ISR 回调，只发信号量，不做协议解析 ---- */
static void app_uart_rx_callback(bsp_uart_t *uart, uint8_t byte, void *user)
{
    BaseType_t woken = pdFALSE;
    (void)uart;
    (void)byte;
    (void)user;

    if (s_uart_rx_sem != NULL) {
        (void)xSemaphoreGiveFromISR(s_uart_rx_sem, &woken);
        portYIELD_FROM_ISR(woken);
    }
}

static void app_uart_tx_callback(bsp_uart_t *uart, bsp_err_t result, void *user)
{
    BaseType_t woken = pdFALSE;
    (void)uart;
    (void)result;
    (void)user;

    if (s_uart_tx_sem != NULL) {
        (void)xSemaphoreGiveFromISR(s_uart_tx_sem, &woken);
        portYIELD_FROM_ISR(woken);
    }
}

#if APP_USE_CAN
/* ---- CAN RX 是 ISR 回调，只入队；队列满计数，不静默丢弃 ---- */
static void app_can_rx_callback(bsp_can_t *can, uint32_t std_id,
                                const uint8_t *data, uint8_t len,
                                void *user)
{
    app_can_frame_t frame;
    uint8_t i;
    BaseType_t woken = pdFALSE;

    (void)can;
    (void)user;

    frame.id = std_id;
    frame.len = (len > 8u) ? 8u : len;
    for (i = 0; i < 8u; i++) frame.data[i] = (i < frame.len) ? data[i] : 0;

    if (s_can_queue != NULL) {
        if (xQueueSendFromISR(s_can_queue, &frame, &woken) != pdTRUE) {
            s_can_drop_count++;
        }
        portYIELD_FROM_ISR(woken);
    }
}
#endif

/* ---- TIM3 周期回调：只发二值信号量，控制任务由定时器触发 ---- */
static void app_tim_callback(bsp_tim_t *tim, void *user)
{
    BaseType_t woken = pdFALSE;
    (void)tim;
    (void)user;

    if (s_tim_sem != NULL) {
        (void)xSemaphoreGiveFromISR(s_tim_sem, &woken);
        portYIELD_FROM_ISR(woken);
    }
}

/*
 * 所有中断/DMA 在调度器启动之后，由 comm 任务调用这里再开启。
 * 避免 ISR 在调度器/任务尚未就绪时调用 FreeRTOS FromISR API。
 */
static bsp_err_t app_hw_start(void)
{
    bsp_err_t ret;

    if (s_hw_started) return BSP_OK;

    ret = bsp_uart_start_it(&s_debug_uart);
    if (ret != BSP_OK) return ret;

    if (s_board->sensor_uart != NULL) {
        ret = bsp_uart_start_it(&s_sensor_uart);
        if (ret != BSP_OK) return ret;
    }

#if APP_USE_CAN
    if (s_board->can1 != NULL) {
        ret = bsp_can_start_it(&s_can);
        if (ret != BSP_OK) return ret;
    }
#endif

    if (s_board->tick_tim != NULL) {
        bsp_tim_set_callback(&s_tim, app_tim_callback, NULL);
        ret = bsp_tim_start_it(&s_tim);
        if (ret != BSP_OK) return ret;
    }

    s_hw_started = 1;
    return BSP_OK;
}

/* ---- 任务：日志发送 ---- */
static void app_logger_task(void *arg)
{
    app_log_msg_t msg;
    (void)arg;

    for (;;) {
        if (xQueueReceive(s_log_queue, &msg, pdMS_TO_TICKS(APP_LOGGER_WAIT_MS)) == pdTRUE) {
            (void)xSemaphoreTake(s_uart_tx_sem, 0);  /* 清掉可能残留的完成信号 */
            if (bsp_uart_send_it(&s_debug_uart,
                                 (const uint8_t *)msg.text,
                                 (uint32_t)strlen(msg.text)) != BSP_OK) {
                s_log_send_fail_count++;
            } else if (xSemaphoreTake(s_uart_tx_sem,
                                      pdMS_TO_TICKS(100)) != pdTRUE) {
                s_log_send_fail_count++;
                (void)bsp_uart_abort_tx(&s_debug_uart);
            }
        }
    }
}

/* ---- 任务：通信解析 / 命令分发 / 灰度串口消费 ---- */
static void app_comm_task(void *arg)
{
    uint8_t byte;
    app_cmd_t cmd;
    bsp_err_t hw_ret;
#if APP_USE_CAN
    app_can_frame_t frame;
#endif
    (void)arg;

    hw_ret = app_hw_start();
    if (hw_ret != BSP_OK) {
        (void)bsp_log_printf(BSP_LOG_ERROR, "COMM",
                             "hardware start failed: %d", (int)hw_ret);
        if (s_events != NULL) {
            s_fault_latched = 1;
            (void)xEventGroupSetBits(s_events, APP_EVENT_FAULT);
            (void)xEventGroupClearBits(s_events, APP_EVENT_RUN);
        }
    }

    for (;;) {
        (void)xSemaphoreTake(s_uart_rx_sem, pdMS_TO_TICKS(APP_COMM_WAIT_MS));

        while (bsp_uart_read(&s_debug_uart, &byte) == BSP_OK) {
            bsp_err_t ret;
            s_last_debug_rx_tick = xTaskGetTickCount();
            ret = app_protocol_feed(&s_protocol, byte, &cmd);
            if (ret == BSP_OK) {
                if (xQueueSend(s_cmd_queue, &cmd, 0) != pdTRUE) {
                    (void)bsp_log_printf(BSP_LOG_WARN, "COMM",
                                         "cmd queue full, drop cmd=%u",
                                         (unsigned)cmd.cmd);
                } else {
                    (void)xEventGroupSetBits(s_events, APP_EVENT_RUN);
                }
            } else if (ret == BSP_ERR_CRC) {
                (void)bsp_log_printf(BSP_LOG_ERROR, "COMM", "frame CRC error");
            } else if (ret == BSP_ERR_PARAM) {
                (void)bsp_log_printf(BSP_LOG_ERROR, "COMM", "frame length error");
            }
        }

        /* 只收到半帧且长时间无后续字节：丢弃，重新同步 */
        if (s_protocol.state != 0u &&
            (TickType_t)(xTaskGetTickCount() - s_last_debug_rx_tick) >
            pdMS_TO_TICKS(APP_PROTOCOL_TIMEOUT_MS)) {
            app_protocol_init(&s_protocol);
        }

#if APP_USE_GRAY
        if (s_gray.inited) {
            if (mod_gray_process(&s_gray) == BSP_OK) {
                s_last_gray_frame_tick = xTaskGetTickCount();
            }
            if (s_gray.valid != 0u &&
                (TickType_t)(xTaskGetTickCount() - s_last_gray_frame_tick) >
                pdMS_TO_TICKS(APP_GRAY_TIMEOUT_MS)) {
                mod_gray_invalidate(&s_gray);
            }
        }
#endif

        /* 串口环形缓冲溢出：显式记录并清错误，避免静默丢字节 */
        if (bsp_uart_get_last_error(&s_debug_uart) == BSP_ERR_NO_MEM) {
            s_uart_overflow_count++;
            (void)bsp_log_printf(BSP_LOG_ERROR, "COMM", "USART1 RX overflow");
            bsp_uart_clear_error(&s_debug_uart);
        }
        if (s_board->sensor_uart != NULL &&
            bsp_uart_get_last_error(&s_sensor_uart) == BSP_ERR_NO_MEM) {
            s_uart_overflow_count++;
            (void)bsp_log_printf(BSP_LOG_ERROR, "COMM", "USART2 RX overflow");
            bsp_uart_clear_error(&s_sensor_uart);
        }

#if APP_USE_CAN
        if (s_can_drop_count != 0u) {
            uint32_t drops = s_can_drop_count;
            s_can_drop_count = 0;
            (void)bsp_log_printf(BSP_LOG_ERROR, "COMM",
                                 "CAN RX queue overflow, drops=%lu",
                                 (unsigned long)drops);
        }

        while (xQueueReceive(s_can_queue, &frame, 0) == pdTRUE) {
            app_can_frame_received(&frame);
        }
#endif
    }
}

/* ---- 任务：由 TIM3 中断触发，不再依赖 vTaskDelayUntil ---- */
static void app_control_task(void *arg)
{
    (void)arg;

    for (;;) {
        if (xSemaphoreTake(s_tim_sem, portMAX_DELAY) != pdTRUE) {
            continue;
        }

        {
            EventBits_t bits = xEventGroupGetBits(s_events);
            if ((bits & APP_EVENT_FAULT) != 0u) {
                app_fault_stop();
            } else {
                app_cmd_t cmd;
                if (xQueueReceive(s_cmd_queue, &cmd, 0) == pdTRUE) {
                    s_last_cmd = cmd;
                }
                app_control_step(&s_last_cmd);
            }
        }

        s_last_control_tick = xTaskGetTickCount();
    }
}

/* ---- 任务：显示 100ms ---- */
static void app_display_task(void *arg)
{
    (void)arg;

    for (;;) {
        EventBits_t bits = xEventGroupGetBits(s_events);
        app_display_update((uint32_t)bits);
        vTaskDelay(pdMS_TO_TICKS(APP_DISPLAY_PERIOD_MS));
    }
}

/* ---- 任务：健康检查；故障时主动调用急停钩子 ---- */
static void app_health_task(void *arg)
{
    (void)arg;

    for (;;) {
        TickType_t now;

        vTaskDelay(pdMS_TO_TICKS(APP_HEALTH_PERIOD_MS));
        now = xTaskGetTickCount();

        if ((TickType_t)(now - s_last_control_tick) >
            pdMS_TO_TICKS(50u)) {
            if (!s_fault_latched) {
                s_fault_latched = 1;
                (void)xEventGroupSetBits(s_events, APP_EVENT_FAULT);
                (void)xEventGroupClearBits(s_events, APP_EVENT_RUN);
                app_fault_stop();
                (void)bsp_log_printf(BSP_LOG_ERROR, "HEALTH",
                                     "control heartbeat timeout, fault stop");
            }
        }
        /* 故障锁存：心跳恢复也不自动清除，必须由 app_clear_fault() 人工确认。 */

        if (s_log_send_fail_count != 0u) {
            uint32_t fails = s_log_send_fail_count;
            s_log_send_fail_count = 0;
            (void)bsp_log_printf(BSP_LOG_ERROR, "LOG",
                                 "UART IT send failures=%lu",
                                 (unsigned long)fails);
        }

        /* 可观测的栈高水位；低于阈值时告警，不等于自动扩容。 */
        if (s_control_task_handle != NULL &&
            uxTaskGetStackHighWaterMark(s_control_task_handle) < 32u) {
            (void)bsp_log_printf(BSP_LOG_WARN, "HEALTH",
                                 "control stack low: %u word",
                                 (unsigned)uxTaskGetStackHighWaterMark(s_control_task_handle));
        }
        if (s_comm_task_handle != NULL &&
            uxTaskGetStackHighWaterMark(s_comm_task_handle) < 32u) {
            (void)bsp_log_printf(BSP_LOG_WARN, "HEALTH",
                                 "comm stack low: %u word",
                                 (unsigned)uxTaskGetStackHighWaterMark(s_comm_task_handle));
        }
    }
}

bsp_err_t app_init(void)
{
    bsp_err_t ret;

    s_board = board_get();
    ret = board_check(s_board);
    if (ret != BSP_OK) return ret;

    s_cmd_queue = xQueueCreate(APP_CMD_QUEUE_LEN, sizeof(app_cmd_t));
#if APP_USE_CAN
    s_can_queue = xQueueCreate(APP_CAN_QUEUE_LEN, sizeof(app_can_frame_t));
#endif
    s_log_queue = xQueueCreate(APP_LOG_QUEUE_LEN, sizeof(app_log_msg_t));
    s_uart_rx_sem = xSemaphoreCreateBinary();
    s_uart_tx_sem = xSemaphoreCreateBinary();
    s_tim_sem = xSemaphoreCreateBinary();
    s_events = xEventGroupCreate();

    if (s_cmd_queue == NULL ||
#if APP_USE_CAN
        s_can_queue == NULL ||
#endif
        s_log_queue == NULL || s_uart_rx_sem == NULL ||
        s_uart_tx_sem == NULL || s_tim_sem == NULL || s_events == NULL) {
        return BSP_ERR_NO_MEM;
    }

    app_protocol_init(&s_protocol);
    memset(&s_last_cmd, 0, sizeof(s_last_cmd));

    ret = bsp_log_init(app_logger_backend);
    if (ret != BSP_OK) return ret;

    ret = bsp_uart_init(&s_debug_uart, s_board->debug_uart,
                        s_debug_rx_buf, sizeof(s_debug_rx_buf));
    if (ret != BSP_OK) return ret;

    bsp_uart_set_rx_callback(&s_debug_uart, app_uart_rx_callback, NULL);
    bsp_uart_set_tx_callback(&s_debug_uart, app_uart_tx_callback, NULL);

    if (s_board->sensor_uart != NULL) {
        ret = bsp_uart_init(&s_sensor_uart, s_board->sensor_uart,
                            s_sensor_rx_buf, sizeof(s_sensor_rx_buf));
        if (ret != BSP_OK) return ret;
#if APP_USE_GRAY
        ret = mod_gray_init(&s_gray, &s_sensor_uart);
        if (ret != BSP_OK) return ret;
#endif
    }

#if APP_USE_I2C
    if (s_board->i2c_oled != NULL) {
        ret = bsp_i2c_init(&s_i2c, s_board->i2c_oled);
        if (ret != BSP_OK) return ret;
    }
#else
    (void)s_i2c;
#endif

#if APP_USE_CAN
    if (s_board->can1 != NULL) {
        ret = bsp_can_init(&s_can, s_board->can1, 0u, 0u);
        if (ret != BSP_OK) return ret;
        bsp_can_set_rx_callback(&s_can, app_can_rx_callback, NULL);
    }
#else
    (void)s_can;
#endif

#if APP_USE_SPI
    if (s_board->spi1 != NULL) {
        ret = bsp_spi_init(&s_spi, s_board->spi1);
        if (ret != BSP_OK) return ret;
    }
#else
    (void)s_spi;
#endif

    if (s_board->tick_tim != NULL) {
        ret = bsp_tim_init(&s_tim, s_board->tick_tim);
        if (ret != BSP_OK) return ret;
    } else {
        return BSP_ERR_NOT_INIT;
    }

    /* 初始化电机/编码器模块：App 侧持有设备对象，业务钩子可通过 app_get_* 使用。 */
#if APP_USE_MOTOR
    if (s_board->pwm_tim != NULL && s_board->motor_port != NULL) {
        bsp_pwm_t pwm_a;
        bsp_pwm_t pwm_b;
        mod_motor_t cfg;

        ret = bsp_pwm_init(&pwm_a, s_board->pwm_tim,
                           s_board->pwm_channel_a, 1000u);
        if (ret != BSP_OK) return ret;
        ret = bsp_pwm_init(&pwm_b, s_board->pwm_tim,
                           s_board->pwm_channel_b, 1000u);
        if (ret != BSP_OK) return ret;

        cfg.pwm_a = pwm_a;
        cfg.pwm_b = pwm_b;
        cfg.ain1.port = s_board->motor_port;
        cfg.ain1.pin = s_board->motor_ain1;
        cfg.ain2.port = s_board->motor_port;
        cfg.ain2.pin = s_board->motor_ain2;
        cfg.bin1.port = s_board->motor_port;
        cfg.bin1.pin = s_board->motor_bin1;
        cfg.bin2.port = s_board->motor_port;
        cfg.bin2.pin = s_board->motor_bin2;
        cfg.stby.port = s_board->motor_port;
        cfg.stby.pin = s_board->motor_stby;
        cfg.inited = 0;

        ret = mod_motor_init(&s_motor, &cfg);
        if (ret != BSP_OK) return ret;
        s_motor_ready = 1;
    }
#endif

#if APP_USE_ENCODER
    if (s_board->encoder_tim != NULL) {
        ret = mod_encoder_init(&s_encoder, s_board->encoder_tim,
                               APP_ENCODER_CPR);
        if (ret != BSP_OK) return ret;
    }
#endif

    (void)bsp_log_printf(BSP_LOG_INFO, "APP", "init done");
    return BSP_OK;
}

bsp_err_t app_create_tasks(void)
{
    const bsp_err_t no_task = BSP_ERR_NO_MEM;

    if (xTaskCreate(app_control_task, "control",
                    APP_TASK_CONTROL_STACK, NULL,
                    APP_TASK_CONTROL_PRIO,
                    &s_control_task_handle) != pdPASS) {
        return no_task;
    }
    if (xTaskCreate(app_comm_task, "comm",
                    APP_TASK_COMM_STACK, NULL,
                    APP_TASK_COMM_PRIO,
                    &s_comm_task_handle) != pdPASS) {
        return no_task;
    }
    if (xTaskCreate(app_logger_task, "logger",
                    APP_TASK_LOGGER_STACK, NULL,
                    APP_TASK_LOGGER_PRIO,
                    &s_logger_task_handle) != pdPASS) {
        return no_task;
    }
    if (xTaskCreate(app_display_task, "display",
                    APP_TASK_DISPLAY_STACK, NULL,
                    APP_TASK_DISPLAY_PRIO,
                    &s_display_task_handle) != pdPASS) {
        return no_task;
    }
    if (xTaskCreate(app_health_task, "health",
                    APP_TASK_HEALTH_STACK, NULL,
                    APP_TASK_HEALTH_PRIO,
                    &s_health_task_handle) != pdPASS) {
        return no_task;
    }
    return BSP_OK;
}

void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    (void)xTask;
    (void)pcTaskName;
    taskDISABLE_INTERRUPTS();
    for (;;) {
    }
}

bsp_err_t app_clear_fault(void)
{
    if (s_events == NULL) return BSP_ERR_NOT_INIT;

    s_fault_latched = 0;
    (void)xEventGroupClearBits(s_events, APP_EVENT_FAULT);
    return BSP_OK;
}

void app_start_scheduler(void)
{
    vTaskStartScheduler();

    /* 正常不会执行到这里；如果内存不足，调度器启动失败。 */
    for (;;) {
    }
}
