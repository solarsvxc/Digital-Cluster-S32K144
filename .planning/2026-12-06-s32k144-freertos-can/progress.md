# Progress Log: S32K144 FreeRTOS + RTD (CAN Classic)

## Session: 2026-12-06

### Current Status
- **Phase:** Hoàn tất Phase 2 → Phase 6 (Mã nguồn, Unit Test TDD, Cross-Compile ARM GCC 11.4 & Tài liệu tích hợp/kiểm thử phần cứng đã sẵn sàng bàn giao)
- **Started:** 2026-12-06
- **Active Spec:** `docs/superpowers/specs/2026-12-06-s32k144-freertos-can-design.md`
- **Deliverable Root:** `s32k144_cluster_rtos/`

### Actions Taken
- **Phase 1 (Trước đó):** Chốt kiến trúc S32DS 3.5/3.6 + S32K1 RTD 2.0.0+ (`_Ip` layer) + FreeRTOS 10.5.1 + CAN Classic 500 kbps (`FlexCAN0` ↔ `MCP2515`) và cấu hình Hybrid 15 tín hiệu.
- **Phase 2:**
  - Lập hướng dẫn cấu hình chi tiết cho S32 Configuration Tools tại `s32k144_cluster_rtos/docs/s32_config_tools_checklist.md` (`Clock_Ip` 80 MHz, `Port_Ci_Port_Ip` tránh SWD & `LPSPI1` SBC, `Adc_Ip` 12-bit, `FlexCAN_Ip` 500 kbps 16 TQ SP 81.25% `BOFFREC=0`, `IntCtrl_Ip` priority `6 >= 5`, `Wdog_Ip` 2000 ms `debug=false`).
  - Tạo `src/FreeRTOSConfig.h` và `src/app_config.h`.
- **Phase 3 (TDD RED → GREEN):**
  - Triển khai và kiểm thử đơn vị `src/can_protocol.h/.c`, `src/alert_logic.h/.c` (khớp 100% ngưỡng P1 với `TelemetryStore.qml`), và `src/vehicle_state.h/.c`.
- **Phase 4 (TDD RED → GREEN):**
  - Triển khai đủ 7 task FreeRTOS và callbacks trong `src/tasks/` (`task_digital.c`, `task_analog.c`, `task_can.c`, `task_alert.c`, `task_supervisor.c`, `app_tasks.h`) cùng `src/main.c`.
- **Phase 5:**
  - Tạo script tự động `s32k144_cluster_rtos/tests/run_verification.ps1` chạy 4 bộ unit test trên MinGW GCC 13.1 (`-Wall -Wextra -Werror`) và biên dịch chéo toàn bộ firmware với `arm-none-eabi-gcc` 11.4 (`D:\NXP\S32DS.3.6.10`) + kernel FreeRTOS Cortex-M4F + `heap_4.c` + `S32K144_64_flash.ld`.
  - Tạo kịch bản kiểm thử phần cứng thực tế tại `s32k144_cluster_rtos/docs/hardware_verification_guide.md`.
- **Phase 6:**
  - Thực hiện rà soát độc lập toàn bộ codebase đối chiếu với Design Spec; phát hiện và sửa bằng TDD 6 vấn đề kỹ thuật (bảo vệ RMW trên `IP_PTD->PDOR` bằng `App_WritePinAtomic`, sửa phép kiểm tra `xTaskCreate == pdPASS`, cập nhật tức thì lịch gửi khi giảm `tx_period_ms` qua `CMD_SET_RATE`, giữ cờ retry `2 ms` cho `0x101` tức thì khi `MB1` đang bận tạm thời + đồng bộ cờ lỗi CAN, khởi tạo IPC/Task và khóa `BASEPRI` trước `IntCtrl_Ip_Init`, chống tràn ngược tick trong `CanApp_HasRecentActivity`).

### Test Results
| Test | Expected | Actual | Status |
|------|----------|--------|--------|
| Host Unit Tests (`test_can_protocol`, `test_alert_logic`, `test_vehicle_state`, `test_task_logic`) | `0` warning, `0` error, 100% assertions pass | `4/4 PASS` (`gcc -std=c99 -Wall -Wextra -Werror`) | **Passed** |
| Offline ARM Cortex-M4F Build (`arm-none-eabi-gcc` 11.4 + FreeRTOS + `heap_4.c` + `.map` check) | `0` error, `ucHeap` (`12 KB`) nằm gọn trong SRAM, vector `SVC/PendSV/SysTick` khớp | `text=15268 B`, `data=1068 B`, `bss=16072 B`, `ucHeap=0x3000` tại `0x2000013c` | **Passed** |
| EVB Peripheral Bench Test (ADC0 + Debounce + Buzzer/ACK) | Chạy theo `docs/hardware_verification_guide.md` Bước 2 | Chờ nạp lên board S32K144EVB | Pending Hardware |
| CAN Classic 500 kbps TX/RX (`0x100..0x102`, `0x200`) với MCP2515 | Chạy theo `docs/hardware_verification_guide.md` Bước 3 (cần 12V + `120 Ω`) | Chờ đấu nối phần cứng | Pending Hardware |
| CAN Bus-Off Recovery & Hardware Watchdog Reset | Chạy theo `docs/hardware_verification_guide.md` Bước 4 | Chờ đấu nối phần cứng | Pending Hardware |

### Errors
| Error | Resolution |
|-------|------------|
| `ok &= xTaskCreate(...)` không bắt được mã lỗi `-1` (`errCOULD_NOT_ALLOCATE_REQUIRED_MEMORY`) | Đổi sang biểu thức logic `ok = ok && (xTaskCreate(...) == pdPASS)` trong `App_CreateAllTasks()` |
| Nguy cơ Read-Modify-Write chồng chéo trên `IP_PTD->PDOR` giữa `AlertTask` (`PTD15`) và `StatusLedTask` (`PTD16`, `PTD0`) | Bọc `taskENTER_CRITICAL()`/`taskEXIT_CRITICAL()` trong `App_WritePinAtomic()` |
| Đổi `tx_period_ms` từ `1000 ms` xuống `50 ms` chờ hết chu kỳ cũ, và `CanTx_StepOnce` dời nhầm chu kỳ đầu tiên khi `tx_period_ms != 50` | Thêm `has_sent_fast` + tính lại `next_fast_tick = last_fast_tick + tx_period_ms` ngay khi `tx_period_ms` thay đổi |
