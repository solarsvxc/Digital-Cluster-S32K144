# Digital Cluster ECU — Arduino Mega 2560 + MCP2515 (CAN 500 kbps)

Firmware thu thập cảm biến & điều khiển cảnh báo cục bộ cho hệ thống **Digital Instrument Cluster**, chạy trên **Arduino Mega 2560** kết hợp module **MCP2515** để truyền/nhận **CAN Classic 2.0A (`500 kbps`)** với **Raspberry Pi 4 (Qt 6 HMI)**.

- **Không cần cài thêm thư viện ngoài:** tích hợp sẵn driver SPI cho MCP2515 (`mcp2515_driver.cpp`) chỉ dùng thư viện `<SPI.h>` chuẩn của Arduino.
- **Tương thích 100% khung CAN với `qt-hmi`:** giữ nguyên bộ ID `0x100` (`POWERTRAIN_STATUS`), `0x101` (`BODY_TELLTALES`), `0x102` (`TPMS_PRESSURE`) và lệnh ngược `0x200` (`HMI_CMD`).

---

## 1. Sơ Đồ Đấu Nối Phần Cứng (Arduino Mega 2560)

### 1.1 Arduino Mega 2560 ↔ MCP2515 (Hardware SPI)

| Chân MCP2515 | Chân Arduino Mega 2560 | Ghi chú |
| :---: | :---: | :--- |
| `VCC` | `5V` | Cấp nguồn 5V ổn định |
| `GND` | `GND` | Chung mass |
| `CS` | **`53`** (`SS`) | Chip Select |
| `SO` (`MISO`) | **`50`** | Hardware SPI MISO |
| `SI` (`MOSI`) | **`51`** | Hardware SPI MOSI |
| `SCK` | **`52`** | Hardware SPI SCK |
| `INT` | **`2`** | Optional interrupt / status pin |

> **Lưu ý thạch anh MCP2515:** Mặc định trong `app_config.h` đặt `#define MCP2515_CLOCK_MHZ 8U` (phù hợp đa số module MCP2515 xanh dương dùng thạch anh `8 MHz`). Nếu module của bạn gắn thạch anh `16 MHz`, đổi thành `16U`.

### 1.2 Bus CAN giữa Arduino (MCP2515) ↔ Raspberry Pi 4 (MCP2515)

- `CANH ↔ CANH`, `CANL ↔ CANL`, `GND ↔ GND`
- Gắn đủ **2 điện trở đầu cuối `120 Ω`** ở hai đầu bus (đo tắt nguồn đạt `~60 Ω`).
- **Lưu ý bảo vệ GPIO Pi 4:** Nếu MCP2515 phía Pi 4 nuôi `5V`, dùng mạch chuyển mức `3.3V ↔ 5V` (hoặc cầu phân áp `1 kΩ / 2 kΩ`) cho đường `MISO` và `INT` về Pi 4.

### 1.3 Cảm biến Analog, Nút bấm, Công tắc & LED/Còi

| Nhóm | Chân Mega 2560 | Kiểu chân | Chức năng |
| :--- | :---: | :--- | :--- |
| **Analog (Biến trở 10 kΩ)** | `A0` | Analog `0..5V` | `speed_sim` (`0.0 – 240.0 km/h`, lọc IIR `alpha = 0.25`) |
| | `A1` | Analog `0..5V` | `rpm_sim` (`0 – 8000 RPM`) |
| | `A2` | Analog `0..5V` | `coolant_temp_sim` (`50 – 130 °C`) |
| | `A3` | Analog `0..5V` | `fuel_sim` (`0 – 100 %`) |
| **Nút bấm (`INPUT_PULLUP`)** | `22` | Active-Low → `GND` | `BTN_GEAR_NEXT` (`P → R → N → D → P`, debounce `30 ms`) |
| | `23` | Active-Low → `GND` | `BTN_ALERT_ACK` (ACK cảnh báo P1, tắt còi) |
| **Công tắc (`INPUT_PULLUP`)** | `24` | Active-Low → `GND` | `turn_left` (Xi-nhan trái) |
| | `25` | Active-Low → `GND` | `turn_right` (Xi-nhan phải) |
| | `26` | Active-Low → `GND` | `hazard_light` (Đèn khẩn cấp) |
| | `27` | Active-Low → `GND` | `parking_brake` (Phanh tay) |
| | `28` | Active-Low → `GND` | `seat_belt_alert` (Chưa cài dây an toàn) |
| | `29` | Active-Low → `GND` | `door_alert` (Cửa mở, `doors_mask = 0x01`) |
| **Ngõ ra (Active-High)** | `13` (`LED_BUILTIN`) | Digital OUT | Heartbeat `1 Hz` |
| | `30` | Digital OUT | LED Đỏ cảnh báo P1 (nháy `4 Hz` khi chưa ACK, sáng đứng khi đã ACK) |
| | `31` | Digital OUT | LED Xanh trạng thái CAN (sáng đứng khi OK, nháy `4 Hz` khi lỗi bus) |
| | `32` | Digital OUT | Còi Buzzer P1 (`200 ms` ON / `300 ms` OFF) |

---

## 2. Biên Dịch & Nạp Firmware

### Cách 1: Bằng `arduino-cli`
```powershell
arduino-cli compile --fqbn arduino:avr:mega e:\Project\hmi-automotive\arduino_cluster
arduino-cli upload -p COM3 --fqbn arduino:avr:mega e:\Project\hmi-automotive\arduino_cluster
```
*(Thay `COM3` bằng cổng COM thực tế của Arduino Mega 2560 trong Device Manager).*

### Cách 2: Bằng Arduino IDE
1. Mở file `arduino_cluster/arduino_cluster.ino`.
2. Chọn **Tools → Board → Arduino Mega or Mega 2560** (`Processor: ATmega2560`).
3. Chọn đúng cổng **Port (`COMx`)** rồi bấm **Upload**.

### Kiểm tra nhanh qua Serial Monitor (`115200 baud`)
- Gõ `s` để in trạng thái hiện tại (`spd`, `rpm`, `temp`, `fuel`, `gear`, `alert`, `canFault`).
- Gõ `g` để chuyển số `P → R → N → D → P` từ bàn phím.
- Gõ `a` để gửi ACK tắt còi cảnh báo P1.

---

## 3. Giao Thức CAN Classic 500 kbps

| CAN ID | Chiều | Chu kỳ | Nội dung |
| :---: | :---: | :---: | :--- |
| `0x100` | Mega → Pi 4 | `50 ms` | `speed_x10` (u16 LE), `rpm` (u16 LE), `coolant+40`, `fuel%`, `batt_x10`, `gear[1:0] \| alive[7:4]` |
| `0x101` | Mega → Pi 4 | `50 ms` + tức thì | `telltale_flags`, `doors_mask`, `alert_mask`, `ack_mask` |
| `0x102` | Mega → Pi 4 | `200 ms` | `tpms_fl/fr/rl/rr` (0.5 PSI), `tpms_status` (2-bit/bánh) |
| `0x200` | Pi 4 → Mega | Sự kiện | `0x01` ACK Alert, `0x02` Set Rate, `0x03` Set/Clear Sim Override, `0x04` Ping |
