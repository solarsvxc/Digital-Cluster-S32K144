# Thiết Kế Firmware FreeRTOS cho S32K144 — Digital Instrument Cluster (CAN Classic)

- **Ngày lập:** 2026-12-06
- **MCU mục tiêu:** NXP S32K144 (Cortex-M4F @ 80 MHz, 512 KB Flash, 64 KB SRAM) trên board **S32K144EVB-Q100**
- **Môi trường & SDK:** S32 Design Studio (S32DS) 3.5 / 3.6, **NXP S32K1 RTD 2.0.0+** (tầng Low-Level IP `_Ip`, non-AUTOSAR), **FreeRTOS 10.5.1** + **OSIF** (`OsIf` cấu hình dùng FreeRTOS)
- **Giao tiếp Cluster:** **CAN Classic 2.0A** (Standard 11-bit ID, **500 kbps**) qua `FlexCAN0` + transceiver `UJA1169` (`J13 CANH/CANL`) kết nối với module **MCP2515** bên Digital Cluster (không dùng UART JSON).

---

## 1. Phạm Vi & Ràng Buộc Hệ Thống

### 1.1 Mục tiêu
Xây dựng kiến trúc firmware đa nhiệm thời gian thực trên FreeRTOS cho S32K144 để:
1. Thu thập đồng thời **15 tín hiệu xe** (cấu hình phần cứng Hybrid: 4 biến trở thật trên `ADC0`, 6 công tắc gắn ngoài + 2 nút nhấn trên EVB, còn áp suất 4 lốp TPMS & điện áp ắc quy giữ mặc định ổn định và cho phép ghi đè qua CAN RX để kiểm thử).
2. Truyền dữ liệu telemetry theo chuẩn **CAN Classic 500 kbps** sang Digital Cluster (MCP2515).
3. Nhận lệnh điều khiển ngược từ Digital Cluster qua CAN RX (`ACK` cảnh báo, đổi chu kỳ gửi `RATE`, ghi đè giá trị kiểm thử `SET_SIM`, kiểm tra kết nối `PING`).
4. Tự đánh giá **nhóm lỗi P1 khẩn cấp cục bộ** trên MCU để kích hoạt còi buzzer & LED đỏ ngay cả khi Digital Cluster mất kết nối hoặc bị treo, kèm hỗ trợ ACK từ nút cứng hoặc CAN RX.
5. Giám sát toàn bộ task nghiệp vụ bằng **Watchdog phần cứng (`Wdog_Ip`)** và hiển thị trạng thái vận hành qua LED RGB trên board.

### 1.2 Tách biệt với driver bare-metal cũ
Project S32DS mới sử dụng hoàn toàn bộ driver RTD `_Ip` sinh ra từ **S32 Configuration Tools** (Pins, Clocks, Peripherals). Không ghép chung các file bare-metal cũ trong `S32K144-Board-Learning-Material/` (`driver_gpio.c`, `driver_usart.c`, `driver_clock.c`) để tránh xung đột thanh ghi và bảng vector ngắt.

---

## 2. Cấu Hình Phần Cứng & Sơ Đồ Chân (S32K144EVB-Q100)

### 2.1 Chân cần tránh (Reserved trên EVB)
- **Debug SWD / JTAG:** `PTA4` (`SWD_DIO`), `PTC4` (`SWD_CLK`), `PTC5` (`JTAG_TDI`), `PTA10` (`JTAG_TDO / SWO`).
- **SBC UJA1169 (`LPSPI1`):** `PTB14`, `PTB15`, `PTB16`, `PTB17`.

### 2.2 Bảng phân bổ chân ngoại vi

