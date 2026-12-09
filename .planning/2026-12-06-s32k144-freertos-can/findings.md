# Findings & Technical Reference: S32K144 FreeRTOS + RTD (CAN Classic)

## 1. Workspace & Toolchain Findings
- Workspace hiện có 2 bản HMI: `front-end/` (React + Web Serial) và `qt-hmi/` (Qt Quick 6 + `QSerialPort`), cùng tài liệu học tập bare-metal tại `S32K144-Board-Learning-Material/`.
- Không có Git repository ở thư mục gốc `e:\Project\hmi-automotive`.
- Kiểm tra `.cproject` trong `S32K144_Assignment_1`: toolchain `NXP GCC 11.4 for Arm 32-bit Bare-Metal` (tương ứng **S32DS 3.5 / 3.6**); `S32K144_Ex4_UART` dùng GCC 10.2.
- `startup_S32K144.S` dùng tên vector chuẩn CMSIS:
  - Kernel: `SVC_Handler`, `PendSV_Handler`, `SysTick_Handler`
  - Ngoại vi dùng trong thiết kế: `ADC0_IRQHandler`, `CAN0_ORed_IRQHandler`, `CAN0_Error_IRQHandler`, `CAN0_ORed_0_15_MB_IRQHandler`, `WDOG_EWM_IRQHandler`.
- Linker file (`S32K144_64_flash.ld`): SRAM chia làm hai bank không gộp mặc định: `m_data` (`0x1FFF8000`, `32 KB`, chứa `.interrupts_ram` + `.data`) và `m_data_2` (`0x20000000`, `28 KB`, chứa `.bss` + `.heap` + `.stack`). Với `ucHeap = 12 KB` (`0x3000`), tổng `.bss` biên dịch thực tế là `16,072 B`, nằm gọn an toàn trong cả hai cấu hình linker (`m_data` 32 KB của RTD hoặc `m_data_2` 28 KB của SDK).
- Bọc `taskENTER_CRITICAL()` / `taskEXIT_CRITICAL()` quanh `Gpio_Dio_Ip_WritePin()` (`App_WritePinAtomic`) vì `PTD15` (`AlertTask` Prio 3), `PTD16` và `PTD0` (`StatusLedTask` Prio 1) dùng chung thanh ghi `IP_PTD->PDOR`.

## 2. S32K144EVB-Q100 Hardware & Pinout Findings
- **Chân cấm đụng (Reserved):**
  - Debug SWD/JTAG: `PTA4` (`SWD_DIO`, `J3-16`), `PTC4` (`SWD_CLK`, `J3-12`), `PTC5` (`JTAG_TDI`, `J3-10`), `PTA10` (`JTAG_TDO/SWO`, `J3-14`).
  - SBC UJA1169 (`LPSPI1`): `PTB14` (`SCK`), `PTB15` (`SIN`), `PTB16` (`SOUT`), `PTB17` (`PCS3`) trên `J4`.
- **CAN0 trên EVB:**
  - `PTE4` = `CAN0_RX` (ALT5), `PTE5` = `CAN0_TX` (ALT5), nối nội tới transceiver **UJA1169TK/F** → ra header **`J13` (`CANH`, `CANL`)**.
  - **Cảnh báo nguồn:** UJA1169 chỉ bật transceiver vào *Forced Normal Mode* khi cấp **nguồn 12V DC ngoài** (với jumper `J107` ở vị trí mặc định). Chạy bằng USB 5V đơn thuần sẽ khiến CANH/CANL không ra tín hiệu và sinh lỗi ACK/Bus-Off.
  - Cần điện trở đầu cuối **`120 Ω`** ở hai đầu bus (`J13` ↔ module `MCP2515`).
- **Sẵn có trên EVB (đã kiểm chứng trong `S32K144_Ex1_BlinkButton` & `Assignment_1`):**
  - Nút nhấn: `PTC12` (SW2), `PTC13` (SW3) — có pull-down ngoài, **active-high**.
  - RGB LED: `PTD0` (Blue), `PTD15` (Red), `PTD16` (Green) — **active-low** (`0` = sáng).
  - Biến trở RV1: `PTC14` (`ADC0_SE12`) — lưu ý `S32K144_Ex2_ADC0/src/main.c` có nhầm comment/define `POT_A 6U` nhưng lại đọc `ADCH(12)` (`PTC14`).
