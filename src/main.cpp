#include <stdio.h>
#include "pico/stdlib.h"
#include "pico/time.h"
#include "FreeRTOS.h"
#include "task.h"

#include "EventLogger.h"
#include "LogEvent.h"
#include "led25.h"
#include "freertos_hooks.h"

/* === タスク優先度(数値が大きいほうが優先度大) === */
#define TASK_PRIORITY_LOGGER 4
#define TASK_PRIORITY_PRODUCE 3
#define TASK_PRIORITY_STATS 2
#define TASK_PRIORITY_HEARTBEAT 1
/* === EVENT LOGGER QUEUEサイズ === */
//#define EVENT_LOGGER_QUEUE_SIZE 16
#define EVENT_LOGGER_QUEUE_SIZE 32
/* === TASK STACK SIZE === */
#define TASK_STACK_SIZE_LOGGER 1024
#define TASK_STACK_SIZE_PRODUCE 512
#define TASK_STACK_SIZE_HEARTBEAT 256
/* === TASKの遅延時間定義 === */
//#define PRODUCER_DELAY 1       // ms
#define PRODUCER_DELAY 5       // ms
#define HEART_B_DELAY  29       // ms

#define UART_BAUDRATE_115200 115200
#define UART_BAUDRATE_460800 460800
#define UART_BAUDRATE_921600 921600

#define LED_PERIOD  500        // ms
/* ================================================================================================== */
static UartDma g_uart_dma(uart0, UART_BAUDRATE_460800, 0, 1, 8192, 4096);
static EventLogger g_logger(g_uart_dma);
/* ================================================================================================== */
/* --- USBシリアル出力 --- */
#define DISPLAY_USB_SERIAL_ON   (0)
static void producer_task(void* pvParameters){
    (void)pvParameters;
    uint32_t counter = 0;
    uint32_t let_cnt = 0;
    led_init();
    led_sw(); 
    while(true){
		for(int i=0; i<5; i++){
			g_logger.logf(LogLevel::INFO, "Hello!! counter=%lu", static_cast<unsigned long>(counter));
            counter++;
            if((counter %500) == 0){
                g_logger.send_stats();
            }
		}
        if(let_cnt++ >= LED_PERIOD/PRODUCER_DELAY){
            led_sw();
            let_cnt = 0;
        }
        
        vTaskDelay(pdMS_TO_TICKS(PRODUCER_DELAY));
    }
}

static void heartbeat_task(void* pvParameters){
	(void)pvParameters;
	const uint8_t mark={0xAA};
	while(true){
		g_logger.log(LogLevel::INFO, EventId::HEARTBEAT, &mark, sizeof(mark));
        vTaskDelay(pdMS_TO_TICKS(HEART_B_DELAY));
	}
}
void init_logger(){
    printf("\nPico Event Logger start: ");
    if(!g_logger.init(EVENT_LOGGER_QUEUE_SIZE)){
        printf("logger init failed\n");
        while(true) tight_loop_contents();
    }
    g_uart_dma.init();
}
int main(){
    stdio_init_all();
    sleep_ms(2000);
    init_logger();
    uint8_t start_data[] = {0x55};
    /* SYSTEM_STARTというイベントをログとしてキューに送る。 */
    g_logger.log(LogLevel::INFO, EventId::SYSTEM_START, start_data, sizeof(start_data));
    g_logger.logf(LogLevel::INFO, "System boot!");
    xTaskCreate(EventLogger::taskEntry, "logger", TASK_STACK_SIZE_LOGGER, &g_logger, TASK_PRIORITY_LOGGER, nullptr);
    xTaskCreate(producer_task, "producer", TASK_STACK_SIZE_PRODUCE, nullptr, TASK_PRIORITY_PRODUCE, nullptr);
	xTaskCreate(heartbeat_task, "heartbeat", TASK_STACK_SIZE_HEARTBEAT, nullptr, TASK_PRIORITY_HEARTBEAT, nullptr);
	vTaskStartScheduler();
    while(true) tight_loop_contents();
}
