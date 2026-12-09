# Kế Hoạch Viết Báo Cáo Đồ Án Chuyên Ngành 2

- **Trường:** Đại học Công nghệ Thông tin và Truyền thông Việt – Hàn (VKU)
- **Khoa:** Kỹ thuật Máy tính và Điện tử
- **Học phần:** Đồ án Chuyên ngành 2
- **Tên đề tài:** Thiết kế và triển khai hệ thống màn hình đồng hồ lái kỹ thuật số ô tô (Digital Instrument Cluster) trên S32K144 và Qt 6 HMI
- **Sinh viên thực hiện (nhóm):**
  1. Nguyễn Nguyên Dương — MSV: `23CE017` — Email: `duongnn.23ce@vku.udn.vn`
  2. Lê Anh Trường — MSV: `23CE068` — Email: `truongla.23ce@vku.udn.vn`
- **Giảng viên hướng dẫn:** TS. Vương Công Đạt
- **Địa điểm & Thời gian:** Đà Nẵng, năm 2026 (tháng 12/2026)
- **Định hướng độ dài:** Khoảng **22 – 25 trang** phần nội dung chính (Chương 1 – Chương 5), chưa tính các trang thủ tục đầu, danh mục và Phụ lục mã nguồn.

---

## 1. Các Nguyên Tắc Thống Nhất Trước Khi Viết

1. **Khung kết cấu kết hợp (Hybrid VKU Form + Đề cương 5 chương):**
   - **Thủ tục đầu & cuối (theo form mẫu VKU):** Trang bìa → Lời cảm ơn (văn phong nhóm `"chúng em"`) → Nhận xét của Giảng viên hướng dẫn → Mục lục → Danh mục bảng biểu → Danh mục hình ảnh → Lời nói đầu → Tổng quan đề tài → *(5 chương nội dung)* → Tài liệu tham khảo → Phụ lục.
   - **Nội dung chính (theo đề cương 5 chương):** Chương 1 (Tổng quan về đề tài) → Chương 2 (Cơ sở lý thuyết) → Chương 3 (Thiết kế hệ thống) → Chương 4 (Xây dựng mô hình và thực nghiệm) → Chương 5 (Kết quả và kết luận).
2. **Phạm vi kỹ thuật trọng tâm:**
   - **Khối ECU thu thập & xử lý thời gian thực (`s32k144_cluster_rtos/`):** NXP S32K144EVB-Q100, FreeRTOS 10.5.1, S32K1 RTD 2.0.0+ (`_Ip` layer), giao tiếp CAN Classic 2.0A @ 500 kbps (`FlexCAN0` + `UJA1169`).
   - **Khối hiển thị Digital Instrument Cluster trên Raspberry Pi 4 (`qt-hmi/`):** Raspberry Pi 4 chạy Raspberry Pi OS, gắn module **MCP2515** qua giao tiếp **SPI** (cấu hình **SocketCAN `can0` @ 500 kbps**), chạy ứng dụng **Qt 6.5+ HMI** (QML, `QtQuick.Shapes`, 11 icon vector `.svg` chuẩn ISO-2575, `TelemetryStore.qml` + bộ máy cảnh báo P1/P2/P3, cùng `S32K144SerialBridge` và chế độ giả lập cục bộ có sẵn trong mã nguồn).
   - **Phiên bản Web (`front-end/`):** Chỉ nhắc ngắn gọn ở Chương 1 / Chương 3 như bước nguyên mẫu giao diện tiền nhiệm (prototype thiết kế UI & design tokens) trước khi port sang Qt 6 trên Raspberry Pi 4, không đi sâu triển khai.
3. **Mô tả đúng kiến trúc liên kết và thực trạng mã nguồn:**
   - **Kiến trúc phần cứng mục tiêu:** Node ECU `S32K144EVB-Q100` truyền/nhận bus CAN Classic 500 kbps (`0x100`, `0x101`, `0x102`, `0x200` qua `UJA1169`) nối tới **Raspberry Pi 4 + MCP2515 (SPI / SocketCAN `can0`)** chạy `Qt 6 HMI`.
   - **Thực trạng mã nguồn `qt-hmi/` hiện tại:** Giao diện QML (`PowertrainZone.qml`, `DriveTPMSZone.qml`, `TelltaleBar.qml`, `AlertBanner.qml`), `TelemetryStore.qml` (15 tín hiệu + `AlertEngine` P1/P2/P3) và `S32K144SerialBridge` (`QSerialPort`) đã hoàn thiện; lớp adapter/gateway đọc từ SocketCAN `can0` (hoặc `QCanBus`/SocketCAN → `TelemetryStore.qml`) được mô tả rõ trong thiết kế & thực nghiệm tích hợp trên Pi 4.