| Nhóm | Tín hiệu | Chân MCU (Header EVB) | Cấu hình RTD (`Port_Ci_Port_Ip` / IP) | Ghi chú phần cứng |
| :--- | :--- | :--- | :--- | :--- |
| **CAN0 (`FlexCAN0`)** | `CAN0_RX` | `PTE4` (SBC nội) | ALT5 (`CAN0_RX`) | Nối sẵn transceiver UJA1169 → `J13 CANH/CANL` |
| | `CAN0_TX` | `PTE5` (SBC nội) | ALT5 (`CAN0_TX`) | Nối sẵn transceiver UJA1169 → `J13 CANH/CANL` |
| **Analog (`ADC0`)** | `speed_sim` (0–240.0 km/h) | `PTC14` (`ADC0_SE12`) | Analog (`MUX=0`) | Biến trở RV1 tích hợp sẵn trên EVB |
| | `rpm_sim` (0–8000 RPM) | `PTB0` (`J4-05`, `ADC0_SE4`) | Analog (`MUX=0`) | Biến trở ngoài #1 (0–3.3V / 5V theo VREF) |
| | `coolant_temp_sim` (50–130°C) | `PTB1` (`J4-07`, `ADC0_SE5`) | Analog (`MUX=0`) | Biến trở ngoài #2 |
| | `fuel_sim` (0–100%) | `PTA6` (`J4-09`, `ADC0_SE2`) | Analog (`MUX=0`) | Biến trở ngoài #3 |
| **Digital Input** | `BTN_GEAR_NEXT` (`P→R→N→D`) | `PTC12` (SW2 trên EVB) | GPIO Input | Active-high (mạch pull-down sẵn trên EVB) |
| | `BTN_ALERT_ACK` (ACK còi) | `PTC13` (SW3 trên EVB) | GPIO Input | Active-high (mạch pull-down sẵn trên EVB) |
| | `turn_left` | `PTB8` (`J1-05`) | GPIO Input, Pull-up nội | Active-low (công tắc gạt xuống `GND`) |
| | `turn_right` | `PTB9` (`J1-07`) | GPIO Input, Pull-up nội | Active-low (công tắc gạt xuống `GND`) |
| | `hazard_light` | `PTB10` (`J1-09`) | GPIO Input, Pull-up nội | Active-low (công tắc gạt xuống `GND`) |
| | `parking_brake` (EPB) | `PTB11` (`J1-11`) | GPIO Input, Pull-up nội | Active-low (công tắc gạt xuống `GND`) |
| | `seat_belt_alert` | `PTD5` (`J1-12`) | GPIO Input, Pull-up nội | Active-low (`GND` = chưa thắt dây an toàn) |
| | `door_alert` | `PTD3` (`J1-14`) | GPIO Input, Pull-up nội | Active-low (`GND` = mở cửa) |
| **Digital Output** | LED Blue (CAN Status) | `PTD0` (EVB RGB) | GPIO Output | Active-low (`0` = sáng), sở hữu bởi `StatusLedTask` |
| | LED Red (Alert P1 / Fault) | `PTD15` (EVB RGB) | GPIO Output | Active-low (`0` = sáng), sở hữu bởi `AlertTask` |
| | LED Green (Heartbeat) | `PTD16` (EVB RGB) | GPIO Output | Active-low (`0` = sáng), sở hữu bởi `StatusLedTask` |
| | `BUZZER_OUT` (Còi P1) | `PTE0` (`J3-06`) | GPIO Output | Active-high (`1` = kêu), sở hữu bởi `AlertTask` |

> **Ràng buộc phần cứng CAN bắt buộc:**
> 1. Cấp **nguồn 12V DC ngoài** cho S32K144EVB (jumper `J107` vị trí mặc định) để SBC UJA1169 vào *Forced Normal Mode*; nếu chỉ cấp nguồn USB 5V, tầng vật lý CANH/CANL sẽ không hoạt động.
> 2. Mắc **2 điện trở đầu cuối `120 Ω`** ở hai đầu đường dây CAN (`J13` và module `MCP2515`).

---

## 3. Kiến Trúc Clock, RTD Drivers & Hệ Điều Hành

### 3.1 Cấu hình Clock (`Clock_Ip`)
- Nguồn thạch anh ngoài **SOSC = 8 MHz**.
- **SPLL = 160 MHz**, chia đôi ra `CORE_CLK` / `SYS_CLK` = **80 MHz**, `BUS_CLK` = **40 MHz**.
- **`FlexCAN0` PE Clock:** chọn `SOSCDIV2_CLK = 8 MHz` (hoặc `SYS_CLK = 80 MHz` chia nguyên) để đạt đúng **500 kbps** với sai số `0.00%` (16 TQ/bit, Sample Point `81.25%` hoặc `87.5%`), khớp hoàn toàn với module MCP2515 (thạch anh 8 MHz hoặc 16 MHz).
- **`ADC0` Clock:** `FIRCDIV2_CLK` hoặc `SOSCDIV2_CLK` = 8 MHz, chế độ 12-bit (`0..4095`).
- **`WDOG` Clock:** `LPO_CLK` = 128 kHz.

