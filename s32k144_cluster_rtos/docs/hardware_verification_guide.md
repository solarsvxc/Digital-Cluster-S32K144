# Kịch Bản Kiểm Chứng Phần Cứng & Bring-up (S32K144EVB + MCP2515 CAN 500 kbps)

Tài liệu này cung cấp quy trình kiểm chứng 4 bước thuộc **Phase 5** sau khi tạo project trong S32DS theo `s32_config_tools_checklist.md` và chép mã nguồn `s32k144_cluster_rtos/src/` vào project.

---

## Bước 1: Kiểm Chứng Build, Linker `.map` & FreeRTOS Heap

### 1.1 Kiểm chứng tự động offline (Host TDD + NXP ARM GCC 11.4)
Chạy script kiểm chứng tại máy phát triển:
```powershell
powershell -ExecutionPolicy Bypass -File s32k144_cluster_rtos\tests\run_verification.ps1
```
- **Kỳ vọng:**
  - Tất cả 4 bộ unit test (`test_can_protocol`, `test_alert_logic`, `test_vehicle_state`, `test_task_logic`) đạt `PASS` với `-Wall -Wextra -Werror`.
  - Trình biên dịch `arm-none-eabi-gcc` 11.4 biên dịch thành công file `.elf` (`0 error`, `0 warning`), ánh xạ đúng `SVC_Handler`, `PendSV_Handler`, `SysTick_Handler` và đặt `ucHeap` (`0x3000 = 12,288 B`) nằm gọn trong bank SRAM của S32K144.

### 1.2 Kiểm chứng trong S32DS (`Debug_FLASH`)
1. Build cấu hình `Debug_FLASH` → xác nhận **`0 errors, 0 warnings`**.
2. Mở `Debug_FLASH/s32k144_cluster_rtos.map`:
   - Tìm `ucHeap`: kích thước `0x3000` (`12,288` bytes) nằm trọn trong vùng SRAM (`m_data` `32 KB` hoặc `m_data_2` `28 KB`), không tràn qua `__StackLimit`.
3. Nạp code và đặt breakpoint tại dòng `vTaskStartScheduler()` trong `main.c`:
   - Mở tab **Expressions** trong S32DS Debugger, thêm `xPortGetFreeHeapSize()`.
   - Sau khi `VehicleState_Init()` và `App_CreateAllTasks()` tạo đủ IPC + 7 task: xác nhận `xPortGetFreeHeapSize() > 5120` (> `5 KB` dự phòng an toàn).
   - Đặt thêm breakpoint bên trong `DigitalInTask`, dừng CPU 5 giây và bấm **Resume (F8)**: xác nhận MCU **không** bị Watchdog reset nhờ `opMode.debug = false`.

---

## Bước 2: Kiểm Chứng Ngoại Vi Độc Lập Trên S32K144EVB

> *(Bước này có thể test ngay với cáp USB OpenSDA trước khi đấu bus CAN).*

1. **Heartbeat OS:**
   - Quan sát LED xanh lá **`PTD16`**: nháy đều đặn **`1 Hz`** (`500 ms` sáng / `500 ms` tắt).
2. **4 kênh biến trở `ADC0` (`AnalogInTask` `20 ms`, lọc IIR `alpha = 0.25`):**
   - Mở **Live Expressions** theo dõi `s_vehicleState` trong `vehicle_state.c`:
     - Vặn `RV1` trên board (`PTC14` / `ADC0_SE12`) → `speed_x10` chạy mượt từ `0` đến `2400` (`0.0 – 240.0 km/h`).
     - Vặn biến trở `J4-05` (`PTB0` / `ADC0_SE4`) → `rpm` chạy mượt `0 – 8000`.
     - Vặn biến trở `J4-07` (`PTB1` / `ADC0_SE5`) → `coolant_temp_c` chạy mượt `50 – 130 °C`.
     - Vặn biến trở `J4-09` (`PTA6` / `ADC0_SE2`) → `fuel_pct` chạy mượt `0 – 100 %`.
3. **Nút bấm & 6 công tắc (`DigitalInTask` `10 ms`, debounce `30 ms`):**
   - Bấm **`SW2` (`PTC12`)** từng nhịp: `s_vehicleState.gear` chuyển đúng thứ tự **`P (0) → R (1) → N (2) → D (3) → P (0)`**, không nhảy kép do dội phím.
   - Nối lần lượt `PTB8`, `PTB9`, `PTB10`, `PTB11`, `PTD5`, `PTD3` xuống `GND`: các cờ tương ứng bật `true`; riêng `PTD3` bật cả `door_alert = true` và `doors_mask = 0x01` (`FL`).
4. **Cảnh báo khẩn cấp cục bộ P1, Còi Buzzer & Nút `SW3` ACK (`AlertTask`):**
   - Vặn biến trở nhiệt độ lên **`coolant_temp_c >= 115 °C`**:
     - `alert_mask` bật bit `0` (`0x01`).
     - LED đỏ **`PTD15`** nháy nhanh **`4 Hz`**, còi **`PTE0` (`J3-06`)** kêu bíp ngắt quãng (`200 ms` ON / `300 ms` OFF).
   - Bấm nút **`SW3` (`PTC13`)**:
     - `ack_mask` lên `0x01`, còi **`PTE0` tắt ngay**, LED đỏ **`PTD15` chuyển sang sáng cố định** (nhắc lỗi vẫn còn hiện hữu).
   - Hạ nhiệt độ xuống `< 115 °C`: cả LED đỏ và `ack_mask` tự về `0`.
   - Tăng nhiệt độ lại `>= 115 °C`: còi **`PTE0` tự động kêu lại**.

---

## Bước 3: Kiểm Chứng Giao Tiếp CAN Classic 500 kbps Với MCP2515

