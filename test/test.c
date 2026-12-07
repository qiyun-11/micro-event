/*
 * 三个虚拟传感器各发一条读数，队列清空后每秒输出 IDLE。按 Ctrl+C 结束。
 * 在项目根目录用 PowerShell 编译：
 * gcc -std=c11 -Wall -Wextra -Werror -I. -Icore -Iinclude -Iport/cortex_m3 `
 *   -DFRAMEWORK_PORT_H '-DPort_enter_critical()=0u' '-DPort_exit_critical(saved)=((void)(saved))' `
 *   test_v0.1/test.c core/framework.c core/queue.c core/subscriber.c core/dispatcher.c include/queue_ringbuf.c -o test_v0.1.exe
 * 单线程测试将临界区操作替换为空操作，跳过 STM32 Port 的实现。
 */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "framework.h"
#include "queue.h"

/* 这三个业务事件编号仅用于本测试。 */
static const eventType_t temperature_event = (eventType_t)64;
static const eventType_t humidity_event = (eventType_t)65;
static const eventType_t light_event = (eventType_t)66;

static void temperature_task(const event_t *evt, void *context)
{
    const char *name = context;
    const float *celsius = evt->priv;
    printf("%s: %.1f C\n", name, *celsius);
}

static void humidity_task(const event_t *evt, void *context)
{
    const char *name = context;
    const int *percent = evt->priv;
    printf("%s: %d %%\n", name, *percent);
}

static void light_task(const event_t *evt, void *context)
{
    const char *name = context;
    const int *lux = evt->priv;
    printf("%s: %d lux\n", name, *lux);
}

static void idle(void)
{
    printf("IDLE\n");
    sleep(1);  /* 仅用于限制控制台输出速度。 */
}

static void checked(event_t result, const char *operation)
{
    if (result.event_type != EVT_OK) {
        fprintf(stderr, "%s failed (event_type=%d)\n", operation, (int)result.event_type);
        exit(EXIT_FAILURE);
    }
}

static void publish_virtual_readings(void)
{
    /* 队列复制载荷指针，读数在分发时仍须有效。 */
    static float celsius = 23.5f;
    static int percent = 58;
    static int lux = 720;

    checked(Event_publish(temperature_event, &celsius), "publish temperature");
    checked(Event_publish(humidity_event, &percent), "publish humidity");
    checked(Event_publish(light_event, &lux), "publish light");
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    Framework_init();

    checked(Subscriber_publish(temperature_event, temperature_task, "Temperature"),
            "subscribe temperature");
    checked(Subscriber_publish(humidity_event, humidity_task, "Humidity"),
            "subscribe humidity");
    checked(Subscriber_publish(light_event, light_task, "Light"),
            "subscribe light");
    checked(Queue_idle_add(idle), "register idle");

    publish_virtual_readings();
    Framework_loop();
    return 0;
}
