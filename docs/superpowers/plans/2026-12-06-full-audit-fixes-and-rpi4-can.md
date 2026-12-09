# S32K144 Firmware, Raspberry Pi 4 Qt 6 SocketCAN & Web HMI Remediation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Khắc phục toàn bộ 19 vấn đề từ kiểm định mã nguồn (mục #1–#19), hoàn thiện giao tiếp CAN Classic 500 kbps hai chiều qua `SocketCAN` giữa **NXP S32K144 (`FlexCAN0`)** và **Raspberry Pi 4 (`MCP2515` + Qt 6)**, tối ưu hiển thị/GPU cho Raspberry Pi 4, sửa lỗi logic & thêm bộ unit test cho **Web HMI (`front-end/`)**, và cắt gọn mã nguồn dư thừa.

**Architecture:**
- **S32K144 (`s32k144_cluster_rtos/`)**: Giữ nguyên kiến trúc 7 task FreeRTOS + RTD `_Ip`, bổ sung `OsIf_Init(NULL_PTR)` khi boot, kích phát `0x101` tức thì từ `AlertTask` khi `alert_mask`/`ack_mask` đổi, đổi đèn `PTD0` sang sáng đứng khi CAN hoạt động và nháy `4 Hz` khi lỗi bus, và bổ sung test cho `AlertTask_StepOnce` + `CanRx_ProcessFrame`.
- **Raspberry Pi 4 Qt 6 HMI (`qt-hmi/`)**: Tách codec CAN độc lập nền tảng (`CanClusterCodec`) giải mã `0x100/0x101/0x102` và đóng gói `0x200`; bọc giao tiếp Linux `SocketCAN` (`PF_CAN`, `can0`) qua `QSocketNotifier` trong `S32K144CanBridge` (cộng tùy chọn `SerialPort` có giới hạn buffer 4096 B khi có module); hạ yêu cầu CMake về `Qt6 6.2+` (tương thích Qt `6.4.2` trên Raspberry Pi OS Bookworm), nhúng toàn bộ QML/font vào `.qrc`, thêm nút **Tắt còi** P1 gửi `0x200 CMD_ACK_ALERT`, co giãn khung `1440×856` theo màn hình Pi 4, giảm FBO MSAA trên `IsoIcon` và lượng tử hóa vẽ cung trên VideoCore VI.
- **Web HMI (`front-end/`)**: Sửa merge preset ghi đè `DEFAULT_TELEMETRY`, đồng bộ nhãn/tắt cờ `door_alert`, chặn double-connect Web Serial + giới hạn buffer 4096 B, chặn phím tắt trùng `Ctrl/Alt/Meta` và `autoDrive`, dọn code/CSS chết, và thêm unit test chạy bằng Node.js `node --test`.

**Tech Stack:** C99 / FreeRTOS 10.5.1 / NXP S32K1 RTD (`_Ip`), C++17 / Qt Quick 6.2+ (tương thích Qt 6.4.2 trên Raspberry Pi OS Bookworm & Qt 6.12 trên Windows) / Linux SocketCAN (`<linux/can.h>`), React 19 / TypeScript 5.7 / Vite 6 / Node.js 26 `node:test`.