### 3.1 Kiểm tra phần cứng trước khi cấp điện
- [ ] Cấp nguồn **12V DC ngoài** vào jack tròn trên S32K144EVB (`J107` ở vị trí `1-2`) để kích hoạt transceiver `UJA1169`.
- [ ] Đấu chéo đúng chuẩn `J13 CANH ↔ MCP2515 CANH`, `J13 CANL ↔ MCP2515 CANL`, nối chung `GND` nếu cần tham chiếu.
- [ ] Có đủ **2 điện trở đầu cuối `120 Ω`** ở hai đầu đường dây (đo điện trở giữa `CANH` và `CANL` khi tắt nguồn đạt **`~60 Ω`**).
- [ ] Cấu hình MCP2515 ở tốc độ **`500 kbps`**, Standard 11-bit ID (lưu ý chọn đúng tần số thạch anh `8 MHz` hoặc `16 MHz` trên module MCP2515).

### 3.2 Kiểm tra chiều TX (`S32K144 → MCP2515`)
Trên đầu thu MCP2515 (ví dụ `candump can0` trên Linux/Raspberry Pi hoặc Serial Monitor đọc MCP2515):
1. **Frame `0x100` (`POWERTRAIN_STATUS`, chu kỳ `50 ms`):**
   - Ví dụ ở trạng thái mặc định (`0 km/h`, `0 RPM`, `88 °C`, `72 %`, `13.8 V`, số `P`):
     `100#0000000080488A00`, `100#0000000080488A10`, `100#0000000080488A20` ...
   - Xác nhận nibble cao của Byte 7 (`alive_counter`) tăng đều `0..F` rồi quay về `0`.
2. **Frame `0x101` (`BODY_TELLTALES`, chu kỳ `50 ms` + tức thì `< 15 ms`):**
   - Gạt bất kỳ công tắc nào trên `J1` hoặc bấm `SW2`: xác nhận gói `0x101` xuất hiện ngay lập tức trên bus mà không trễ tới chu kỳ tiếp theo.
3. **Frame `0x102` (`TPMS_PRESSURE`, chu kỳ `200 ms`):**
   - Mặc định: `102#4242404000000000` (`0x42 = 66 → 33.0 PSI`, `0x40 = 64 → 32.0 PSI`, `tpms_status = 0x00` Normal).

### 3.3 Kiểm tra chiều RX (`MCP2515 → S32K144`, ID `0x200`)
Gửi lần lượt các frame 8-byte sau tới ID **`0x200`**:

| Mục đích kiểm thử | Payload Hex (`0x200#...`) | Kết quả kỳ vọng trên S32K144 |
| :--- | :--- | :--- |
| **1. Ping liên kết** | `04 00 00 00 00 00 00 00` | `last_rx_tick` cập nhật, LED xanh dương `PTD0` sáng ổn định khi CAN đang truyền nhận bình thường |
| **2. Giả lập xì lốp sau trái (`21.0 PSI = 42`)** | `03 03 2A 00 00 00 00 00` | Frame `0x102` báo `B2=0x2A`, `B4=0x20` (RL Critical); `0x101` bật `alert_mask` bit 3 (`0x08`); còi `PTE0` kêu + LED đỏ nháy `4 Hz` |
| **3. ACK tắt còi từ màn hình Cluster** | `01 FF 00 00 00 00 00 00` | Còi `PTE0` tắt ngay, LED đỏ sáng đứng, `0x101` báo `ack_mask = 0x08` |
| **4. Đổi chu kỳ gửi `0x100`/`0x101` sang `200 ms`** | `02 C8 00 00 00 00 00 00` | Khoảng cách giữa các gói `0x100` giãn thành `200 ms`; Watchdog vẫn hoạt động bình thường không reset |
| **5. Xóa giả lập (`CLEAR_SIM`)** | `03 FF 00 00 00 00 00 00` | Áp suất lốp RL về `64` (`32.0 PSI`), hết lỗi P1, tắt LED đỏ; các kênh biến trở đọc lại bình thường |

---

## Bước 4: Kiểm Chứng Tự Phục Hồi Bus-Off & Watchdog Phần Cứng

1. **Rút dây CAN & Auto Bus-Off Recovery (`BOFFREC = 0`):**
   - Khi hệ thống đang chạy, tháo tạm đầu dây `J13 CANH/CANL`:
     - Mailbox TX quá hạn `20 ms` được `FlexCAN_Ip_AbortTransfer()` giải phóng, cờ `can_bus_fault = true`.
     - LED xanh dương **`PTD0`** chuyển sang nháy nhanh **`4 Hz`** báo lỗi đường truyền.
     - LED xanh lá **`PTD16`** vẫn nháy `1 Hz`, nút bấm và cảnh báo P1 cục bộ vẫn phản hồi bình thường (không treo task).
   - Cắm lại dây `J13 CANH/CANL`:
     - `FlexCAN0` tự phục hồi truyền nhận, `can_bus_fault` tự xóa về `false`, MCP2515 nhận lại đầy đủ `0x100`/`0x101`/`0x102`.
2. **Kiểm chứng Hardware Watchdog (`Wdog_Ip` `2000 ms`):**
   - Trong phiên chạy không gắn halt (hoặc dùng biến test trong GDB gọi `vTaskSuspend(g_analogTaskHandle)` rồi tháo debugger / cho chạy tự do):
   - Sau `3` chu kỳ giám sát của `SupervisorTask` (`1500 ms` không nhận `WDOG_BIT_ANALOG_IN`), `SupervisorTask` ngừng gọi `Wdog_Ip_Service(0U)`.
   - Xác nhận phần cứng `WDOG0` tự động **reset lại MCU trong vòng `<= 2.0 giây`**, hệ thống khởi động lại sạch sẽ về số `P`.
