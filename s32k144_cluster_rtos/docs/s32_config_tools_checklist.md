# Checklist Cấu Hình S32 Configuration Tools (S32DS 3.5 / 3.6 + RTD 2.0.0+)

Tài liệu này hướng dẫn từng bước khởi tạo project S32DS mới và cấu hình **Clocks, Pins, Peripherals (OsIf, Adc_Ip, FlexCAN_Ip, IntCtrl_Ip, Wdog_Ip)** khớp 1:1 với mã nguồn trong `s32k144_cluster_rtos/src/`.

---

## 0. Yêu Cầu Gói Cài Đặt & Tạo Project Mới

1. Trong **S32 Design Studio 3.5 / 3.6** (`D:\NXP\S32DS.3.6.10`), mở **Help → S32DS Extensions and Updates** và đảm bảo đã cài:
   - **S32K1xx development package**
   - **SW32K1_RTD_4.4_2.0.0** (hoặc RTD 2.0.x mới hơn cho S32K1)
   - **SW32K1_FreeRTOS_10_5_1** (gói tích hợp FreeRTOS cho S32K1 RTD)
2. Chọn **File → New → S32DS Application Project**:
   - **Project name:** `s32k144_cluster_rtos`
   - **Processor:** `S32K144` (package `100 LQFP` — `S32K144HFT0VLLT` / `S32K144EVB-Q100`)
   - **SDKs:** Tick chọn `PlatformSDK_S32K1_... (RTD)` + `FreeRTOS`
3. Không copy bất kỳ file bare-metal cũ nào từ `S32K144-Board-Learning-Material/` (`driver_gpio.c`, `driver_usart.c`, `driver_clock.c`) vào project này.

---

## 1. Công Cụ Clocks (`Clock_Ip`)

Mở góc nhìn **S32 Configuration Tools → Clocks**, cấu hình `ClockConfig0`:

| Thành phần Clock | Cấu hình | Tần số đích | Ghi chú |
| :--- | :--- | :---: | :--- |
| **SOSC** (System Oscillator) | Enable, External Crystal, High Gain, Range High (`8 MHz`) | `8 MHz` | Thạch anh Y1 trên S32K144EVB |
| `SOSCDIV1_CLK` / `SOSCDIV2_CLK` | Divide by `1` | `8 MHz` | Cấp xung chính xác cho `FlexCAN0` & `ADC0` |
| **SPLL** | Enable, Source = `SOSC` (`8 MHz`), Prediv = `1`, Mult = `40` (`÷2` nội) | `160 MHz` | `VCO = 320 MHz`, `SPLL_CLK = 160 MHz` |
| **RUN Mode System Clocks** | System Clock Source = `SPLL_CLK` | — | Chế độ `RUN` mặc định |
| `CORE_CLK` / `SYS_CLK` | `DIVCORE = /2` | **`80 MHz`** | Khớp `configCPU_CLOCK_HZ = 80000000UL` |
| `BUS_CLK` | `DIVBUS = /2` (từ Core) | **`40 MHz`** | Xung bus ngoại vi |
| `SLOW_CLK` (`FLASH_CLK`) | `DIVSLOW = /3` (từ Core) | `26.67 MHz` | Đảm bảo `<= 26.67 MHz` ở chế độ RUN |
| **FIRC** | Enable (`48 MHz`), `FIRCDIV2_CLK = /6` | `8 MHz` | Nguồn dự phòng |
| **LPO** | Enable `LPO_128K_CLK` | **`128 kHz`** | Cấp xung độc lập cho `WDOG0` |

### Bật Peripheral Clock Gates (`PCC`):
- `PORTA`, `PORTB`, `PORTC`, `PORTD`, `PORTE` → **Enabled**
- `ADC0` → **Enabled**, Clock Source = `SOSCDIV2_CLK` (`8 MHz`)
- `FlexCAN0` → **Enabled** (PE Clock chọn trong FlexCAN peripheral là `SOSCDIV2_CLK` `8 MHz`)
- `WDOG0` → **Enabled**

---

## 2. Công Cụ Pins (`Port_Ci_Port_Ip`)

> [!CAUTION]
> **Tuyệt đối KHÔNG cấu hình / đụng vào các chân Reserved trên S32K144EVB-Q100:**
> - **SWD / JTAG:** `PTA4` (`SWD_DIO`), `PTC4` (`SWD_CLK`), `PTC5` (`JTAG_TDI`), `PTA10` (`JTAG_TDO/SWO`)
> - **SBC UJA1169 (`LPSPI1`):** `PTB14`, `PTB15`, `PTB16`, `PTB17`