**Spec:** [docs/superpowers/specs/2026-12-06-s32k144-freertos-can-design.md](file:///E:/Project/hmi-automotive/docs/superpowers/specs/2026-12-06-s32k144-freertos-can-design.md)

## Global Constraints

- Firmware S32K144 phải giữ nguyên bảng phân bổ chân, NVIC priority `>= 5` cho mọi ISR gọi FreeRTOS, và biên dịch sạch `-Wall -Wextra -Werror` trên cả MinGW GCC 13.1 lẫn `arm-none-eabi-gcc` 11.4.
- Ma trận CAN Classic 500 kbps Little-Endian (`0x100`, `0x101`, `0x102`, `0x200`) và 7 ngưỡng P1 phải khớp 100% giữa C (`s32k144_cluster_rtos`), C++/QML (`qt-hmi`), và TypeScript (`front-end`).
- `qt-hmi/CMakeLists.txt` bắt buộc biên dịch được trên **Raspberry Pi OS Bookworm (`Qt 6.4.2`)** mà không cần `Qt6::SerialBus` hay tự build Qt 6.5+, đồng thời vẫn biên dịch và chạy unit test được trên Windows (`D:\Qt\6.12.0\mingw_64`).
- Mọi thay đổi trên `qt-hmi/` phải giữ nguyên khả năng mở bằng Qt Design Studio (`hmi-automotive.qmlproject`).
- Không giữ code chết, CSS chết, hoặc file `.svg` không được tham chiếu.

## Review Focus

- **Mất kết nối hoặc nhiễu CAN / Serial giữa chừng**: Frame rác (`dlc < 8`, ID lạ), mất gói `0x100` quá `500 ms` (hoặc `alive_counter` đứng yên trên Pi 4), hoặc luồng UART không có ký tự `\n` dài quá `4096` byte không được làm rò RAM hay treo UI.
- **Độ trễ & đồng bộ tắt còi P1 hai chiều**: Bấm nút `SW3` trên EVB hoặc nút **Tắt còi** trên màn hình Pi 4 phải cập nhật `0x101` (`ack_mask`) ngay lập tức (`< 15 ms`), không đợi chu kỳ `tx_period_ms` tối đa `1000 ms`, và lỗi khác phát sinh đồng thời vẫn phải kêu lại bình thường.
- **Chuyển trạng thái cửa đơn (`door_alert`) ↔ 4 cửa chi tiết (`doors_mask`)**: Nhận `{"door_alert":false}` trên Web/Qt khi trước đó cửa `FR/RL/RR` đang mở mô phỏng phải xóa sạch tất cả 4 cửa; nhận `doors_mask` từ CAN `0x101` phải hiển thị đúng từng cánh `FL/FR/RL/RR`.
- **Chuyển nhanh các kịch bản & phím tắt trên HMI**: Bấm preset `Quá nhiệt động cơ` (`hazard_light: true`) rồi bấm `Xịt lốp sau trái` không được giữ lại cờ `hazard_light` cũ; bấm `Ctrl+1` trên trình duyệt không được đổi số về `P`; bấm `1–4` hoặc `B` khi đang bật `autoDrive` phải dừng `autoDrive`.
- **Triển khai thực tế trên màn hình & GPU Raspberry Pi 4**: Chạy trên màn hình `800×480` / `1024×600` / `1280×720` (KMS/EGLFS hoặc X11/Wayland) không bị cắt thanh số `P R N D`, chữ số tốc độ/RPM không bị rung ngang khi thiếu font Barlow/JetBrains Mono, và binary đọc được tài nguyên từ `qrc:/` mà không phụ thuộc đường dẫn máy biên dịch.

---

## File Structure

### Firmware (`s32k144_cluster_rtos/`)
- Create: `s32k144_cluster_rtos/tests/stubs/rtd/OsIf.h` — Stub RTD `OsIf_Init` cho host unit test & offline ARM build.
- Modify: `s32k144_cluster_rtos/tests/stubs/stub_rtd.c` — Ghi nhận cờ `s_osif_ready_before_periph` và triển khai stub `OsIf_Init`.
- Modify: `s32k144_cluster_rtos/src/main.c` — Gọi `OsIf_Init(NULL_PTR)` trước khởi tạo ngoại vi và sau `Clock_Ip_Init()`.
- Modify: `s32k144_cluster_rtos/src/tasks/app_tasks.h` — Khai báo `AlertTask_StepOnce()`, `CanRx_ProcessFrame()`, `StatusLed_ComputeBlueLevel()`.
- Modify: `s32k144_cluster_rtos/src/tasks/task_alert.c` — Bắn `NOTIFY_TX_IMMEDIATE_0X101` khi `alert_mask` hoặc `ack_mask` thay đổi.
- Modify: `s32k144_cluster_rtos/src/tasks/task_can.c` — Tách `CanRx_ProcessFrame()` để kiểm thử đơn vị luồng xử lý `0x200`.
- Modify: `s32k144_cluster_rtos/src/tasks/task_supervisor.c` — Đổi `PTD0` sang sáng đứng (`LED_ACTIVE_ON`) khi `CanApp_HasRecentActivity()`, nháy `4 Hz` khi `can_bus_fault`.
- Modify: `s32k144_cluster_rtos/tests/test_task_logic.c` — Thêm test cho `OsIf_Init`, `AlertTask_StepOnce`, `CanRx_ProcessFrame`, `StatusLed_ComputeBlueLevel`.
- Modify: `s32k144_cluster_rtos/docs/s32_config_tools_checklist.md` & `s32k144_cluster_rtos/docs/hardware_verification_guide.md` — Cập nhật ghi chú `OsIf_Init(NULL_PTR)`, hành vi LED `PTD0`, và sửa `create_application_tasks()` thành `App_CreateAllTasks()`.

### Qt 6 HMI cho Raspberry Pi 4 (`qt-hmi/`)
- Create: `qt-hmi/src/CanClusterCodec.h`, `qt-hmi/src/CanClusterCodec.cpp` — Codec thuần C++ (không phụ thuộc OS) giải mã `0x100/0x101/0x102` và đóng gói `0x200`.
- Create: `qt-hmi/src/S32K144CanBridge.h`, `qt-hmi/src/S32K144CanBridge.cpp` — Bridge Linux `SocketCAN` (`can0`, `PF_CAN` + `QSocketNotifier`, fallback an toàn ngoài Linux), theo dõi timeout mất gói `500 ms` + `alive_counter`, phát `0x200` (`ackAlerts`, `setTxRate`, `setSimOverride`, `clearSimOverrides`, `sendPing`).
- Create: `qt-hmi/tests/test_can_codec.cpp` — Bộ test `Qt6::Test` kiểm thử toàn bộ codec CAN, `alive_counter`, và giới hạn buffer `4096 B` của `S32K144SerialBridge`.
- Create: `qt-hmi/docs/raspberry_pi4_deploy.md` — Hướng dẫn cấu hình `MCP2515` + `SocketCAN can0` và build Qt `6.4.2` trên Raspberry Pi OS Bookworm.
- Modify: `qt-hmi/src/S32K144SerialBridge.h`, `qt-hmi/src/S32K144SerialBridge.cpp` — Giới hạn `m_buffer` tối đa `4096` byte tránh tràn RAM khi nhiễu UART.
- Modify: `qt-hmi/CMakeLists.txt` — Hạ version `Qt6 6.2`, `SerialPort` & `Test` tùy chọn (`QUIET`), bật `CMAKE_AUTORCC ON`, bật `enable_testing()` khi có `Qt6::Test`.
- Modify: `qt-hmi/src/main.cpp` — Đăng ký `canBridge` (và `serialBridge` nếu có `HMI_HAS_SERIALPORT`), đặt `QSurfaceFormat::setSamples(4)`, parse `--fullscreen` / `--can-iface=<ifname>`, load `qrc:/content/App.qml`.
- Modify: `qt-hmi/hmi-automotive.qrc` — Thêm `imports/HmiTheme/qmldir`, `imports/HmiTelemetry/qmldir`, xóa 11 file `.svg` không dùng.
- Delete: `qt-hmi/content/assets/icons/*.svg` (11 file `.svg` dư thừa).
- Modify: `qt-hmi/imports/HmiTheme/Theme.qml` — Bổ sung fallback font hệ thống monospace cho Pi 4 (`DejaVu Sans Mono`).
- Modify: `qt-hmi/imports/HmiTelemetry/TelemetryStore.qml` — Thêm `alertMask`, `ackMask`, `canConnected`, `canAlive`, `applyCanUpdate()`, đồng bộ `doorAlert === false` xóa 4 cửa, xóa `toggleDoor()` & `applyPreset()` chết.
- Modify: `qt-hmi/content/components/AlertBanner.qml` — Thêm nút **"Tắt còi"** / **"Đã tắt còi"** cho P1 khi kết nối CAN.
- Modify: `qt-hmi/content/components/IsoIcon.qml` — Rút gọn xuống 3 `ShapePath` dùng helper chọn path theo `iconName`, tắt `layer.enabled`/`layer.samples`.
- Modify: `qt-hmi/content/components/PowertrainZone.qml`, `qt-hmi/content/components/DriveTPMSZone.qml` — Lượng tử hóa góc quét `0.5°` để giảm tái tạo geometry trên VideoCore VI.
- Modify: `qt-hmi/content/App.qml` — Co giãn tỷ lệ `1440×856` vừa mọi màn hình Pi 4, phím `F11` fullscreen, kết nối `canBridge` (kèm fallback `serialBridge`), nút kết nối CAN `can0`, và `B` tắt `autoDrive`.

### Web HMI (`front-end/`)
- Modify: `front-end/src/types/telemetry.ts` — Xóa `telltaleKey` khỏi `AlertItem`.
- Modify: `front-end/src/engine/alertEngine.ts` — Sửa hiển thị nhãn `(FL)` khi `door_alert` bật mà `doors` chưa bật chi tiết; xóa `TIRE_LABELS` và `telltaleKey`.
- Modify: `front-end/src/services/serialBridge.ts` — Giới hạn `buffer` tối đa `4096` ký tự, chặn double-open khi `this.port !== null`, xóa `static isSupported()`.
- Modify: `front-end/src/components/SimulatorDrawer.tsx` — Trải `DEFAULT_TELEMETRY` trước `preset.patch` khi bấm preset.
- Modify: `front-end/src/App.tsx` — Đồng bộ xóa 4 cửa khi `patch.door_alert === false` không kèm `patch.doors`, disable nút Serial khi `serialStatus === 'connecting'`, chặn `ctrlKey/metaKey/altKey` và tắt `autoDrive` trên phím tắt `1–4`/`B`.
- Modify: `front-end/src/styles/tokens.css` — Xóa CSS chết (`.telltale-item.emerald`, `.meter-value*`, `.fuel-pct-sub`).
- Modify: `front-end/package.json` — Thêm script `"test": "node --test tests/hmi.test.ts"`.
- Create: `front-end/tests/hmi.test.ts` — Bộ unit test kiểm chứng `alertEngine`, `parseSerialLine`, và `SCENARIO_PRESETS`.

---

## Mapping 19 Mục Audit Vào Các Task

| Mục Audit | Task thực hiện |
| :--- | :--- |
| #1 (`OsIf_Init(NULL_PTR)` trên S32K144) | Task 1 |
| #2 (Lệch giao thức CAN nhị phân vs UART JSON) | Task 2 & Task 3 |
| #3 (`AlertTask` bắn `0x101` tức thì khi đổi `alert_mask`/`ack_mask`) | Task 1 |
| #4 (Preset Web dính state kịch bản cũ) | Task 4 |
| #5 (`door_alert` thiếu `(FL)` trên Web & kẹt cửa phụ trên Web/Qt) | Task 3 & Task 4 |
| #6 (Buffer Serial không giới hạn kích thước trên C++ & Web) | Task 2 & Task 4 |
| #7 (`CMakeLists.txt` đóng cứng `HMI_PROJECT_DIR`, thiếu `qmldir` trong `.qrc`) | Task 3 |
| #8 (Double-click nút Web Serial lúc `connecting`) | Task 4 |
| #9 (Phím tắt `1–4`/`B` xung đột `autoDrive` và `Ctrl+1`) | Task 3 & Task 4 |
| #10 (LED xanh dương `PTD0` `5 Hz` trùng `4 Hz`) | Task 1 |
| #11 (Unit test cho `front-end` & `AlertTask`/`CanRxTask`) | Task 1, Task 2 & Task 4 |
| #12 (`IsoIcon.qml` 20 `ShapePath` + 11 `.svg` dư thừa) | Task 3 |
| #13 (Xóa code/CSS/docs thừa sai tên hàm) | Task 1, Task 3 & Task 4 |
| #14 (Hạ `find_package(Qt6 6.5)` xuống `6.2` cho Qt `6.4.2` trên RPi 4) | Task 3 |
| #15 (`S32K144CanBridge` dùng Linux `SocketCAN can0` cho MCP2515) | Task 2 & Task 3 |
| #16 (Nút **Tắt còi** P1 trên `AlertBanner.qml` gửi `0x200 CMD_ACK_ALERT`) | Task 3 |
| #17 (Co giãn viewport `1440×856` + `--fullscreen` cho màn hình RPi 4) | Task 3 |
| #18 (Giảm FBO MSAA `layer.samples: 4` & lượng tử hóa cung cho VideoCore VI) | Task 3 |
| #19 (Font monospace fallback cho số tốc độ/RPM không rung ngang trên RPi OS) | Task 3 |

---

### Task 1: S32K144 Firmware Fixes (`OsIf_Init`, Immediate `0x101`, `PTD0` LED, & Task Unit Tests)

*(Bao gồm mục #1, #3, #10, #11 phần firmware, và sửa tên hàm trong #13)*

**Files:**
- Create: `s32k144_cluster_rtos/tests/stubs/rtd/OsIf.h`
- Modify: `s32k144_cluster_rtos/tests/stubs/stub_rtd.c`
- Modify: `s32k144_cluster_rtos/tests/stubs/rtd/Clock_Ip.h` (nếu cần helper inspect)
- Modify: `s32k144_cluster_rtos/src/main.c`
- Modify: `s32k144_cluster_rtos/src/tasks/app_tasks.h`
- Modify: `s32k144_cluster_rtos/src/tasks/task_alert.c`
- Modify: `s32k144_cluster_rtos/src/tasks/task_can.c`
- Modify: `s32k144_cluster_rtos/src/tasks/task_supervisor.c`
- Modify: `s32k144_cluster_rtos/tests/test_task_logic.c`
- Modify: `s32k144_cluster_rtos/docs/s32_config_tools_checklist.md`
- Modify: `s32k144_cluster_rtos/docs/hardware_verification_guide.md`

**Interfaces:**
- Produces in `app_tasks.h`:
  - `void AlertTask_StepOnce( uint8_t *io_ack_mask, uint8_t *io_prev_active, uint8_t *io_prev_ack, uint8_t *io_prev_unacked, TickType_t *io_phase_origin_tick, EventBits_t ev_bits, TickType_t now_tick );`
  - `bool CanRx_ProcessFrame( const CanFrame_t *rx_frame, uint32_t now_tick );`
  - `uint8_t StatusLed_ComputeBlueLevel( bool bus_fault, bool has_recent_activity, uint8_t tick_50ms_cnt );`

- [ ] **Step 1: Write failing stub inspection & unit tests in `s32k144_cluster_rtos/tests/test_task_logic.c`**

Thêm các test case kiểm chứng:
1. `StubRtd_WasOsIfReadyBeforeAdc()` trả `true` sau `App_BootInitBeforeScheduler()` (hiện chưa có `OsIf_Init(NULL_PTR)` nên sẽ fail).
2. `AlertTask_StepOnce` cập nhật `alert_mask`/`ack_mask` từ P1 ADC overheat hoặc `EVT_ACK_BTN` và bắn `xTaskNotify(g_canTxTaskHandle, NOTIFY_TX_IMMEDIATE_0X101, eSetBits)` (đếm qua `StubFreeRTOS_GetNotifyCount(NOTIFY_TX_IMMEDIATE_0X101)`).
3. `CanRx_ProcessFrame` giải mã `CAN_CMD_SET_RATE`, `CAN_CMD_ACK_ALERT`, `CAN_CMD_SET_SIM`, `CAN_CMD_PING` và bắn đúng event/notify.
4. `StatusLed_ComputeBlueLevel(false, true, t)` luôn trả `LED_ACTIVE_ON` cho mọi `t` (`0..3`), còn `StatusLed_ComputeBlueLevel(true, true, t)` nháy `4 Hz` (`(t % 5U) < 2U`), và `StatusLed_ComputeBlueLevel(false, false, t)` trả `LED_ACTIVE_OFF`.

- [ ] **Step 2: Run verification script to verify tests fail (RED)**

Run: `powershell -ExecutionPolicy Bypass -File "E:\Project\hmi-automotive\s32k144_cluster_rtos\tests\run_verification.ps1"`
Expected: FAIL compile vì chưa có `OsIf.h`, `AlertTask_StepOnce`, `CanRx_ProcessFrame`, `StatusLed_ComputeBlueLevel`, và `StubFreeRTOS_GetNotifyCount`.

- [ ] **Step 3: Implement `OsIf.h` stub, `OsIf_Init(NULL_PTR)` in `main.c`, and test helpers in `stub_freertos.c` / `stub_rtd.c`**

- Tạo `s32k144_cluster_rtos/tests/stubs/rtd/OsIf.h` định nghĩa `void OsIf_Init( const void * Config );` và prototype `bool StubRtd_WasOsIfReadyBeforeAdc( void );`.
- Trong `stub_rtd.c`, đặt cờ `s_osif_initialized = true` trong `OsIf_Init()`, kiểm tra cờ này bên trong `Adc_Ip_Init` để gán `s_osif_ready_before_adc`, và reset trong `StubRtd_Reset()`.
- Trong `main.c`, `#include "OsIf.h"` và trong `App_BootInitBeforeScheduler()` gọi `OsIf_Init( NULL );` ngay sau `Clock_Ip_Init( APP_CLOCK_CFG_PTR )` (để `OSIF_COUNTER_SYSTEM` bám đúng `CORE_CLK = 80 MHz` trước khi `Adc_Ip_Init` / `Adc_Ip_DoCalibration` / `FlexCAN_Ip_Init` chạy).
- Trong `stub_freertos.c` + `tests/stubs/task.h`, ghi lại `s_last_notify_value` và `s_notify_count` trong `xTaskNotify()` để test kiểm chứng được `NOTIFY_TX_IMMEDIATE_0X101`.

- [ ] **Step 4: Extract & fix `AlertTask_StepOnce`, `CanRx_ProcessFrame`, and `StatusLed_ComputeBlueLevel`**

- Trong `src/tasks/task_alert.c`:
  - Triển khai `AlertTask_StepOnce(...)`: gọi `AlertLogic_Step()`, cập nhật `VehicleState_UpdateAlerts()`, nếu `(eval.active_mask != *io_prev_active) || (eval.ack_mask != *io_prev_ack)` và `g_canTxTaskHandle != NULL`, gọi `(void)xTaskNotify( g_canTxTaskHandle, NOTIFY_TX_IMMEDIATE_0X101, eSetBits )`; cập nhật `*io_prev_active`, `*io_prev_ack`, `*io_prev_unacked`, tính `AlertLogic_ComputePinStates` và gọi `App_WritePinAtomic`.
  - Vòng lặp `AlertTask()` chờ `xEventGroupWaitBits` rồi gọi `AlertTask_StepOnce(...)` và check-in `WDOG_BIT_ALERT`.
- Trong `src/tasks/task_can.c`:
  - Tách logic `switch( cmd.type )` từ `CanRxTask()` vào `bool CanRx_ProcessFrame( const CanFrame_t *rx_frame, uint32_t now_tick )` và gọi lại trong `CanRxTask()`.
- Trong `src/tasks/task_supervisor.c`:
  - Thêm `uint8_t StatusLed_ComputeBlueLevel( bool bus_fault, bool has_recent_activity, uint8_t tick_50ms_cnt )`:
    - `bus_fault == true` → `( ( tick_50ms_cnt % 5U ) < 2U ) ? LED_ACTIVE_ON : LED_ACTIVE_OFF` (`4 Hz`).
    - `!bus_fault && has_recent_activity` → `LED_ACTIVE_ON` (sáng đứng).
    - Ngược lại → `LED_ACTIVE_OFF`.
  - Gọi hàm này trong `StatusLedTask()`.

- [ ] **Step 5: Update firmware docs (#1, #10, #13)**

- Trong `s32k144_cluster_rtos/docs/s32_config_tools_checklist.md`: thêm ghi chú mục `3.1 OsIf` về việc `main.c` gọi `OsIf_Init(NULL)` ngay sau `Clock_Ip_Init()`.
- Trong `s32k144_cluster_rtos/docs/hardware_verification_guide.md`:
  - Sửa `create_application_tasks()` ở dòng 24 thành `App_CreateAllTasks()`.
  - Sửa mô tả LED xanh dương `PTD0` ở Bước 3.3 bảng dòng 1 và Bước 4 từ "chớp" sang **sáng đứng khi CAN hoạt động tốt, nháy `4 Hz` khi lỗi bus**.

- [ ] **Step 6: Run verification script to verify host tests & ARM GCC 11.4 build pass (GREEN)**

Run: `powershell -ExecutionPolicy Bypass -File "E:\Project\hmi-automotive\s32k144_cluster_rtos\tests\run_verification.ps1"`
Expected: `4/4 PASS` trên MinGW GCC (`-Wall -Wextra -Werror`) và `arm-none-eabi-gcc` build `.elf` `0 error, 0 warning`, `.bss` (`ucHeap`) nằm gọn trong SRAM.

---

### Task 2: Qt 6 CAN Protocol Codec, SocketCAN Bridge (RPi 4) & Bounded Serial Buffer

*(Bao gồm mục #2, #6 phía Qt C++, #11 test C++, và #15)*

**Files:**
- Create: `qt-hmi/src/CanClusterCodec.h`
- Create: `qt-hmi/src/CanClusterCodec.cpp`
- Create: `qt-hmi/src/S32K144CanBridge.h`
- Create: `qt-hmi/src/S32K144CanBridge.cpp`
- Create: `qt-hmi/tests/test_can_codec.cpp`
- Modify: `qt-hmi/src/S32K144SerialBridge.h`
- Modify: `qt-hmi/src/S32K144SerialBridge.cpp`

**Interfaces:**
- Produces in `CanClusterCodec.h`:
  - `struct DecodedCanFrame { bool valid; uint32_t canId; QVariantMap patch; bool hasAliveCounter; uint8_t aliveCounter; };`
  - `static DecodedCanFrame CanClusterCodec::decodeFrame(uint32_t canId, const QByteArray &payload);`
  - `static QByteArray CanClusterCodec::encodeAckAlert(uint8_t ackMask = 0x7FU);`
  - `static QByteArray CanClusterCodec::encodeSetRate(uint16_t periodMs);`
  - `static QByteArray CanClusterCodec::encodeSetSim(uint8_t fieldId, uint16_t value);`
  - `static QByteArray CanClusterCodec::encodeClearSim();`
  - `static QByteArray CanClusterCodec::encodePing();`
- Produces in `S32K144CanBridge.h`:
  - `Q_INVOKABLE void toggleConnection(const QString &ifaceName = QString());`
  - `Q_INVOKABLE void connectInterface(const QString &ifaceName = QString());`
  - `Q_INVOKABLE void disconnectInterface();`
  - `Q_INVOKABLE bool ackAlerts(int ackMask = 0x7F);`
  - `Q_INVOKABLE bool setTxRate(int periodMs);`
  - `Q_INVOKABLE bool setSimOverride(int fieldId, int value);`
  - `Q_INVOKABLE bool clearSimOverrides();`
  - `Q_INVOKABLE bool sendPing();`
  - Signals: `telemetryPatched(const QVariantMap &patch)`, `statusChanged(const QString &status, const QString &message, bool linkAlive)`.

- [ ] **Step 1: Write `qt-hmi/tests/test_can_codec.cpp` (failing tests first)**

Kiểm thử bằng `QTEST_MAIN(TestCanCodec)`:
1. `testDecode0x100Powertrain`: payload `3D 04 5A 0A 84 40 8D A3` (`108.5 km/h`, `2650 RPM`, `92 °C`, `64 %`, `14.1 V`, `gear = "D"`, `aliveCounter = 10`).
2. `testDecode0x101TelltalesAndMasks`: payload `3D 05 55 11 00 00 00 00` (`turnLeft=true`, `turnRight=false`, `hazardLight=true`, `parkingBrake=true`, `seatBeltAlert=true`, `doorAlert=true`, `doorFL=true`, `doorFR=false`, `doorRL=true`, `doorRR=false`, `alertMask=0x55`, `ackMask=0x11`).
3. `testDecode0x102Tpms`: payload `42 42 2A 40 20 00 00 00` (`tpmsFL=33.0`, `tpmsFR=33.0`, `tpmsRL=21.0`, `tpmsRR=32.0`).
4. `testRejectShortOrUnknownFrames`: `dlc < 8` hoặc `canId = 0x199` trả `valid == false`.
5. `testEncode0x200Commands`: kiểm tra `encodeAckAlert(0x7F)`, `encodeSetRate(5)` (clamp lên `20`), `encodeSetRate(2000)` (clamp xuống `1000`), `encodeSetSim(0x03, 42)`, `encodeClearSim()`, `encodePing()` đều đúng 8 byte Little-Endian theo bảng Spec Mục 5.2.
6. `testSerialBufferCap4096`: bơm `5000` byte không có `\n` vào `S32K144SerialBridge::appendChunkForTest()` (hoặc `processIncomingBytes()`), xác nhận `bufferSize() <= 4096` (không phình vô hạn) và khung JSON hợp lệ gửi ngay sau đó vẫn parse thành công.

- [ ] **Step 2: Implement `CanClusterCodec.h/.cpp`**

Ánh xạ chính xác từng byte/bit theo `s32k144_cluster_rtos/src/can_protocol.c`:
- `0x100`: `speedSim = (b0 | (b1 << 8)) / 10.0`, `rpmSim = b2 | (b3 << 8)`, `coolantTempSim = static_cast<int>(b4) - 40`, `fuelSim = b5`, `batteryVoltage = b6 / 10.0`, `gearPosition = {"P","R","N","D"}[b7 & 0x03]`, `aliveCounter = (b7 >> 4) & 0x0F`.
- `0x101`: `turnLeft = (b0 & 0x01)`, `turnRight = (b0 & 0x02)`, `hazardLight = (b0 & 0x04)`, `parkingBrake = (b0 & 0x08)`, `seatBeltAlert = (b0 & 0x10)`, `doorAlert = (b0 & 0x20)`, `doorFL = (b1 & 0x01)`, `doorFR = (b1 & 0x02)`, `doorRL = (b1 & 0x04)`, `doorRR = (b1 & 0x08)`, `alertMask = b2 & 0x7F`, `ackMask = b3 & 0x7F`.
- `0x102`: `tpmsFL = b0 * 0.5`, `tpmsFR = b1 * 0.5`, `tpmsRL = b2 * 0.5`, `tpmsRR = b3 * 0.5`.
- `0x200`: luôn xuất đủ `QByteArray(8, '\0')`.

- [ ] **Step 3: Implement `S32K144CanBridge.h/.cpp` for Linux SocketCAN (`can0`) + Cross-Platform Fallback**

- Tên interface mặc định lấy từ biến môi trường `HMI_CAN_IFACE` hoặc `"can0"`.
- Trên `#ifdef __linux__`:
  - Dùng `socket(PF_CAN, SOCK_RAW, CAN_RAW)`, `ioctl(..., SIOCGIFINDEX, ...)`, `setsockopt(..., CAN_RAW_FILTER, ...)` lọc đúng `0x100`, `0x101`, `0x102`, đặt `O_NONBLOCK`, `bind()`, rồi gắn `QSocketNotifier(m_sockFd, QSocketNotifier::Read)`.
  - Mỗi lần nhận `struct can_frame` đọc hết socket trong vòng lặp non-blocking, qua `CanClusterCodec::decodeFrame()`, phát `telemetryPatched(patch)`.
  - Bộ đếm `QTimer` `250 ms` kiểm tra timeout `> 500 ms` kể từ frame `0x100` hợp lệ cuối cùng hoặc nếu `alive_counter` không đổi quá `500 ms`, cập nhật `linkAlive = false` và phát `statusChanged("connected", "Mất tín hiệu CAN từ S32K144 (>500 ms)", false)`.
  - `sendFrame0x200(const QByteArray &payload)`: gọi `::write(m_sockFd, &frame, sizeof(frame))`.
- Ngoài Linux (`#else`): `connectInterface()` phát `statusChanged("unsupported", "SocketCAN chỉ chạy trên Linux/Raspberry Pi 4", false)` an toàn không crash.

- [ ] **Step 4: Guard `S32K144SerialBridge` with `4096`-byte buffer cap & `processIncomingBytes()`**

- Tách `processIncomingBytes(const QByteArray &chunk)` khỏi `handleReadyRead()` và thêm `int bufferedByteCount() const` để test trực tiếp.
- Nếu `m_buffer.size() > 4096` trước khi gặp `\n`, gọi `m_buffer.clear()` và ghi nhận tránh tràn RAM.
- Bọc toàn bộ phần dùng `QSerialPort` trong `#ifdef HMI_HAS_SERIALPORT` để giữ tương thích khi máy thiếu `Qt6::SerialPort` (mục #6 & #14).

---

### Task 3: Raspberry Pi 4 Qt 6 Build, QRC Packaging, Viewport Scaling, P1 ACK, VideoCore VI Tuning & Cleanup

*(Bao gồm mục #5 phần Qt, #7, #12, #13 phần Qt, #14, #16, #17, #18, #19)*

**Files:**
- Modify: `qt-hmi/CMakeLists.txt`
- Modify: `qt-hmi/src/main.cpp`
- Modify: `qt-hmi/hmi-automotive.qrc`
- Delete: `qt-hmi/content/assets/icons/alert-triangle.svg`, `battery.svg`, `coolant-temp.svg`, `door-open.svg`, `fuel.svg`, `hazard.svg`, `parking-brake.svg`, `seatbelt.svg`, `tpms.svg`, `turn-left.svg`, `turn-right.svg`
- Modify: `qt-hmi/imports/HmiTheme/Theme.qml`
- Modify: `qt-hmi/imports/HmiTelemetry/TelemetryStore.qml`
- Modify: `qt-hmi/content/components/AlertBanner.qml`
- Modify: `qt-hmi/content/components/IsoIcon.qml`
- Modify: `qt-hmi/content/components/PowertrainZone.qml`
- Modify: `qt-hmi/content/components/DriveTPMSZone.qml`
- Modify: `qt-hmi/content/App.qml`
- Create: `qt-hmi/docs/raspberry_pi4_deploy.md`

**Interfaces:**
- Consumes from Task 2: `S32K144CanBridge` (`canBridge` context property), `CanClusterCodec`.
- Produces in `TelemetryStore.qml`:
  - Properties: `int alertMask: 0`, `int ackMask: 0`, `bool canConnected: false`, `bool canLinkAlive: false`, `readonly property bool hasUnackedP1: (alertMask & ~ackMask) !== 0`.
  - Function: `void applyPatch(var patch)` (xử lý cả `telemetryPatched` từ CAN lẫn `applyJsonLine` từ UART, reset `doorFL..RR` khi `door_alert === false` mà không kèm chi tiết 4 cửa).

- [ ] **Step 1: Update `qt-hmi/CMakeLists.txt`, `hmi-automotive.qrc`, and `main.cpp` (#7, #12, #14, #17, #18)**

- `qt-hmi/CMakeLists.txt`:
  - Đặt `find_package(Qt6 6.2 REQUIRED COMPONENTS Quick QuickControls2)` và `qt_standard_project_setup()`.
  - `find_package(Qt6 6.2 QUIET COMPONENTS SerialPort)` -> nếu tìm thấy, thêm `target_compile_definitions(... PRIVATE HMI_HAS_SERIALPORT)` và link `Qt6::SerialPort`.
  - `set(CMAKE_AUTORCC ON)`.
  - Thêm `src/CanClusterCodec.cpp`, `src/CanClusterCodec.h`, `src/S32K144CanBridge.cpp`, `src/S32K144CanBridge.h`, và `hmi-automotive.qrc` vào `qt_add_executable(hmi_automotive_qt ...)`.
  - `find_package(Qt6 6.2 QUIET COMPONENTS Test)` -> nếu tìm thấy, bật `enable_testing()` và thêm `add_executable(test_can_codec tests/test_can_codec.cpp src/CanClusterCodec.cpp ...)` + `add_test(NAME test_can_codec COMMAND test_can_codec)`.
- `qt-hmi/hmi-automotive.qrc`:
  - Xóa 11 dòng `content/assets/icons/*.svg` và xóa 11 file `.svg` tương ứng trên đĩa.
  - Thêm `<file>imports/HmiTheme/qmldir</file>`, `<file>imports/HmiTelemetry/qmldir</file>`, `<file>qtquickcontrols2.conf</file>`.
- `qt-hmi/src/main.cpp`:
  - Cài `QSurfaceFormat fmt; fmt.setSamples(4); QSurfaceFormat::setDefaultFormat(fmt);` trước `QGuiApplication app(argc, argv);`.
  - Parse `QCommandLineParser` cho `--fullscreen` và `--can-iface` (`"can0"` mặc định).
  - Thêm `engine.addImportPath(QStringLiteral("qrc:/imports"));` và `engine.addImportPath(QStringLiteral("qrc:/content"));`.
  - Gắn `S32K144CanBridge canBridge;` (`setContextProperty("canBridge", &canBridge)`), truyền `startFullscreen` vào `rootContext`, và gọi `engine.load(QUrl(QStringLiteral("qrc:/content/App.qml")));` (không còn phụ thuộc `HMI_PROJECT_DIR`).
  - Nếu có `HMI_HAS_SERIALPORT`, giữ `serialBridge` tùy chọn; nếu không, vẫn set `serialBridge` = `nullptr` để QML không lỗi `ReferenceError`.

- [ ] **Step 2: Configure Pi 4 font fallback & update `TelemetryStore.qml` (#5, #13, #19)**

- `qt-hmi/imports/HmiTheme/Theme.qml`:
  - Dùng `readonly property string fontSans: "Barlow"` và `readonly property string fontMono: Qt.platform.os === "linux" ? "DejaVu Sans Mono" : "JetBrains Mono"` (hoặc kiểm tra `Qt.fontFamilies()` có `"JetBrains Mono"` thì ưu tiên `"JetBrains Mono"`, ngược lại fallback `"DejaVu Sans Mono"` trên Linux để số không rung ngang).
- `qt-hmi/imports/HmiTelemetry/TelemetryStore.qml`:
  - Thêm `property int alertMask: 0`, `property int ackMask: 0`, `property bool canLinkAlive: false`, `readonly property bool hasUnackedP1: (alertMask & ~ackMask) !== 0`.
  - Thêm `applyPatch(data)` dùng chung cho cả `canBridge.telemetryPatched` và `applyJsonLine()`:
    - Hỗ trợ đầy đủ `doorFL`, `doorFR`, `doorRL`, `doorRR`, `alertMask`, `ackMask`.
    - Nếu `data.door_alert === false` mà không truyền các cờ cửa riêng lẻ, ép `doorFL = doorFR = doorRL = doorRR = false`.
    - Khi áp dụng dữ liệu CAN thật, đặt `canLinkAlive = true`.
  - Xóa 2 hàm chết `toggleDoor(key)` và `applyPreset(presetId)`.

- [ ] **Step 3: Add P1 "Tắt còi" button on `AlertBanner.qml` & optimize `IsoIcon.qml` + gauges for VideoCore VI (#12, #16, #18)**

- `qt-hmi/content/components/AlertBanner.qml`:
  - Trong nhánh `!root.currentAlert.dismissible` (P1): giữ dòng chữ khóa, đồng thời nếu `TelemetryStore.serialStatus === "connected"` (hoặc `canConnected`) hiện nút:
    - Khi `TelemetryStore.hasUnackedP1`: nút **"Tắt còi"** gọi `canBridge.ackAlerts(0x7F)`.
    - Khi `!TelemetryStore.hasUnackedP1 && TelemetryStore.alertMask !== 0`: badge **"Đã tắt còi"** màu xám/amber nhạt.
- `qt-hmi/content/components/IsoIcon.qml`:
  - Gỡ bỏ `layer.enabled: true` và `layer.samples: 4` (vì đã có MSAA cấp cửa sổ).
  - Thay 20 `ShapePath` cố định bằng 3 `ShapePath` (1 fill path, 1 stroke-1.8 path, 1 stroke-2.0 path) lấy dữ liệu SVG path qua hàm lookup JS thuần `iconPaths(iconName)` — giảm từ 280 object QML xuống 42 object.
- `qt-hmi/content/components/PowertrainZone.qml` & `DriveTPMSZone.qml`:
  - Lượng tử hóa góc quét `activeSweepAngle = Math.round(... * 2) / 2` (bước `0.5°`) và `speedT = Math.round((speedClamped / 240.0) * 240) / 240` (bước `1 km/h`), tắt `layer.enabled` trên các cụm tĩnh nếu không cần offscreen FBO.
  - Áp dụng `font.features: ({ "tnum": 1 })` cho các `Text` dùng `Theme.fontMono` (`speedDigits`, RPM readout, TPMS, coolant, battery).

- [ ] **Step 4: Responsive `1440×856` scaler, fullscreen & `canBridge` wiring in `App.qml` (#9, #15, #17)**

- `qt-hmi/content/App.qml`:
  - Bỏ `minimumWidth: 1120`, `minimumHeight: 760`, và `Layout.minimumHeight: 740`. Đặt `width: 1280; height: 760`, `visibility: (typeof startFullscreen !== "undefined" && startFullscreen) ? Window.FullScreen : Window.Windowed`.
  - Bọc `shellCol` trong một `Item` thiết kế gốc `width: 1440; height: 856; anchors.centerIn: parent; scale: Math.min(appWindow.width / 1440.0, appWindow.height / 856.0)` để hiển thị trọn vẹn từ `800×480` đến `1920×1080` không bao giờ cắt thanh `P R N D`.
  - Thêm `Shortcut { sequence: "F11"; onActivated: appWindow.visibility = (appWindow.visibility === Window.FullScreen ? Window.Windowed : Window.FullScreen) }`.
  - Trong `Shortcut { sequence: "B" }`: đặt `TelemetryStore.autoDrive = false` trước khi đảo `parkingBrake`.
  - Kết nối `Connections { target: typeof canBridge !== "undefined" ? canBridge : null; ... }` nhận `onTelemetryPatched` và `onStatusChanged`. Nút kết nối ưu tiên gọi `canBridge.toggleConnection()` trên Linux (`"Kết nối CAN (can0)"`), fallback sang `serialBridge` nếu đang chạy bản Serial Desktop.

- [ ] **Step 5: Build & run `test_can_codec` on Windows (CMake + MinGW + Ninja + Qt 6.12) and write `qt-hmi/docs/raspberry_pi4_deploy.md`**

- Tạo `qt-hmi/docs/raspberry_pi4_deploy.md` ghi rõ:
  1. Overlay `/boot/firmware/config.txt` cho `mcp2515-can0` (`oscillator=8000000` hoặc `16000000`, `interrupt=25`) + `sudo ip link set can0 up type can bitrate 500000`.
  2. Gói cần cài trên Raspberry Pi OS Bookworm: `sudo apt install -y cmake g++ ninja-build qt6-base-dev qt6-declarative-dev qml6-module-qtquick qml6-module-qtquick-controls qml6-module-qtquick-layouts qml6-module-qtquick-shapes qml6-module-qtquick-window fonts-jetbrains-mono`.
  3. Lệnh build & chạy toàn màn hình (`cmake -S qt-hmi -B qt-hmi/build -G Ninja && cmake --build qt-hmi/build && ./qt-hmi/build/hmi_automotive_qt --fullscreen`).
- Chạy xác thực build & test trên Windows:
  Run:
  ```powershell
  $env:PATH = "D:\Qt\6.12.0\mingw_64\bin;D:\Qt\Tools\CMake_64\bin;D:\Qt\Tools\Ninja;D:\Qt\Tools\mingw1310_64\bin;$env:PATH"
  cmake -S E:\Project\hmi-automotive\qt-hmi -B E:\Project\hmi-automotive\qt-hmi\build_win -G Ninja -DCMAKE_PREFIX_PATH=D:/Qt/6.12.0/mingw_64
  cmake --build E:\Project\hmi-automotive\qt-hmi\build_win
  ctest --test-dir E:\Project\hmi-automotive\qt-hmi\build_win --output-on-failure
  ```
  Expected: Build `hmi_automotive_qt.exe` + `test_can_codec.exe` đạt `0 error`, `ctest` `100% tests passed`.

---

### Task 4: React Web HMI Bug Fixes, Dead Code Cleanup & Automated Tests (`front-end/`)

*(Bao gồm mục #4, #5 phần Web, #6 phần Web, #8, #9 phần Web, #11 phần Web, #13 phần Web)*

**Files:**
- Modify: `front-end/src/types/telemetry.ts`
- Modify: `front-end/src/engine/alertEngine.ts`
- Modify: `front-end/src/services/serialBridge.ts`
- Modify: `front-end/src/components/SimulatorDrawer.tsx`
- Modify: `front-end/src/App.tsx`
- Modify: `front-end/src/styles/tokens.css`
- Modify: `front-end/package.json`
- Create: `front-end/tests/hmi.test.ts`

**Interfaces:**
- Consumes: `DEFAULT_TELEMETRY`, `VehicleTelemetry`, `evaluateAlerts`, `parseSerialLine`, `SCENARIO_PRESETS`.
- Produces in `serialBridge.ts`:
  - `export const MAX_SERIAL_BUFFER_CHARS = 4096;`
  - `export function appendSerialChunk(currentBuffer: string, chunk: string): { lines: string[]; nextBuffer: string };` (hàm thuần dùng chung trong `readLoop` và test).
- Produces in `App.tsx` (hoặc export helper `mergeTelemetryPatch` từ `engine/telemetryPatch.ts` / `types/telemetry.ts` để test trực tiếp):
  - `export function applyTelemetryPatch(prev: VehicleTelemetry, patch: Partial<VehicleTelemetry>): VehicleTelemetry;`

- [ ] **Step 1: Write failing unit tests in `front-end/tests/hmi.test.ts`**

Dùng `node:test` + `node:assert/strict`:
1. `evaluateAlerts` khi `door_alert: true` và `doors` đều `false` phải có chuỗi `(FL)` trong `title`.
2. `applyTelemetryPatch` khi `doors.fr === true` mà nhận `{ door_alert: false }` (không có `doors`) phải reset tất cả `doors` về `false`.
3. `SCENARIO_PRESETS`: áp `engine_overheat` (`hazard_light: true`) rồi áp `flat_tire_rl` theo cách của UI (`{ ...DEFAULT_TELEMETRY, ...preset.patch }`) phải cho `hazard_light === false`.
4. `appendSerialChunk`: nạp chuỗi `5000` ký tự không có `\n` phải cắt/reset về `nextBuffer.length <= 4096`, sau đó nạp `{"speed_sim":88}\n` phải tách ra đúng dòng hợp lệ và `parseSerialLine` trả `{ speed_sim: 88 }`.
5. `parseSerialLine`: kiểm tra clamp `speed_sim`, `coolant_temp_sim`, `tpms`, và từ chối gói rác/rỗng.

- [ ] **Step 2: Run `node --test` to verify tests fail (RED)**

Run: `Set-Location "E:\Project\hmi-automotive\front-end"; node --test tests/hmi.test.ts`
Expected: FAIL vì chưa có `applyTelemetryPatch`, `appendSerialChunk`, và `alertEngine.ts` thiếu `(FL)`.

- [ ] **Step 3: Implement fixes in `telemetry.ts`, `alertEngine.ts`, `serialBridge.ts`, `SimulatorDrawer.tsx`, `App.tsx`, `tokens.css`**

- `front-end/src/types/telemetry.ts`:
  - Xóa `telltaleKey` khỏi `AlertItem`.
  - Xuất helper `applyTelemetryPatch(prev: VehicleTelemetry, patch: Partial<VehicleTelemetry>): VehicleTelemetry` xử lý gộp `doors`, `tpms`, và khi `typeof patch.door_alert === 'boolean' && !patch.door_alert && !patch.doors` thì đặt `doors` về `{ fl: false, fr: false, rl: false, rr: false }`.
- `front-end/src/engine/alertEngine.ts`:
  - Sửa logic `openLabels` (dòng 122–124): nếu `t.door_alert && !t.doors.fr && !t.doors.rl && !t.doors.rr` thì `fl` được tính là mở (`(k === 'fl' ? showDoorFL : t.doors[k])`), khớp 100% `DriveTPMSZone.tsx` và `TelemetryStore.qml`.
  - Xóa `TIRE_LABELS` và toàn bộ trường `telltaleKey`.
- `front-end/src/services/serialBridge.ts`:
  - Xuất `MAX_SERIAL_BUFFER_CHARS = 4096` và `appendSerialChunk(currentBuffer, chunk)` (nếu `next.length > MAX_SERIAL_BUFFER_CHARS` trước khi gặp `\n`, xóa sạch `next = ''`), dùng lại trong `readLoop()`.
  - Trong `connect()`: chặn `if (this.port) return;` tránh mở chồng cổng.
  - Xóa `static isSupported()`.
- `front-end/src/components/SimulatorDrawer.tsx`:
  - Đổi nút preset `onClick={() => onPatch({ ...DEFAULT_TELEMETRY, ...preset.patch })}` (import `DEFAULT_TELEMETRY` từ `../types/telemetry`).
- `front-end/src/App.tsx`:
  - Thay thân `applyPatch` bằng `setTelemetry((prev) => applyTelemetryPatch(prev, patch))`.
  - Trên nút Serial: thêm `disabled={serialStatus === 'connecting'}` và chặn trong `handleSerialToggle` khi `serialStatus === 'connecting'`.
  - Trong `onKeyDown`: thêm `if (e.ctrlKey || e.metaKey || e.altKey) return;`, và khi bấm phím `1–4` hoặc `b` gọi `setAutoDrive(false)`.
- `front-end/src/styles/tokens.css`:
  - Xóa `.telltale-item.emerald`, `.meter-value`, `.meter-value.warning`, `.meter-value.critical`, `.fuel-pct-sub`.
- `front-end/package.json`:
  - Thêm `"test": "node --test tests/hmi.test.ts"`.

- [ ] **Step 4: Run Web tests & production build to verify pass (GREEN)**

Run:
```powershell
Set-Location "E:\Project\hmi-automotive\front-end"
npm test
npm run build
```
Expected: Tất cả test cases trong `tests/hmi.test.ts` PASS và `tsc -b && vite build` kết thúc với `0` lỗi TypeScript/bundler.

---

### Task 5: End-to-End Cross-Stack Verification Gate

**Files:**
- Read-only verification across `s32k144_cluster_rtos/`, `qt-hmi/`, and `front-end/`.

- [ ] **Step 1: Run full S32K144 host TDD + ARM Cortex-M4F build**

Run: `powershell -ExecutionPolicy Bypass -File "E:\Project\hmi-automotive\s32k144_cluster_rtos\tests\run_verification.ps1"`
Expected: `4/4 PASS` và `arm-none-eabi-gcc` build `.elf` thành công.

- [ ] **Step 2: Run full Qt 6 CMake build + `ctest` (Windows kit)**

Run:
```powershell
$env:PATH = "D:\Qt\6.12.0\mingw_64\bin;D:\Qt\Tools\CMake_64\bin;D:\Qt\Tools\Ninja;D:\Qt\Tools\mingw1310_64\bin;$env:PATH"
cmake --build E:\Project\hmi-automotive\qt-hmi\build_win
ctest --test-dir E:\Project\hmi-automotive\qt-hmi\build_win --output-on-failure
```
Expected: `100% tests passed`, `hmi_automotive_qt.exe` link sạch.

- [ ] **Step 3: Run full Web tests + TypeScript/Vite build**

Run:
```powershell
Set-Location "E:\Project\hmi-automotive\front-end"
npm test
npm run build
```
Expected: `PASS`, `dist/` build `0` error.

- [ ] **Step 4: Verify no dangling references to deleted `.svg` files or dead symbols**

Run:
```powershell
Get-ChildItem -Path "E:\Project\hmi-automotive\qt-hmi" -Recurse -File | Where-Object { $_.FullName -notmatch '\\build' } | Select-String -Pattern "\.svg|applyPreset|toggleDoor"
Get-ChildItem -Path "E:\Project\hmi-automotive\front-end\src" -Recurse -File | Select-String -Pattern "telltaleKey|TIRE_LABELS|isSupported|meter-value|fuel-pct-sub|telltale-item\.emerald"
```
Expected: Không còn tham chiếu chết nào trong mã nguồn thực thi (chỉ còn lịch sử trong `task_plan.md`/`progress.md`/`findings.md` nếu có).
