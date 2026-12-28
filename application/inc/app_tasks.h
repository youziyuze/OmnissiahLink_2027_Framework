#ifndef APP_TASKS_H
#define APP_TASKS_H

/* 任务周期（ms） */
#define APP_CONTROL_PERIOD_MS     1u
#define APP_COMM_WAIT_MS          5u
#define APP_LOGGER_WAIT_MS        10u
#define APP_DISPLAY_PERIOD_MS     100u
#define APP_HEALTH_PERIOD_MS      500u
#define APP_ENCODER_CPR           3432u   /* 4倍频后的每转计数，需按实际电机校准 */
#define APP_PROTOCOL_TIMEOUT_MS   50u     /* 半帧超过该时间就丢弃重同步 */
#define APP_GRAY_TIMEOUT_MS       200u    /* 超过该时间没有新灰度帧则 valid=0 */

/* 队列长度 */
#define APP_CMD_QUEUE_LEN         4u
#define APP_CAN_QUEUE_LEN         8u
#define APP_LOG_QUEUE_LEN         8u

/* FreeRTOS 栈大小单位是 word（Cortex-M 上 1 word = 4 byte） */
#define APP_TASK_CONTROL_STACK    256u
#define APP_TASK_COMM_STACK       256u
#define APP_TASK_LOGGER_STACK     192u
#define APP_TASK_DISPLAY_STACK    160u
#define APP_TASK_HEALTH_STACK     128u

/* 任务优先级：数值越大优先级越高；Idle 为 0 */
#define APP_TASK_CONTROL_PRIO     6u
#define APP_TASK_COMM_PRIO        5u
#define APP_TASK_LOGGER_PRIO      3u
#define APP_TASK_DISPLAY_PRIO     2u
#define APP_TASK_HEALTH_PRIO      1u

#endif