### 3.2 Các RTD `_Ip` Drivers sử dụng
- `Clock_Ip` — khởi tạo cây xung hệ thống.
- `IntCtrl_Ip` — cấu hình bảng vector và mức ưu tiên NVIC.
- `Port_Ci_Port_Ip` & `Gpio_Dio_Ip` — cấu hình chân, pull-up nội, đọc/ghi GPIO.
- `Adc_Ip` — đọc tuần tự 4 kênh `ADC0` kích hoạt bằng phần mềm kèm ngắt hoàn tất chuyển đổi.
- `FlexCAN_Ip` — khởi tạo `INST_FLEXCAN_0`, 3 TX Mailbox (`MB0..MB2`) và 1 RX Mailbox (`MB3`) chế độ ngắt (`isPolling = FALSE`), bật Auto Bus-Off Recovery (`BOFFREC = 0`).
- `Wdog_Ip` — watchdog timeout `2000 ms`, tắt tự động khi CPU dừng ở Debug Halt (`opMode.debug = false`).
- `OsIf` — chọn OS backend là FreeRTOS.

---

## 4. Thiết Kế Các Task FreeRTOS & Cơ Chế Đồng Bộ

### 4.1 Thông số Kernel (`FreeRTOSConfig.h`)
- `configCPU_CLOCK_HZ`: `80000000UL`
- `configTICK_RATE_HZ`: `1000` (1 tick = `1 ms`)
- `configMAX_PRIORITIES`: `7` (dùng mức `1..5`, `Idle = 0`)
- `configUSE_PREEMPTION`: `1`
- `configUSE_MUTEXES`: `1`
- `configUSE_TIMERS`: `0` (không dùng Software Timer Daemon để tiết kiệm RAM & stack)
- `configTOTAL_HEAP_SIZE`: `12288` (12 KB dùng `heap_4.c`, đặt gọn trong vùng SRAM `m_data` 32 KB)
- `configCHECK_FOR_STACK_OVERFLOW`: `2`
- `configUSE_MALLOC_FAILED_HOOK`: `1`
- `configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY`: `5` (S32K144 dùng 4 bit ưu tiên `0..15`)
- Ánh xạ vector chuẩn CMSIS trong `FreeRTOSConfig.h`:
  `vPortSVCHandler -> SVC_Handler`, `xPortPendSVHandler -> PendSV_Handler`, `xPortSysTickHandler -> SysTick_Handler`.

### 4.2 Bảng Task