Cấu hình bảng chân trong `g_pin_mux_InitConfigArr0`:

| Chân MCU | Header EVB | Mode / Mux | Direction | Pull Config | Init Value | Chức năng trong Firmware |
| :---: | :---: | :--- | :---: | :--- | :---: | :--- |
| `PTE4` | Nội EVB (`UJA1169`) | `ALT5` (`CAN0_RX`) | Input | Disabled | — | `FlexCAN0 RX` (`J13`) |
| `PTE5` | Nội EVB (`UJA1169`) | `ALT5` (`CAN0_TX`) | Output | Disabled | — | `FlexCAN0 TX` (`J13`) |
| `PTC14` | Biến trở `RV1` EVB | `ALT0` (`ADC0_SE12`) | Analog | Disabled | — | `speed_sim` (`0–240.0 km/h`) |
| `PTB0` | `J4-05` | `ALT0` (`ADC0_SE4`) | Analog | Disabled | — | `rpm_sim` (`0–8000 RPM`) |
| `PTB1` | `J4-07` | `ALT0` (`ADC0_SE5`) | Analog | Disabled | — | `coolant_temp_sim` (`50–130 °C`) |
| `PTA6` | `J4-09` | `ALT0` (`ADC0_SE2`) | Analog | Disabled | — | `fuel_sim` (`0–100 %`) |
| `PTC12` | Nút `SW2` EVB | `ALT1` (`GPIO`) | Input | **Disabled** *(EVB có R pull-down ngoài)* | — | `BTN_GEAR_NEXT` (Active-High) |
| `PTC13` | Nút `SW3` EVB | `ALT1` (`GPIO`) | Input | **Disabled** *(EVB có R pull-down ngoài)* | — | `BTN_ALERT_ACK` (Active-High) |
| `PTB8` | `J1-05` | `ALT1` (`GPIO`) | Input | **Pull-Up Enabled** | — | `turn_left` (Active-Low → `GND`) |
| `PTB9` | `J1-07` | `ALT1` (`GPIO`) | Input | **Pull-Up Enabled** | — | `turn_right` (Active-Low → `GND`) |
| `PTB10` | `J1-09` | `ALT1` (`GPIO`) | Input | **Pull-Up Enabled** | — | `hazard_light` (Active-Low → `GND`) |
| `PTB11` | `J1-11` | `ALT1` (`GPIO`) | Input | **Pull-Up Enabled** | — | `parking_brake` (Active-Low → `GND`) |
| `PTD5` | `J1-12` | `ALT1` (`GPIO`) | Input | **Pull-Up Enabled** | — | `seat_belt_alert` (Active-Low → `GND`) |
| `PTD3` | `J1-14` | `ALT1` (`GPIO`) | Input | **Pull-Up Enabled** | — | `door_alert` (Active-Low → `GND`) |
| `PTD0` | RGB LED Blue | `ALT1` (`GPIO`) | Output | Disabled | **`1` (OFF)** | CAN Status / Bus Fault (Active-Low) |
| `PTD15` | RGB LED Red | `ALT1` (`GPIO`) | Output | Disabled | **`1` (OFF)** | Alert P1 LED (Active-Low) |
| `PTD16` | RGB LED Green | `ALT1` (`GPIO`) | Output | Disabled | **`1` (OFF)** | Heartbeat `1 Hz` (Active-Low) |
| `PTE0` | `J3-06` | `ALT1` (`GPIO`) | Output | Disabled | **`0` (OFF)** | `BUZZER_OUT` P1 (Active-High) |

---

## 3. Công Cụ Peripherals (Tầng Low-Level `_Ip`)

Thêm các driver sau trong tab **Peripherals**:

### 3.1 `OsIf`
- **Operating System:** `FreeRTOS`
- **Enable System Timer:** `true` (Counter Type = `SYSTEM_TIMER`, Reference = `CORE_CLK` `80 MHz`)
- *(Lưu ý mã nguồn: `App_BootInitBeforeScheduler()` trong `main.c` gọi `OsIf_Init(NULL)` ngay sau `Clock_Ip_Init()` để bộ đếm timeout của `Adc_Ip` / `FlexCAN_Ip` bám đúng xung `80 MHz`).*

### 3.2 `Gpio_Dio_Ip`
- Thêm component `Gpio_Dio_Ip` để sinh header `Gpio_Dio_Ip.h` cho phép gọi `Gpio_Dio_Ip_ReadPin()` và `Gpio_Dio_Ip_WritePin()` với con trỏ thanh ghi `IP_PTA..IP_PTE`.