4. **Tính trung thực số liệu kiểm chứng:**
   - Trình bày rõ các kết quả đã xác minh thực tế từ mã nguồn/công cụ:
     - **Host Unit Tests (`s32k144_cluster_rtos/tests/`):** `4/4 PASS` với `gcc -std=c99 -Wall -Wextra -Werror` (`test_can_protocol`, `test_alert_logic`, `test_vehicle_state`, `test_task_logic`).
     - **Cross-compile ARM Cortex-M4F (`arm-none-eabi-gcc` 11.4 + FreeRTOS + `heap_4.c`):** tạo thành công `s32k144_cluster_rtos.elf` (`text = 15268 B`, `data = 1068 B`, `bss = 16072 B`, `ucHeap = 12 KB`).
     - **Qt 6 HMI (`qt-hmi/`):** chạy kiểm chứng giao diện `1440×856`, căn chỉnh layout 2 vùng, `TelltaleBar`, `AlertBanner`, phản ứng phím tắt giả lập (`1–4`, `B`, `[`, `]`, `H`).
   - Phần nạp board thật **S32K144EVB-Q100** và đấu nối **MCP2515 / CAN bus 12V** hiện ở trạng thái chờ đo thực tế (`Pending Hardware`): báo cáo sẽ trình bày kịch bản đo chi tiết theo `hardware_verification_guide.md` và đặt khung bảng/placeholder ảnh để điền số liệu đo thật ngay khi hoàn tất đấu nối.

---

## 2. Cấu Trúc Chi Tiết & Phân Bổ Dung Lượng (Dự kiến 22 – 25 trang)

### A. Phần Thủ Tục Đầu (Không tính vào 22–25 trang nội dung chính)
1. **Trang bìa:** Mẫu VKU chuẩn (Đồ án Chuyên ngành 2, tên đề tài, SV nhóm, GVHD TS. Vương Công Đạt, Đà Nẵng, năm 2026).
2. **Lời cảm ơn:** Văn phong nhóm (`"chúng em"`), cảm ơn Ban Giám hiệu VKU, quý thầy cô Khoa KTMT&ĐT và TS. Vương Công Đạt.
3. **Nhận xét của Giảng viên hướng dẫn:** Khung dòng kẻ chuẩn theo form mẫu.
4. **Mục lục / Danh mục bảng biểu / Danh mục hình ảnh:** Lập tự động theo số bảng & hình của 5 chương.
5. **Lời nói đầu:** Dẫn nhập xu hướng buồng lái số (Digital Cockpit) trên ô tô hiện đại, động lực kết hợp MCU chuẩn ô tô (NXP S32K144 + FreeRTOS + CAN) với công cụ đồ họa công nghiệp (Qt 6 QML), tóm tắt phạm vi báo cáo.
6. **Tổng quan đề tài (tóm tắt đề cương theo form mẫu):**
   - Tên đề tài; Lý do chọn đề tài; Mục tiêu và nhiệm vụ nghiên cứu; Mô tả tổng thể hệ thống; Đối tượng và phạm vi nghiên cứu; Phương pháp nghiên cứu; Kế hoạch thực hiện.

---

### B. Phần Nội Dung Chính (5 Chương — Mục tiêu 22 – 25 trang)