| Task | Priority | Chu kỳ / Kích hoạt | Stack (words / bytes) | Nhiệm vụ chính | Bit WDOG |
| :--- | :---: | :--- | :---: | :--- | :---: |
| `SupervisorTask` | `5` | `500 ms` (`vTaskDelayUntil`) | `160` / `640 B` | Kiểm tra 6 bit heartbeat trong `g_wdogEvents` (cho phép trễ tối đa 2 chu kỳ = `1500 ms`), đủ điều kiện mới gọi `Wdog_Ip_Service()` | — |
| `DigitalInTask` | `4` | `10 ms` (`vTaskDelayUntil`) | `160` / `640 B` | Đọc 8 chân digital, debounce 3 mẫu (`30 ms`), xoay vòng số `P→R→N→D` (`SW2`), bắn `EVT_ACK_BTN` (`SW3`), ghi state và kích `CanTxTask` gửi ngay `0x101` khi công tắc/số đổi | `BIT_0` |
| `AnalogInTask` | `4` | `20 ms` (`vTaskDelayUntil`) | `192` / `768 B` | Quét lần lượt 4 kênh `ADC0` bằng `Adc_Ip_StartConversion()` + chờ notify từ `ADC0` callback (timeout `10 ms`), lọc IIR (`alpha = 0.25`), đổi sang đơn vị thật (trừ kênh đang bị `override_mask` khóa) | `BIT_1` |
| `CanRxTask` | `3` | Event / timeout `200 ms` | `224` / `896 B` | Chờ `xQueueReceive(g_canRxQueue, ..., 200 ms)`, giải mã frame `0x200` (`ACK`, `SET_RATE`, `SET_SIM`, `PING`), cập nhật `VehicleState_t` / `g_alertEvents` | `BIT_2` |
| `AlertTask` | `3` | Event / timeout `50 ms` | `192` / `768 B` | Chờ `xEventGroupWaitBits(g_alertEvents, ..., 50 ms)`, đánh giá 7 điều kiện P1 cục bộ, cập nhật `alert_mask` & `ack_mask`, điều khiển `PTD15` + `PTE0` | `BIT_3` |
| `CanTxTask` | `2` | `tx_period_ms` *(mặc định `50 ms`)* + Notify tức thì | `224` / `896 B` | Chụp snapshot `VehicleState_t`, đóng gói và gửi `0x100` (mỗi chu kỳ), `0x101` (mỗi chu kỳ hoặc ngay khi đổi công tắc), `0x102` (mỗi `200 ms`) qua `FlexCAN_Ip_Send()` | `BIT_4` |
| `StatusLedTask` | `1` | `50 ms` (`vTaskDelayUntil`) | `128` / `512 B` | Nháy `PTD16` (Green) `1 Hz` heartbeat; điều khiển `PTD0` (Blue) nháy khi CAN hoạt động hoặc `4 Hz` khi `can_bus_fault` | `BIT_5` |

**Tổng RAM ước tính từ Heap (12 KB):** 7 task stacks (`5,120 B`) + Idle task & TCB + `g_stateMutex` + `g_canRxQueue` (8 × 16B) + 2 `EventGroup` ≈ **`6.2 KB`** (còn dư ~`5.8 KB` an toàn).

### 4.3 Sơ đồ luồng dữ liệu & IPC

```mermaid
flowchart LR
    ADC_ISR["ADC0 Callback (Prio 6)"] -->|vTaskNotifyGiveFromISR| T_ANA["AnalogInTask (20ms)"]
    GPIO["GPIO Pins (SW2/SW3 + 6 Switch)"] --> T_DIG["DigitalInTask (10ms)"]
    CAN_RX_ISR["FlexCAN0 MB3 RX Callback (Prio 6)"] -->|xQueueSendFromISR| Q_RX["g_canRxQueue (8 frames)"]
    Q_RX --> T_CRX["CanRxTask (Event/200ms)"]

    T_ANA -->|g_stateMutex| STATE["VehicleState_t (Shared Snapshot)"]
    T_DIG -->|g_stateMutex| STATE
    T_CRX -->|g_stateMutex| STATE

    T_DIG -->|NOTIFY_IMMEDIATE_TELLTALE| T_CTX["CanTxTask (50ms / Event)"]
    T_DIG -->|EVT_ACK_BTN| E_ALT["g_alertEvents"]
    T_CRX -->|EVT_ACK_CAN| E_ALT

    E_ALT --> T_ALT["AlertTask (50ms)"]
    STATE -->|Snapshot| T_ALT
    T_ALT -->|g_stateMutex: alert_mask/ack_mask| STATE
    T_ALT --> HW_ALT["Red LED PTD15 + Buzzer PTE0"]

    STATE -->|Snapshot| T_CTX
    T_CTX -->|FlexCAN_Ip_Send MB0..MB2| CAN_TX["FlexCAN0 -> UJA1169 -> MCP2515"]

    T_DIG & T_ANA & T_CRX & T_ALT & T_CTX & T_LED["StatusLedTask (50ms)"] -->|g_wdogEvents| T_SUP["SupervisorTask (500ms)"]
    T_SUP -->|Wdog_Ip_Service| WDOG["Hardware WDOG (2000ms)"]
```

### 4.4 Quy tắc dùng Shared State (`VehicleState_t`) & Mutex
- `g_stateMutex` là Mutex có Priority Inheritance (`xSemaphoreCreateMutex`).
- Task chỉ giữ mutex trong thời gian ngắn để đọc hoặc ghi biến struct (timeout `pdMS_TO_TICKS(10)`):
  - **Không bao giờ** giữ `g_stateMutex` trong lúc chờ `ADC0`, chờ queue, `FlexCAN_Ip_Send`, hoặc `vTaskDelay`.
  - `CanTxTask` và `AlertTask` copy toàn bộ `VehicleState_t` ra biến cục bộ (`VehicleState_t snap`) rồi nhả mutex ngay trước khi xử lý.
