---

# Pico Event Logger (UART DMA + FreeRTOS)

## ■ 概要

Raspberry Pi Pico（RP2040）上で動作する、
**UART + DMA + FreeRTOS を用いた高性能ログシステム**です。

UARTのFIFOをDMAで連続取得し、FreeRTOSのタスクで処理することで、

* 高スループット
* 低CPU負荷
* 安定した長時間動作

を実現しています。

---

## ■ 特徴

* UART RX に DMA を使用（ポーリング不要）
* FreeRTOS の Task Notification による低遅延処理
* バイナリログ + テキストログのハイブリッド構成
* CRC / SEQ による通信品質チェック
* 長時間連続運転対応（実測済）

---

## ■ システム構成

```
UART RX FIFO
    ↓
DMA（DREQトリガ）
    ↓
メモリバッファ
    ↓
DMA IRQ
    ↓
vTaskNotifyGiveFromISR()
    ↓
uart_rx_task（FreeRTOS）
    ↓
ログ処理
```

---

## ■ ログ種別

### ① TEXT_LOG（文字列ログ）

```
Hello!! counter=XXXX
```

* 可読性重視
* デバッグ用途

---

### ② HEARTBEAT

```
data=aa
```

* システム生存確認
* 一定周期で送信

---

### ③ LOGGER_STATS（バイナリ）

内部構造：

```cpp
struct LoggerStatsPayloadV1 {
    uint32_t version;
    uint32_t reserved1;
    uint32_t reserved2;
    uint32_t enqueue_ok_count;
    uint32_t enqueue_drop_count;
    uint32_t uart_tx_count;
    uint32_t uart_tx_bytes;
    uint32_t high_water_mark;
};
```

送信方法：

```cpp
log(LogLevel::INFO, EventId::LOGGER_STATS,
    reinterpret_cast<const uint8_t*>(&stats),
    sizeof(stats));
```

※ PC側でデコードして可視化

---

## ■ 通信品質チェック

PC側で以下を検証：

* CRCチェック
* SEQ連続性チェック
* gap / late / dup 検出

### 実測例

```
ok=4351369
crc_ng=523
gap=2685
late=0
dup=0
rate=1024 frame/s
```

→ 長時間安定動作確認済

---

## ■ 使用技術

* Raspberry Pi Pico（RP2040）
* FreeRTOS
* UART
* DMA（DREQ駆動）
* CRC32

---

## ■ 重要ポイント

### ● DREQとは

DMA転送のトリガ信号

* UART RX FIFO にデータが入る
* → DREQ が発生
* → DMA が自動転送

👉 CPU介入なしでデータ取得可能

---

### ● DMA設定

```cpp
channel_config_set_transfer_data_size(&cfg, DMA_SIZE_8);
channel_config_set_read_increment(&cfg, false);
channel_config_set_write_increment(&cfg, true);
channel_config_set_dreq(&cfg, uart_get_dreq(uart, false));
```

---

### ● FreeRTOS連携

```cpp
vTaskNotifyGiveFromISR(task_handle, &higher_priority_task_woken);
```

```cpp
ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
```

👉 IRQ → Task の最短経路

---

## ■ 設計のポイント

* ISRでは処理しない（通知だけ）
* Taskで処理（安定性向上）
* 統計情報はcritical sectionで取得
* バイナリとテキストを用途で使い分け

---

* EventIdの共通定義（PC側共有）
* バイナリログファイル保存
* 可視化ツール強化
* ログ圧縮
* フィルタ機能

---

## ■ まとめ

本システムは、

* 高速
* 安定
* 拡張性あり

な **組込み向け実用ログ基盤** です。

まずは v1 として完成しています。