#### Chương 1. Tổng Quan Về Đề Tài (~3 trang)
- **1.1. Đặt vấn đề và bối cảnh ứng dụng:** Sự chuyển dịch từ cụm đồng hồ cơ (Analog Gauge) sang màn hình đồng hồ kỹ thuật số (Digital Instrument Cluster) trong ô tô hiện đại; yêu cầu về độ tin cậy thời gian thực (ECU) và khả năng quan sát nhanh, chống chói (HMI).
- **1.2. Hiện trạng và các giải pháp tham khảo:** So sánh nhanh giữa cụm đồng hồ bare-metal đơn luồng với hệ thống phân tầng ECU chạy RTOS + bus CAN kết hợp giao diện Qt 6.
- **1.3. Mục tiêu, đối tượng và phạm vi thực hiện:**
  - Tổng hợp **15 tín hiệu xe** (9 tín hiệu gốc + 4 nhóm mở rộng: Số `P/R/N/D` & `EPB`, Nhiên liệu/Quá nhiệt, Cảnh báo phân tầng `P1/P2/P3`, `TPMS` 4 lốp).
  - Nêu rõ vai trò tiền nhiệm của bản nguyên mẫu Web (`front-end/`) trong việc chốt Design Tokens và chuẩn hóa kiến trúc trước khi triển khai trọng tâm trên **S32K144 + FreeRTOS + CAN** và **Qt 6 HMI**.
- **1.4. Phương pháp nghiên cứu & Quy trình phát triển:** Nghiên cứu tài liệu chuẩn NXP/FreeRTOS/ISO-2575; thiết kế theo đặc tả (`spec-driven`) và kiểm thử đơn vị hướng kiểm thử (`TDD`) kết hợp biên dịch chéo và kiểm chứng trực quan trên Qt 6.

#### Chương 2. Cơ Sở Lý Thuyết (~5 trang)
- **2.1. Vi điều khiển ô tô NXP S32K144 và bộ driver RTD:**
  - Kiến trúc ARM Cortex-M4F (80 MHz, 512 KB Flash, 64 KB SRAM, FPU), các ngoại vi chính (`ADC0` 12-bit, `FlexCAN0`, `PORT/GPIO`, `WDOG`, `Clock_Ip`).
  - Đặc điểm bo mạch `S32K144EVB-Q100` và bộ thu phát nguồn/CAN tích hợp `SBC UJA1169`.
  - Tầng driver `S32K1 RTD 2.0.0+` (`_Ip` non-AUTOSAR) và công cụ cấu hình `S32 Configuration Tools`.
- **2.2. Hệ điều hành thời gian thực FreeRTOS 10.5.1:**
  - Nguyên lý lập lịch ưu tiên có trưng dụng (*Preemptive Priority Scheduling*), quản lý bộ nhớ `heap_4`.
  - Cơ chế đồng bộ & truyền thông liên tác vụ (IPC): `Mutex` (`g_stateMutex`), `Queue`, `EventGroup` (`g_wdogEvents`), `Task Notification` và bảo vệ vùng găng (`BASEPRI` / `configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY`).
- **2.3. Giao thức truyền thông CAN Classic 2.0A:**
  - Cấu trúc khung dữ liệu Standard 11-bit ID (`DLC = 8` bytes), cơ chế phân xử bus, phát hiện lỗi, trạng thái *Bus-Off* và tự phục hồi (`BOFFREC = 0`).
  - Tính toán Bit Timing ở tốc độ **500 kbps** (16 Time Quanta/bit, Sample Point `81.25%`) và kết nối vật lý với `MCP2515` + điện trở đầu cuối `120 Ω`.
- **2.4. Nền tảng phần cứng Raspberry Pi 4, bộ điều khiển CAN MCP2515 và Qt 6 / QML (ISO-2575):**
  - Kiến trúc máy tính nhúng **Raspberry Pi 4** chạy Raspberry Pi OS (Linux), kết nối module **MCP2515** qua giao tiếp **SPI** và cấu hình nhân **SocketCAN (`can0` @ 500 kbps)**.
  - Kiến trúc tách lớp Qt 6 QML UI (`QtQuick.Shapes`, SVG vector) – Singleton `TelemetryStore` – Backend C++ (`QSerialPort` / SocketCAN bridge, `Q_INVOKABLE`, Signals/Slots).
  - Nguyên tắc thiết kế HMI ô tô: nền tối chống chói (`#06090f`), màu cảnh báo chuẩn ISO (Emerald/Amber/Crimson), số `tabular-nums`, phân tầng cảnh báo `P1/P2/P3`.

