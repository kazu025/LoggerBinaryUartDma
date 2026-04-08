#ifndef LOG_EVENT_H
#define LOG_EVENT_H
/* ---------------*/
#include <stdint.h>
#include "EventId.h"
#define LOG_DATA_MAX 64
enum class LogLevel : uint8_t {
    INFO = 0,
    WARN,
    ERROR
};

#pragma pack(push, 1)
struct LogEvent{
	uint32_t seq;				// シーケンス番号
    uint32_t timestamp_us;		// time_us_32()の値
    LogLevel level;				// ログレベル
    EventId event_id;			// イベントID
    uint8_t length;			// data[]の有効バイト数
    uint8_t data[LOG_DATA_MAX];	// 固定長ペイロード
};
#pragma pack(pop)

const char * toString(LogLevel level);
const char * toString(EventId event_id);

#pragma pack(push, 1)
struct LoggerStatsPayloadV1 {
    uint8_t version;
    uint8_t reserved1;
    uint16_t reserved2;
    uint32_t enqueue_ok_count;
    uint32_t enqueue_drop_count;
    uint32_t uart_tx_count;
    uint32_t uart_tx_bytes;
    uint32_t high_water_mark;
};
#pragma pack(pop)
#endif //LOG_EVENT_H