- `override_mask` (`uint16_t`): mỗi bit tương ứng một tín hiệu (`OVR_SPEED`, `OVR_RPM`, `OVR_TEMP`, `OVR_FUEL`). Khi lệnh `0x200 SET_SIM` bật bit tương ứng, `AnalogInTask` bỏ qua việc ghi đè kênh đó cho tới khi nhận `CLEAR_SIM`.

### 4.5 Phân tầng ưu tiên ngắt NVIC

| Nguồn ngắt | NVIC Priority | Ghi chú |
| :--- | :---: | :--- |
| `ADC0_IRQn` | `6` | Gọi `vTaskNotifyGiveFromISR()` đánh thức `AnalogInTask` |
| `CAN0_ORed_0_15_MB_IRQn` | `6` | Gọi `xQueueSendFromISR()` cho `MB3` (`RX_COMPLETE`) và re-arm `FlexCAN_Ip_Receive(..., FALSE)`; cập nhật trạng thái `TX_COMPLETE` cho `MB0..MB2` |
| `CAN0_ORed_IRQn`, `CAN0_Error_IRQn` | `6` | Ghi nhận cờ `can_bus_fault` / Bus-Off cho `StatusLedTask` & `CanTxTask` |
| `SysTick_IRQn`, `PendSV_IRQn` | `15` | Tick FreeRTOS & chuyển ngữ cảnh |

---

## 5. Ma Trận Giao Tiếp CAN Classic (500 kbps, 11-bit ID, Little-Endian)

### 5.1 Chiều TX: S32K144 (`FlexCAN0`) → Digital Cluster (`MCP2515`)

#### Frame `0x100` — `POWERTRAIN_STATUS` (`MB0`, DLC = `8`, chu kỳ `tx_period_ms` mặc định `50 ms`)
| Byte | Bit | Tín hiệu | Kiểu | Scale / Range | Mô tả |
| :---: | :---: | :--- | :---: | :--- | :--- |
| `0..1` | `0..15` | `speed_x10` | `uint16 LE` | `× 0.1 km/h` (`0..2400`) | Tốc độ xe (`0.0 – 240.0 km/h`) |
| `2..3` | `0..15` | `rpm` | `uint16 LE` | `1 RPM` (`0..8000`) | Vòng tua động cơ |
| `4` | `0..7` | `coolant_offset` | `uint8` | `°C + 40` (`90..170`) | Nhiệt độ nước làm mát (`50 – 130 °C`) |
| `5` | `0..7` | `fuel_pct` | `uint8` | `1 %` (`0..100`) | Mức nhiên liệu |
| `6` | `0..7` | `battery_x10` | `uint8` | `× 0.1 V` (`100..155`) | Điện áp ắc quy (`10.0 – 15.5 V`, mặc định `138`) |
| `7` | `1:0` | `gear_position` | `uint2` | `0=P, 1=R, 2=N, 3=D` | Vị trí cần số |
| `7` | `7:4` | `alive_counter` | `uint4` | `0..15` | Tự tăng +1 mỗi frame `0x100` để phát hiện mất kết nối |

#### Frame `0x101` — `BODY_TELLTALES` (`MB1`, DLC = `8`, chu kỳ `tx_period_ms` + gửi ngay khi đổi công tắc)
| Byte | Bit | Tín hiệu | Kiểu | Mô tả |
| :---: | :---: | :--- | :---: | :--- |
| `0` | `0` | `turn_left` | `bool` | Xi-nhan trái |
| `0` | `1` | `turn_right` | `bool` | Xi-nhan phải |
| `0` | `2` | `hazard_light` | `bool` | Đèn cảnh báo nguy hiểm |
| `0` | `3` | `parking_brake` | `bool` | Phanh đỗ điện tử (`EPB`) |
| `0` | `4` | `seat_belt_alert` | `bool` | `1` = chưa thắt dây an toàn |
| `0` | `5` | `door_alert` | `bool` | `1` = có cửa đang mở |
| `1` | `3:0` | `doors_mask` | `uint4` | `bit0=FL, bit1=FR, bit2=RL, bit3=RR` (khi dùng công tắc đơn mặc định gán `FL` cùng `door_alert`) |
| `2` | `6:0` | `alert_mask` | `uint7` | Bitmask 7 lỗi P1 cục bộ từ MCU (xem Mục 6) |
| `3` | `6:0` | `ack_mask` | `uint7` | Bitmask các lỗi P1 đã được ACK trên MCU |
| `4..7` | `—` | `reserved` | `uint8[4]` | `0x00` |