#### Chương 3. Thiết Kế Hệ Thống (~6 – 7 trang)
- **3.1. Kiến trúc tổng thể hệ thống:**
  - Sơ đồ khối toàn hệ thống: Tín hiệu phần cứng (biến trở `ADC0`, công tắc, nút nhấn EVB) → Node ECU `S32K144` (FreeRTOS 7 task + đánh giá P1 cục bộ) → Bus CAN Classic 500 kbps (`UJA1169` ↔ `MCP2515`) → **Raspberry Pi 4** (`SPI` + `SocketCAN can0`) → `Qt 6 HMI` (`TelemetryStore.qml` + `S32K144SerialBridge` → Giao diện 2 vùng + `TelltaleBar` + `AlertBanner`).
- **3.2. Thiết kế phần cứng và phân bổ chân (S32K144EVB-Q100 & Raspberry Pi 4 + MCP2515):**
  - Phía ECU `S32K144EVB-Q100` (cấu hình **Hybrid 15 tín hiệu**): 4 kênh `ADC0` (`PTC14/RV1`, `PTB0`, `PTB1`, `PTA6`), 2 nút nhấn EVB (`PTC12/SW2`, `PTC13/SW3`), 6 công tắc gắn ngoài trên `J1` (`PTB8..PTB11`, `PTD5`, `PTD3`), đầu ra cảnh báo cục bộ (`PTD15` Red LED, `PTE0` Buzzer) và LED trạng thái (`PTD16`, `PTD0`).
  - Danh sách chân dành riêng cần tránh (`SWD/JTAG`, `LPSPI1` cho `UJA1169`) và lưu ý nguồn ngoài `12V DC` để kích hoạt transceiver CAN.
  - Phía Cluster **Raspberry Pi 4 + MCP2515**: sơ đồ nối chân SPI (`MOSI`, `MISO`, `SCLK`, `CS0`, `INT`, nguồn `3.3V`/`5V` tách mức logic an toàn cho Pi 4) và điện trở đầu cuối `120 Ω` hai đầu đường dây `CANH/CANL`.
- **3.3. Thiết kế kiến trúc phần mềm nhúng (FreeRTOS & IPC):**
  - Bảng cấu hình Clock (`SPLL 160 MHz` → `CORE_CLK 80 MHz`, `BUS_CLK 40 MHz`, `SOSCDIV2 8 MHz`).
  - Thiết kế **7 Task** cùng mức ưu tiên (`1..5`), chu kỳ (`10 ms`, `20 ms`, `50 ms`, `500 ms`), kích thước Stack và vai trò từng task: `SupervisorTask`, `CanRxTask`, `CanTxTask`, `DigitalInTask`, `AnalogInTask`, `AlertTask`, `StatusLedTask`.
  - Lưu đồ dữ liệu qua `VehicleState_t` (`g_stateMutex`), cơ chế `override_mask` (phục vụ ghi đè TPMS/ắc quy/tín hiệu kiểm thử từ CAN RX), lọc nhiễu IIR bậc 1 (`alpha = 0.25`) và chống dội phím `30 ms`.
  - Cơ chế an toàn dự phòng: đánh giá 7 lỗi P1 cục bộ (`AlertLogic_EvaluateP1`) kích hoạt còi/LED độc lập với màn hình HMI, và giám sát treo task qua `Wdog_Ip` (`2000 ms`, yêu cầu đủ 6 bit heartbeat).
- **3.4. Thiết kế giao thức truyền thông CAN & cầu nối dữ liệu HMI:**
  - Bảng đặc tả chi tiết 4 khung CAN Classic 500 kbps (Little-Endian, `DLC = 8`):
    - `0x100` (*Powertrain Fast*, chu kỳ mặc định `50 ms`): Speed (`x10`), RPM, Coolant (`+40`), Fuel, Gear/EPB, Alive Counter.
    - `0x101` (*Telltales & Local P1*, chu kỳ `200 ms` + gửi tức thì khi đổi trạng thái): xi-nhan, Hazard, cửa, dây an toàn, `active_p1_mask`, `ack_p1_mask`.
    - `0x102` (*TPMS & Battery*, chu kỳ `500 ms`): 4 bánh xe (`x2` PSI), trạng thái lốp 2-bit, điện áp ắc quy (`x10`).
    - `0x200` (*Cluster Command RX*): `CMD_ACK_ALERT` (`0x01`), `CMD_SET_RATE` (`0x02`, `20..1000 ms`), `CMD_SET_SIM` (`0x03`), `CMD_PING` (`0x04`).
  - Giao diện cầu nối phía Qt 6 (`S32K144SerialBridge` đọc `QSerialPort` `115200 bps` 8N1 theo dòng JSON kết hợp với cấu trúc dữ liệu chuẩn hóa trên `TelemetryStore.qml`).