### 3.3 `Adc_Ip` (`AdcHwUnit_0` → `ADC0`)
- **Instance:** `0` (`ADC0`)
- **Clock Divide (`ClkDiv`):** `ADC_IP_CLK_DIVIDE_1` (`8 MHz` từ `SOSCDIV2_CLK`)
- **Resolution:** `ADC_IP_RESOLUTION_12BIT` (`0..4095`)
- **Trigger Mode:** `ADC_IP_TRIGGER_SOFTWARE`
- **Sample Time:** `16` ADCK cycles (ổn định cho biến trở `10 kΩ`)
- **Voltage Reference:** `ADC_IP_VOLTAGEREF_VREF`
- **Continuous Conversion:** `false`
- **DMA Enable:** `false`
- **Conversion Complete Notification:** `Adc0_ConvCompleteNotif` (khớp hàm callback trong `src/tasks/task_analog.c`)
- **Channel Config ban đầu (`ChnIdx = 0`):** `ADC_IP_INPUTCHAN_EXT12`, `InterruptEnable = true` (lúc chạy `AnalogInTask` sẽ quét tuần tự `EXT12`, `EXT4`, `EXT5`, `EXT2` bằng `Adc_Ip_StartConversion(0U, ch, TRUE)`).
- **Tên biến cấu hình sinh ra:** `AdcHwUnit_0` (hoặc đặt alias trong `board_rtd_config.h` nếu tool đặt tên có hậu tố VS_0).

### 3.4 `FlexCAN_Ip` (`FlexCAN_0` → `FLEXCAN0`)
- **Instance:** `0` (`INST_FLEXCAN_0`)
- **Max Number Of Message Buffers:** `16` (sử dụng `MB0` TX `0x100`, `MB1` TX `0x101`, `MB2` TX `0x102`, `MB3` RX `0x200`)
- **Operation Mode:** `FLEXCAN_NORMAL_MODE`
- **FD Enable (`fd_enable`):** `false` (CAN Classic 2.0A, DLC = `8`)
- **Payload Size:** `FLEXCAN_PAYLOAD_SIZE_8`
- **Rx FIFO Needed (`is_rx_fifo_needed`):** `false` (nhận trực tiếp trên `MB3`)
- **PE Clock Source:** Oscillator Clock (`SOSCDIV2_CLK = 8 MHz`, `ctrlOptions` không bật `CLKSRC` hoặc chọn Peripheral/Oscillator tương ứng `8 MHz`)
- **Bitrate (`bitrate` = `500 kbps` từ `8 MHz`, 16 TQ/bit, Sample Point `81.25%`, sai số `0.00%`):**
  - `preDivider = 0` (`÷1` → `Tq = 8 MHz / 16 = 500 kHz`)
  - `propSeg = 6` (`7 TQ`)
  - `phaseSeg1 = 4` (`5 TQ`)
  - `phaseSeg2 = 2` (`3 TQ`)
  - `rJumpwidth = 1` (`2 TQ`)
  - *(Kiểm tra: `1 (Sync) + 7 (Prop) + 5 (Seg1) + 3 (Seg2) = 16 TQ`; `8 MHz / 16 = 500,000 bps`; Sample point = `13/16 = 81.25%` — tương thích hoàn toàn với MCP2515 thạch anh `8 MHz` hoặc `16 MHz`).*
- **Controller Options (`ctrlOptions`):**
  - Bật **Auto Bus-Off Recovery** (`BOFFREC = 0` — trong S32CT bỏ tick *Disable Automatic Bus-Off Recovery* hoặc bật `FLEXCAN_IP_BUSOFF_RECOVERY_U32`).
- **Callbacks:**
  - **Callback (`Callback`):** `Can0_Callback`
  - **Error Callback (`ErrorCallback`):** `Can0_ErrorCallback`
  - *(Bật ngắt Bus-Off / Error interrupt để `Can0_ErrorCallback` nhận thông báo lỗi vật lý).*

### 3.5 `Wdog_Ip` (`Wdog_Ip_Cfg0` → `WDOG0`)
- **Instance:** `0`
- **Clock Source:** `WDOG_IP_LPO_CLOCK` (`128 kHz`)
- **Prescaler (`PrescalerEnable`):** `true` (`÷256` → `500 Hz`, mỗi tick = `2 ms`)
- **Timeout Value (`TimeoutValue`):** `1000` (`1000 × 2 ms = 2000 ms`)
- **Window Mode (`WinEnable`):** `false`
- **Interrupt Before Reset (`IntEnable`):** `false`
- **Update Enable (`UpdateEnable`):** `true` (cho phép cấu hình lại nếu cần)
- **Operation Modes (`opMode`):**
  - `debug = false` (**Bắt buộc:** `WDOG_CS[DBG] = 0` để Watchdog tự dừng khi đặt breakpoint trong S32DS!)
  - `wait = true`
  - `stop = false`

