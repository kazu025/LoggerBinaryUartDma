--

# 📄 README

````md
# Pico Event Logger (FreeRTOS + UART DMA + Binary Viewer)

RP2040 / Raspberry Pi Pico 上で動作する高性能イベントロガーです。  
FreeRTOS + UART DMA を使い、ログをバイナリフレームとして高速・安定に送信します。

PC側では Python viewer によりリアルタイム解析・統計監視が可能です。

---

## 🚀 特長

- FreeRTOSベースの非同期ログ処理
- Queue + logger task による負荷分離
- UART DMA による高速送信
- CRC32 によるデータ整合性チェック
- sequence による欠落検出
- バイナリ統計イベント（LOGGER_STATS）
- Python viewer + CSV + グラフ対応

---

## 🧠 システム構成

```text
producer / heartbeat task
        ↓
   EventLogger::log()
        ↓
      Queue
        ↓
    logger task
        ↓
   build_frame()
        ↓
 UART DMA
        ↓
     PC viewer
````

---

## 📦 フレーム仕様

```text
[magic 2B]
[seq 4B]
[event_id 2B]
[level 1B]
[length 1B]
[timestamp_us 4B]
[payload N B]
[crc32 4B]
```

### CRC対象

```
[seq][event_id][level][length][timestamp_us][payload]
```

---

## 📊 LOGGER_STATS（重要）

EventLogger の内部状態をバイナリで送信します。

### event_id

```
210
```

### payload構造

```cpp
#pragma pack(push, 1)
struct LoggerStatsPayloadV1 {
    uint8_t  version;
    uint8_t  reserved1;
    uint16_t reserved2;
    uint32_t enqueue_ok_count;
    uint32_t enqueue_drop_count;
    uint32_t uart_tx_count;
    uint32_t uart_tx_bytes;
    uint32_t high_water_mark;
};
#pragma pack(pop)
```

---

## 📈 指標の意味

| 項目        | 意味         |
| --------- | ---------- |
| ok        | Queue投入成功数 |
| drop      | ログ欠落数      |
| tx_frames | 送信フレーム数    |
| tx_bytes  | 送信バイト数     |
| hwm       | Queue最大使用量 |

---

## 🔍 high_water_mark

Queueの最大使用量

| 値          | 意味   |
| ---------- | ---- |
| 小さい        | 余裕あり |
| Queueサイズ付近 | 詰まり  |
| Queueサイズ一致 | 限界   |

---

## 🖥 viewer 使用方法

### リアルタイム表示

```bash
python logger_viewer.py --port /dev/ttyUSB0 --baud 460800
```

### 軽量モード（推奨）

```bash
python logger_viewer.py --port /dev/ttyUSB0 --baud 460800 --quiet
```

### CSV保存

```bash
python logger_viewer.py --port /dev/ttyUSB0 --baud 460800 --quiet --csv log.csv
```

---

## 📊 グラフ化

```bash
python plot_logger_viewer.py
```

---

## 🧪 動作確認結果

### 条件

* baudrate: **460800**
* Queue: **32**
* producer delay: **5ms**
* ログ: 10件/周期

### 結果

* crc_ng = 0
* gap = 0
* drop = 0
* hwm = 2
* 長時間安定動作

---

## ⚠️ 921600bpsについて

* Pico側は正常動作
* ただしPC側受信環境に依存しやすい
* viewer負荷やUSB-UARTによりCRC_NGが発生する場合あり

👉 現在の安定動作条件は **460800bps**

---

## 🧩 設計ポイント

### 1. Queueで分離

ログ生成と送信を分離しリアルタイム性確保

### 2. DMA送信

CPU負荷を最小化

### 3. CRC + seq

通信品質を可視化

### 4. 統計バイナリ化

機械可読な監視

---

## 📁 ディレクトリ構成

```
src/
include/
viewer/
FreeRTOS-Kernel/
```

---

## 🛠 必要環境

* Raspberry Pi Pico
* FreeRTOS
* Python 3
* pyserial
* pandas
* matplotlib

---

## 🔮 今後の改善

* LOGGER_STATS のリアルタイムグラフ
* Queueサイズ最適化
* 高速通信の安定化
* viewer軽量化

---

## ✨ このプロジェクトについて

本プロジェクトは単なるログ出力ではなく、

👉 **「観測できるログシステム」**

を目的としています。

* 欠落検出
* 負荷評価
* ボトルネック可視化

を可能にする設計です。

````