- **3.5. Thiết kế giao diện Qt 6 HMI & Bộ máy cảnh báo (`AlertEngine`):**
  - Thiết kế hệ thống **Design Tokens** (`Theme.qml`: 9 mã màu, typography `Barlow` + `JetBrains Mono`).
  - Tổ chức bố cục 2 vùng trên khung `1440×856`:
    - Trên cùng: `TelltaleBar` (xi-nhan, 9 đèn báo ISO SVG) + `AlertBanner` (hiển thị ưu tiên P1/P2/P3 và nút `Xác nhận`).
    - Cột trái (`PowertrainZone`): Vòng tua RPM 270° (`Redline >= 6500`), 6 cục nhiên liệu rời (`E–F`), chỉ số nhiệt độ nước làm mát và điện áp ắc quy.
    - Cột phải (`DriveTPMSZone`): Tốc độ (`0–240 km/h`), sơ đồ xe từ trên xuống (`TPMS` 4 bánh hỗ trợ đổi `PSI/BAR` + trạng thái 4 cửa `OK`/`OPEN`), thanh chọn số `P/R/N/D` & Phanh đỗ (`EPB`).
  - Bảng ngưỡng cảnh báo 3 cấp **P1 (Đỏ) / P2 (Hổ phách) / P3 (Cyan)** đồng bộ 1:1 giữa `alert_logic.h` và `TelemetryStore.qml`.

#### Chương 4. Xây Dựng Mô Hình Và Thực Nghiệm (~5 – 6 trang)
- **4.1. Môi trường phát triển và công cụ xây dựng:**
  - Firmware: S32 Design Studio `3.5 / 3.6`, `S32K1 RTD 2.0.0+`, `FreeRTOS 10.5.1`, `arm-none-eabi-gcc 11.4`, `MinGW GCC 13.1` (cho TDD host).
  - Cluster Host (**Raspberry Pi 4**): Raspberry Pi OS (Linux), driver kernel **SocketCAN (`mcp251x` / `can0` @ 500 kbps)**, `can-utils` (`candump`, `cansend`), Qt `6.5+` (`QtQuick`, `QtQuickControls2`, `QtSerialPort`), `CMake 3.21+`, Qt Design Studio / Qt Creator.
- **4.2. Xây dựng và cấu hình Firmware S32K144 (`s32k144_cluster_rtos/`):**
  - Tóm tắt các bước cấu hình trên S32 Configuration Tools (`s32_config_tools_checklist.md`): `Clock_Ip`, `Port_Ci_Port_Ip`, `Adc_Ip`, `FlexCAN_Ip`, `IntCtrl_Ip` (priority `6 >= 5`), `Wdog_Ip`.
  - Trình bày cấu trúc module mã nguồn (`src/` và `src/tasks/`) và các điểm xử lý kỹ thuật quan trọng (bọc critical section cho `IP_PTD->PDOR` qua `App_WritePinAtomic`, re-arm `MB3` trong `Can0_Callback`, xử lý Bus-Off, đồng bộ `tx_period_ms`).
- **4.3. Triển khai Raspberry Pi 4 (SocketCAN + MCP2515) và ứng dụng Qt 6 HMI (`qt-hmi/`):**
  - Cấu hình `SPI` + Device Tree Overlay (`dtoverlay=mcp2515-can0`) và kích hoạt giao diện `can0` (`500 kbps`) trên Raspberry Pi 4.
  - Tổ chức dự án Qt 6 (`CMakeLists.txt`, `hmi-automotive.qrc`, modules `HmiTheme`, `HmiTelemetry`, `content/components/`), các thành phần QML tùy biến (`PowertrainZone.qml`, `DriveTPMSZone.qml`, `IsoIcon.qml` với 11 file `.svg`) và cơ chế nạp dữ liệu (`TelemetryStore.qml` / `S32K144SerialBridge` / adapter `can0` trên Pi 4).