#### Frame `0x102` — `TPMS_PRESSURE` (`MB2`, DLC = `8`, chu kỳ `200 ms`)
| Byte | Bit | Tín hiệu | Kiểu | Scale / Range | Mô tả |
| :---: | :---: | :--- | :---: | :--- | :--- |
| `0` | `0..7` | `tpms_fl_x2` | `uint8` | `× 0.5 PSI` (`0..100`) | Lốp trước trái (mặc định `66` = `33.0 PSI`) |
| `1` | `0..7` | `tpms_fr_x2` | `uint8` | `× 0.5 PSI` (`0..100`) | Lốp trước phải (mặc định `66` = `33.0 PSI`) |
| `2` | `0..7` | `tpms_rl_x2` | `uint8` | `× 0.5 PSI` (`0..100`) | Lốp sau trái (mặc định `64` = `32.0 PSI`) |
| `3` | `0..7` | `tpms_rr_x2` | `uint8` | `× 0.5 PSI` (`0..100`) | Lốp sau phải (mặc định `64` = `32.0 PSI`) |
| `4` | `7:0` | `tpms_status` | `uint8` | 2 bit/bánh (`[1:0]FL, [3:2]FR, [5:4]RL, [7:6]RR`) | `00=Normal`, `01=Warning`, `10=Critical` |
| `5..7` | `—` | `reserved` | `uint8[3]` | `0x00` | — |

### 5.2 Chiều RX: Digital Cluster (`MCP2515`) → S32K144 (`FlexCAN0`)

#### Frame `0x200` — `CLUSTER_CMD` (`MB3`, DLC = `8`)
| `Byte 0 (cmd_type)` | Tên lệnh | Payload (`Byte 1..7`) | Hành vi trên MCU |
| :---: | :--- | :--- | :--- |
| `0x01` | `CMD_ACK_ALERT` | `B1 = ack_req_mask` (`0xFF` = ACK tất cả) | Bắn bit `EVT_ACK_CAN` sang `AlertTask` để tắt còi cho các lỗi P1 hiện tại |
| `0x02` | `CMD_SET_RATE` | `B1..B2 = period_ms` (`uint16 LE`, clamp `20..1000`) | Cập nhật `tx_period_ms` cho frame `0x100`/`0x101` |
| `0x03` | `CMD_SET_SIM` | `B1 = field_id`, `B2..B3 = val` (`uint16 LE`) | `0x00=batt_x10`, `0x01..0x04=tpms_fl..rr_x2`, `0x05=speed_x10`, `0x06=rpm`, `0x07=coolant_C`, `0x08=fuel_pct`, `0xFF=CLEAR_SIM` |
| `0x04` | `CMD_PING` | `B1..B7 = reserved` | Cập nhật `last_rx_tick`, xác nhận liên kết 2 chiều với Digital Cluster |

---

## 6. Logic Cảnh Báo P1 Cục Bộ, Phục Hồi Lỗi & Watchdog

### 6.1 Bảng điều kiện P1 cục bộ (`AlertTask`, `50 ms`)
Đồng bộ 100% ngưỡng khẩn cấp P1 với logic bên HMI (`TelemetryStore.qml`):