- **Header mở rộng rảnh cho Hybrid:**
  - `ADC0` ngoài trên `J4`: `PTB0` (`J4-05`, `ADC0_SE4`), `PTB1` (`J4-07`, `ADC0_SE5`), `PTA6` (`J4-09`, `ADC0_SE2` — tránh `PTD4` vì `PTD4` thuộc `ADC1_SE6`).
  - GPIO ngoài trên `J1` & `J3`: `PTB8` (`J1-05`), `PTB9` (`J1-07`), `PTB10` (`J1-09`), `PTB11` (`J1-11`), `PTD5` (`J1-12`), `PTD3` (`J1-14`), và `PTE0` (`J3-06`) cho buzzer.

## 3. NXP S32K1 RTD 2.0.0+ & FreeRTOS 10.5.1 API Notes
- **RTD Low-Level IP modules:** `Clock_Ip`, `IntCtrl_Ip`, `Port_Ci_Port_Ip`, `Gpio_Dio_Ip`, `Adc_Ip`, `FlexCAN_Ip`, `Wdog_Ip`, `OsIf` (chọn OS = FreeRTOS).
- **`FlexCAN_Ip_Receive(instance, mb_idx, &msgBuff, isPolling)`:** tham số thứ 4 bắt buộc truyền **`FALSE`** để bật chế độ ngắt (`TRUE` là polling). Trong callback `FLEXCAN_EVENT_RX_COMPLETE`, đẩy frame vào `g_canRxQueue` bằng `xQueueSendFromISR()` rồi gọi lại ngay `FlexCAN_Ip_Receive(0U, 3U, &g_rxMsgBuff, FALSE)` để lắng nghe gói tiếp theo.
- **Auto Bus-Off Recovery:** bật `BOFFREC = 0` trong cấu hình `FlexCAN_Ip`; kiểm tra `FlexCAN_Ip_GetTransferStatus()` trước khi gửi và gọi `FlexCAN_Ip_AbortTransfer()` nếu mailbox kẹt `BUSY` > `20 ms` do mất bus.
- **`Wdog_Ip` khi Debug:** đặt `.opMode.debug = false` (`WDOG_CS[DBG] = 0`) để Watchdog tự dừng đếm khi CPU dừng tại breakpoint trong S32DS.
- **FreeRTOS & NVIC:** S32K144 dùng 4 bit ưu tiên NVIC (`0..15`). Đặt `configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY = 5`; các IRQ gọi `...FromISR()` (`ADC0_IRQn`, `CAN0_ORed_0_15_MB_IRQn`, `CAN0_ORed_IRQn`, `CAN0_Error_IRQn`) phải cấu hình priority `>= 5` (đặt `6`).

## 4. Đồng Bộ Logic Cảnh Báo P1 với HMI (`TelemetryStore.qml`)
- 7 điều kiện P1 cục bộ trên MCU khớp 1:1 với ngưỡng của `qt-hmi/imports/HmiTelemetry/TelemetryStore.qml`:
  - `coolant_temp_sim >= 115 °C`
  - `parking_brake && speed_sim > 0`
  - `(door_alert || doors_mask != 0) && (speed_sim > 0 || gear == R || gear == D)`
  - TPMS bất kỳ lốp `< 26.0 PSI` hoặc `> 40.0 PSI`
  - `fuel_sim <= 7 %`
  - `seat_belt_alert && speed_sim >= 15.0 km/h`
  - `batteries < 11.5 V` hoặc `> 15.2 V`
- Chuẩn CAN payload đặt tỷ lệ nguyên (`speed_x10`, `battery_x10`, `tpms_*_x2`, `coolant + 40`) để toàn bộ task không cần dùng `float` hoặc `snprintf`.