- **4.4. Phương pháp thực nghiệm và các kịch bản kiểm thử:**
  - **Thực nghiệm 1 — Kiểm thử đơn vị (Host TDD) & Biên dịch chéo Firmware:** Mô tả 4 bộ test (`test_can_protocol`, `test_alert_logic`, `test_vehicle_state`, `test_task_logic`) và script `tests/run_verification.ps1`.
  - **Thực nghiệm 2 — Kiểm chứng giao diện & logic cảnh báo trên Qt 6 HMI (`1440×856`):** Các kịch bản kiểm thử trạng thái mặc định, quá nhiệt động cơ (`>= 115°C`), nhiên liệu thấp (`<= 7%`), xịt lốp (`< 26 PSI`), kéo phanh tay khi xe chạy (`EPB + speed > 0`), mở cửa khi vào số `D/R`, chuyển đổi `PSI/BAR` và nút `Xác nhận` cảnh báo P2 trên màn hình chạy Qt 6.
  - **Thực nghiệm 3 — Kịch bản kiểm chứng phần cứng S32K144EVB ↔ Raspberry Pi 4 + MCP2515 (`hardware_verification_guide.md`):** Quy trình 4 bước (Nạp `Debug_FLASH` & kiểm tra SWD/Heartbeat → Test `ADC0`/debounce/Buzzer/SW3 ACK → Test `CAN Classic 500 kbps` giữa `FlexCAN0` và `SocketCAN can0` bằng `candump`/`cansend` + Qt 6 trên Pi 4 → Test `Bus-Off Recovery` & `WDOG Reset`). *(Ghi chú rõ phần chờ đo đạc/chụp ảnh trên phần cứng thật).*

#### Chương 5. Kết Quả Và Kết Luận (~3 trang)
- **5.1. Kết quả đạt được (đã kiểm chứng):**
  - Bảng tổng hợp kết quả Host Unit Test (`4/4 PASS`, `0` warning với `-Wall -Wextra -Werror`).
  - Bảng thống kê tài nguyên bộ nhớ biên dịch cho ARM Cortex-M4F (`s32k144_cluster_rtos.elf`: `text = 15268 B`, `data = 1068 B`, `bss = 16072 B`, tổng Flash ~`16.3 KB / 512 KB`, SRAM tĩnh + `ucHeap 12 KB` nằm gọn trong `m_data` 32 KB).
  - Kết quả vận hành thực tế của giao diện Qt 6 HMI (hiển thị mượt ở `1440×856`, không chồng lấn chữ/icon, đồng bộ chính xác logic cảnh báo đa lỗi P1/P2/P3 và phím tắt điều khiển).
  - Khung bảng kết quả đo thực tế phần cứng S32K144EVB ↔ Raspberry Pi 4 (`MCP2515` `can0`) để điền khi hoàn tất bench test.
- **5.2. Đánh giá hệ thống (Ưu điểm và Hạn chế):**
  - *Ưu điểm:* Kiến trúc tách lớp sát với xe thật (ECU RTOS + Bus CAN 500 kbps + Cluster nhúng trên Raspberry Pi 4 chạy Qt 6), có Watchdog & cảnh báo P1 dự phòng cục bộ, khung CAN chuẩn hóa đồng bộ ngưỡng 1:1 với HMI, giao diện chuẩn buồng lái ISO-2575.
  - *Hạn chế:* Phần đo đạc thực tế trên cặp phần cứng S32K144EVB ↔ Raspberry Pi 4 + MCP2515 cần hoàn thiện thêm ở phòng lab; lớp cầu nối trong `qt-hmi` hiện tại dùng `S32K144SerialBridge` (`QSerialPort`), cần hoàn thiện/chuẩn hóa thêm module đọc trực tiếp SocketCAN `can0` (`QCanBus` / socket Linux) ngay trong C++ của `qt-hmi`.
- **5.3. Kết luận và Hướng phát triển:**
  - Tóm tắt mức độ hoàn thành các mục tiêu đề ra ban đầu của đồ án.
  - Hướng phát triển: (1) Tích hợp trực tiếp `QCanBus` (`socketcan`) trong `qt-hmi` trên Raspberry Pi 4 thay cho cầu nối trung gian; (2) Bổ sung hiển thị dẫn đường (Turn-by-Turn Navigation) và kết nối cảm biến thực trên xe mô hình; (3) Mở rộng sang CAN FD và chuẩn hóa cấu hình qua file DBC.

---