### 3.6 `IntCtrl_Ip` (Cấu hình NVIC)

> [!IMPORTANT]
> S32K144 sử dụng **4 bit ưu tiên NVIC (`0..15`)**, số càng lớn mức ưu tiên vật lý càng thấp.
> Với `configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY = 5`, **mọi ISR có gọi hàm FreeRTOS `...FromISR()` bắt buộc phải đặt Priority `>= 5`**. Đặt tất cả bằng **`6`**.

| IRQ Name | Enable | Priority | Handler Name | Ghi chú |
| :--- | :---: | :---: | :--- | :--- |
| `ADC0_IRQn` | `true` | **`6`** | `ADC0_IRQHandler` | Gọi `Adc_Ip_IRQHandler(0U)` → `Adc0_ConvCompleteNotif` |
| `CAN0_ORed_0_15_MB_IRQn` | `true` | **`6`** | `CAN0_ORed_0_15_MB_IRQHandler` | Gọi ISR MB `0..15` của `FlexCAN0` (`Can0_Callback`) |
| `CAN0_ORed_IRQn` | `true` | **`6`** | `CAN0_ORed_IRQHandler` | Ngắt trạng thái Bus-Off / Warning của `FlexCAN0` |
| `CAN0_Error_IRQn` | `true` | **`6`** | `CAN0_Error_IRQHandler` | Ngắt lỗi bit/frame của `FlexCAN0` (`Can0_ErrorCallback`) |

*(Lưu ý: Nếu RTD tự định nghĩa sẵn `ADC0_IRQHandler` / `CAN0_..._IRQHandler` trong `Adc_Ip_Irq.c` và `FlexCAN_Ip_Irq.c` khi bật `IntCtrl_Ip` Peripherals Routing, giữ nguyên routing mặc định của S32CT).*

---

## 4. Cấu Hình FreeRTOS Project & Linker

1. Đảm bảo sử dụng bộ cấp phát bộ nhớ **`MemMang/heap_4.c`** (xóa `heap_1.c`, `heap_2.c`, `heap_3.c`, `heap_5.c` nếu template copy thừa).
2. Đặt `src/FreeRTOSConfig.h` vào đường dẫn Include ưu tiên trước thư mục cấu hình mặc định (hoặc ghi đè file `FreeRTOSConfig.h` sinh ra).
3. Kiểm tra Linker Script (`linker_flash_s32k144.ld` hoặc `S32K144_64_flash.ld`):
   - Trên S32K144, SRAM chia làm `SRAM_L` (`m_data`: `0x1FFF8000`, `32 KB`) và `SRAM_U` (`m_data_2`: `0x20000000`, `28 KB`).
   - Với `configTOTAL_HEAP_SIZE = 12288` (`12 KB`), mảng `ucHeap` nằm gọn an toàn trong cả trường hợp `.bss` đặt ở `m_data` (`32 KB`) lẫn `m_data_2` (`28 KB`).
4. Bấm **Update Code** trong S32 Configuration Tools để sinh thư mục `board/` và `generate/`, sau đó copy toàn bộ nội dung `s32k144_cluster_rtos/src/` vào thư mục `src/` của project S32DS và thêm `src` + `src/tasks` vào **Project Properties → C/C++ Build → Settings → Standard S32DS C Compiler → Includes**.

---

## 5. Ràng Buộc Phần Cứng Bắt Buộc Khi Đấu Nối

1. **Nguồn 12V ngoài cho CAN Transceiver (`UJA1169`):** Phải cấp nguồn **12V DC** qua jack nguồn tròn trên S32K144EVB (jumper `J107` ở vị trí `1-2` mặc định) để SBC UJA1169 kích hoạt bộ thu phát CAN. Chỉ cắm cáp micro-USB 5V OpenSDA sẽ **không** có tín hiệu trên `J13 CANH/CANL`.
2. **Điện trở đầu cuối CAN (`120 Ω`):** Gắn đủ **2 điện trở `120 Ω`** ở hai đầu dây xoắn đôi `CANH`/`CANL` (1 đầu tại `J13` trên EVB, 1 đầu bằng jumper `J1` trên module `MCP2515`).