| Bit | Định danh | Điều kiện kích hoạt |
| :---: | :--- | :--- |
| `0` | `P1_OVERHEAT` | `coolant_temp_sim >= 115` |
| `1` | `P1_EPB_DRIVING` | `parking_brake && speed_x10 > 0` |
| `2` | `P1_DOOR_DRIVING` | `(door_alert \|\| doors_mask != 0) && (speed_x10 > 0 \|\| gear == R \|\| gear == D)` |
| `3` | `P1_TPMS_CRIT` | Bất kỳ lốp nào `< 52` (`< 26.0 PSI`) hoặc `> 80` (`> 40.0 PSI`) |
| `4` | `P1_FUEL_CRIT` | `fuel_pct <= 7` |
| `5` | `P1_SEATBELT_CRIT` | `seat_belt_alert && speed_x10 >= 150` (`>= 15.0 km/h`) |
| `6` | `P1_BATTERY_CRIT` | `battery_x10 < 115` (`< 11.5 V`) hoặc `battery_x10 > 152` (`> 15.2 V`) |

### 6.2 Chu trình ACK & Điều khiển Còi / LED Đỏ
- Mỗi chu kỳ:
  1. Tính `active_mask` từ snapshot.
  2. Xóa các bit ACK của lỗi đã hết: `ack_mask &= active_mask`.
  3. Nếu có sự kiện `EVT_ACK_BTN` hoặc `EVT_ACK_CAN`: `ack_mask |= (active_mask & req_mask)`.
  4. `unacked_mask = active_mask & ~ack_mask`.
- Đầu ra phần cứng:
  - `unacked_mask != 0`: Buzzer `PTE0` bíp chu kỳ `500 ms` (`200 ms` ON / `300 ms` OFF), LED đỏ `PTD15` nháy `4 Hz`.
  - `active_mask != 0 && unacked_mask == 0`: Tắt buzzer `PTE0`, LED đỏ `PTD15` sáng cố định.
  - `active_mask == 0`: Tắt cả buzzer và LED đỏ.

### 6.3 Xử lý lỗi ngoại vi & Tự phục hồi
- **CAN Bus / Bus-Off:**
  - Bật Auto Bus-Off Recovery (`BOFFREC = 0`) trong cấu hình `FlexCAN_Ip`.
  - Trước khi gửi một mailbox, nếu `FlexCAN_Ip_GetTransferStatus(0U, mb)` trả về `FLEXCAN_STATUS_BUSY` quá `20 ms`, `CanTxTask` gọi `FlexCAN_Ip_AbortTransfer(0U, mb)`, đặt cờ `can_bus_fault = true` để `StatusLedTask` nháy LED xanh dương `PTD0` `4 Hz` mà không làm treo vòng lặp. Khi gửi thành công trở lại (`FLEXCAN_EVENT_TX_COMPLETE`), cờ lỗi tự xóa.
  - Trong `FLEXCAN_EVENT_RX_COMPLETE` của `MB3`, đẩy frame vào `g_canRxQueue` (nếu đầy thì bỏ frame mới nhất để không chặn ISR) và gọi ngay `FlexCAN_Ip_Receive(0U, 3U, &g_rxMsgBuff, FALSE)`.
- **ADC Timeout:** `ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(10))` trả `0` → bỏ qua mẫu lỗi, giữ nguyên giá trị lọc IIR cũ.
- **Hardware Watchdog (`Wdog_Ip`):**
  - Timeout `2000 ms` (clock LPO 128 kHz), tắt khi CPU halt ở Debug mode (`opMode.debug = false`).
  - `SupervisorTask` chạy mỗi `500 ms`, kiểm tra 6 bit `BIT_0..BIT_5` trong `g_wdogEvents`. Do `CanTxTask` có thể đặt `tx_period_ms` tối đa `1000 ms`, mỗi task có `miss_cnt[i]`: chỉ cần mọi task có `miss_cnt[i] <= 2` (cửa sổ tối đa `1500 ms < 2000 ms`) thì mới gọi `Wdog_Ip_Service(0U)`. Nếu bất kỳ task nào treo quá `1500 ms`, `SupervisorTask` ngừng service để WDOG reset MCU.

---

## 7. Cấu Trúc Mã Nguồn Khung S32DS Đề Xuất

Trong project S32DS mới (tạo bằng template **S32K144 + RTD + FreeRTOS**):