### C. Phần Thủ Tục Cuối (Theo Form Mẫu VKU)
- **Tài liệu tham khảo:** Tài liệu chính thức từ NXP (S32K144 Reference Manual, S32K1 RTD User Guide, AN/EVB Schematic), FreeRTOS Kernel Documentation, Linux SocketCAN & MCP2515 Documentation, Qt 6 Documentation (QML, `QtQuick.Shapes`, `QSerialPort`), chuẩn ký hiệu ISO-2575 & chuẩn CAN 2.0A (Bosch).
- **Phụ lục (Trích lọc mã nguồn tiêu biểu, gọn sạch):**
  - *Phụ lục A:* Cấu trúc gói tin CAN & đóng gói/giải mã (`can_protocol.h`, trích đoạn `can_protocol.c`) và logic đánh giá P1 (`alert_logic.h`).
  - *Phụ lục B:* Kiến trúc điều phối 7 task FreeRTOS (`main.c` phần khởi tạo IPC/Tasks) và trích đoạn `TelemetryStore.qml` + `S32K144SerialBridge.cpp` bên Qt 6.

---

## 3. Danh Mục Sơ Đồ, Bảng Biểu & Ảnh Cần Chuẩn Bị

### Sơ đồ / Hình ảnh tự tạo từ mã nguồn (có thể vẽ bằng Mermaid / Draw.io):
1. Sơ đồ khối tổng thể hệ thống (`S32K144EVB-Q100` ↔ CAN 500 kbps ↔ `MCP2515` + `Raspberry Pi 4` + `Qt 6 HMI`).
2. Sơ đồ phân bổ chân & kết nối phần cứng trên `S32K144EVB-Q100` (Hybrid 15 tín hiệu) và sơ đồ nối SPI `Raspberry Pi 4 ↔ MCP2515`.
3. Sơ đồ kiến trúc đa nhiệm FreeRTOS (7 Task, `g_stateMutex`, `Queue`, `g_wdogEvents`, `WDOG`).
4. Sơ đồ bố cục khung truyền CAN `0x100`, `0x101`, `0x102`, `0x200` (bit/byte layout).
5. Lưu đồ thuật toán đánh giá & phân tầng cảnh báo `P1 / P2 / P3`.

### Hình ảnh chụp thực tế (đặt Placeholder trong báo cáo để nhóm chèn ảnh):
1. Giao diện Qt 6 HMI ở trạng thái hoạt động bình thường (`1440×856`, trên máy tính / Raspberry Pi 4).
2. Giao diện Qt 6 HMI ở các kịch bản cảnh báo (Quá nhiệt động cơ `P1`, Xịt lốp `TPMS` + đổi `PSI/BAR`, Mở cửa khi vào số `D`).
3. Kết quả chạy script `tests/run_verification.ps1` (4/4 Unit Test PASS & thông số `.elf` từ `arm-none-eabi-size`).
4. *(Tùy chọn khi có phần cứng)* Ảnh chụp hệ thống thực tế: `S32K144EVB-Q100` ↔ `MCP2515` ↔ `Raspberry Pi 4` hiển thị Qt 6 HMI và log `candump can0`.

---

## 4. Lộ Trình Thực Hiện Tiếp Theo

1. **Bước 1 — Chốt thông tin còn thiếu:** Nhóm xác nhận tên Thành viên 2 (MSV, Email) và quyết định có bổ sung thêm kết quả test phần cứng thật trước khi nộp hay dùng cấu trúc placeholder chờ đo.
2. **Bước 2 — Soạn thảo toàn văn báo cáo Markdown:** Viết đầy đủ các phần từ Trang bìa đến Phụ lục tại `docs/BAO_CAO_DO_AN_CHUYEN_NGANH_2.md` (~22–25 trang nội dung chính) dựa đúng theo kế hoạch này và mã nguồn thực tế.
3. **Bước 3 — Chèn hình ảnh & xuất định dạng nộp (Word `.docx`):** Chụp ảnh màn hình Qt 6 HMI, xuất sơ đồ Mermaid thành ảnh PNG sắc nét, đồng bộ vào file `.docx` theo đúng chuẩn font `Times New Roman` cỡ `13pt`, giãn dòng `1.5`, đánh số bảng/hình tự động của VKU.
4. **Bước 4 — Rà soát trước khi nộp:** Kiểm tra chính tả, đối chiếu số liệu trong báo cáo với mã nguồn và mục lục/danh mục bảng-hình.
