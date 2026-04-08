#ifndef EVENT_LOGGER_H
#define EVENT_LOGGER_H
/* --------------------- */
#include <stdint.h>
#include <stddef.h>
#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"
#include "LogEvent.h"
#include "UartDma.h"
#include "hardware/uart.h"

class EventLogger{
public:
    static constexpr uint8_t MAGIC0 = 0xA5;
    static constexpr uint8_t MAGIC1 = 0x5A;
    static constexpr size_t MAX_PAYLOAD_SIZE = LOG_DATA_MAX;
    // magic(2) + seq(4) + event_id(2) + level(1) + length(1) + timestamp(4) + CRC(4)
    static constexpr size_t FRAME_OVERHEAD = 2 + 4 + 2 + 1 + 1 + 4 + 4;
    static constexpr size_t MAX_FRAME_SIZE = MAX_PAYLOAD_SIZE + FRAME_OVERHEAD;

    explicit EventLogger(UartDma& uart_dma);
    bool init(size_t queue_length);

    /* 高速イベント、バイナリデータ */
    bool log(LogLevel level, EventId event_id, const void* payload, uint16_t length);
    bool logFromISR(LogLevel level, EventId event_id, const void* payload, uint16_t len, BaseType_t* higher_woken);
    /* 状態遷移、デバッグメッセージ */
    bool logf(LogLevel level, const char * fmt, ...);
    bool receive(LogEvent& out, TickType_t timeout);
    uint32_t getSequence() const;
    uint32_t getDropCount() const;
    uint32_t getTxByteDropCount() const;
    void send_stats();

    static void taskEntry(void* arg);
    void taskLoop(void);
private:
    bool makeEvent(LogEvent& event, LogLevel level, EventId event_id, const void* data, uint16_t len);
    bool makeEventFromISR(LogEvent& event, LogLevel level, EventId event_id, const void* data, uint16_t len);
    void incrementDropCount();
    void incrementDropCountFromISR();
 
	/* 連番取得関数 */
	uint32_t nextSeq();
	uint32_t nextSeqFromISR();
    /* ログ送信関数 */
    void sendBinary(const LogEvent& event);

    uint32_t calc_crc32(uint32_t seq, uint16_t event_id, uint8_t level, uint8_t length, uint32_t timestamp_us, const uint8_t* payload) const;
    bool build_frame(uint8_t* out_frame, uint16_t& out_len, LogLevel level, EventId event_id, const uint8_t* payload, uint8_t length, uint32_t timestamp_us, uint32_t seq);
    bool send_frame(const uint8_t* frame, uint16_t frame_len);
private:
    QueueHandle_t queue_;
	volatile uint32_t seq_;
    volatile uint32_t drop_count_;
    UartDma &uart_dma_;

    //統計量
    volatile uint32_t enqueue_ok_count_;
    volatile uint32_t uart_tx_count_;
    volatile uint32_t uart_tx_bytes_;
    volatile uint32_t high_water_mark_;
};
/* --------------------- */
#endif// EVENT_LOGGER_H