```text
s32k144_cluster_rtos/
├── board/                      # Sinh tự động bởi S32 Configuration Tools (Pins, Clocks, Peripherals)
├── RTD/                        # Thư viện RTD 2.0.0+ (_Ip drivers & OsIf)
├── FreeRTOS/                   # Kernel FreeRTOS 10.5.1 (port GCC/ARM_CM4F, heap_4.c)
└── src/
    ├── FreeRTOSConfig.h        # Cấu hình kernel, heap 12KB, hooks & vector macros
    ├── app_config.h            # Định nghĩa chân, ngưỡng P1, CAN IDs, stack/priority constants
    ├── vehicle_state.h / .c    # VehicleState_t, g_stateMutex, helper snapshot & override
    ├── can_protocol.h / .c     # Pack/Unpack 0x100/0x101/0x102 và parse 0x200
    ├── alert_logic.h / .c      # Đánh giá bitmask P1 & quản lý ack_mask
    ├── tasks/
    │   ├── task_analog.c       # AnalogInTask + ADC0 callback
    │   ├── task_digital.c      # DigitalInTask + debounce + gear cycle
    │   ├── task_can.c          # CanTxTask + CanRxTask + FlexCAN0 callback
    │   ├── task_alert.c        # AlertTask (PTD15 + PTE0)
    │   ├── task_supervisor.c   # SupervisorTask (Wdog_Ip) + StatusLedTask (PTD16 + PTD0)
    └── main.c                  # Init RTD (Clock, Port, IntCtrl, ADC, FlexCAN, WDOG), tạo IPC/Task, vTaskStartScheduler()
```

---

## 8. Kế Hoạch Kiểm Chứng (Verification Plan)

1. **Build & Memory Map Check (S32DS):**
   - Biên dịch `Debug_FLASH` đạt `0 error`, kiểm tra file `.map` xác nhận `.bss` (bao gồm `ucHeap` 12 KB) nằm hoàn toàn trong vùng `m_data` (`0x1FFF8000`, 32 KB).
   - Chạy Debug halt verify Watchdog không tự reset khi đặt breakpoint (`opMode.debug = false`), và `xPortGetFreeHeapSize()` sau khi khởi tạo đủ 7 task còn dư > `5 KB`.
2. **Kiểm tra Ngoại vi độc lập trên EVB:**
   - Vặn RV1 (`PTC14`) và 3 biến trở `PTB0/PTB1/PTA6`: kiểm tra giá trị đọc ổn định, không nhảy loạn.
   - Bấm `SW2` (`PTC12`): xoay vòng `P → R → N → D → P` chuẩn mỗi lần bấm; gạt 6 công tắc xác nhận debounce `30 ms`.
   - Vặn biến trở `coolant_temp_sim >= 115 °C`: kiểm tra LED đỏ `PTD15` nháy `4 Hz` và còi `PTE0` kêu; bấm `SW3` (`PTC13`) xác nhận tắt còi và `PTD15` sáng cố định; hạ nhiệt `< 115 °C` rồi tăng lại ≥ 115 °C xác nhận còi tự kêu lại.
3. **Kiểm tra CAN Classic `500 kbps` với MCP2515 (Digital Cluster):**
   - Cấp nguồn 12V ngoài + gắn `120 Ω` hai đầu `J13 CANH/CANL` ↔ MCP2515.
   - Xác nhận MCP2515 nhận đúng chu kỳ `0x100` (`50 ms`, `alive_cnt` tăng `0..15`), `0x101` (`50 ms` và tức thì < `15 ms` khi gạt công tắc), `0x102` (`200 ms`).
   - Gửi `0x200` từ MCP2515: `ACK` tắt còi EVB; `SET_RATE 200` đổi chu kỳ `0x100` lên `200 ms`; `SET_SIM TPMS_RL 42` (`21.0 PSI`) kích `P1_TPMS_CRIT` (`alert_mask` bit 3) và kêu còi; `CLEAR_SIM` khôi phục bình thường.
4. **Kiểm tra Phục hồi lỗi & Watchdog:**
   - Tháo tạm dây `CANH/CANL` khi đang chạy: kiểm tra `PTD0` nháy `4 Hz` báo lỗi bus mà firmware không treo; cắm lại dây xác nhận bus CAN tự khôi phục truyền nhận.
   - Trên debugger, cố tình suspend một task nghiệp vụ > `1.5s`: xác nhận `SupervisorTask` ngừng feed WDOG và MCU tự reset trong ≤ `2s`.
