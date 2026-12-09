# Task Plan: Firmware FreeRTOS + RTD cho S32K144 (CAN Classic ↔ MCP2515)

## Goal
Xây dựng tài liệu cấu hình và bộ khung mã nguồn FreeRTOS 10.5.1 + NXP S32K1 RTD 2.0.0+ chạy được trong project S32DS 3.5/3.6 cho vi điều khiển S32K144EVB-Q100, thu thập 15 tín hiệu xe theo cấu hình Hybrid, giao tiếp 2 chiều qua CAN Classic 500 kbps (`FlexCAN0` ↔ `MCP2515`), đánh giá cảnh báo P1 cục bộ (LED đỏ + buzzer) và giám sát toàn bộ task bằng Watchdog phần cứng.

## Next Step
Người dùng tạo project trong S32DS 3.6.10 theo `s32k144_cluster_rtos/docs/s32_config_tools_checklist.md`, chép thư mục `s32k144_cluster_rtos/src/` vào project và thực hiện 4 bước kiểm thử phần cứng thực tế theo `s32k144_cluster_rtos/docs/hardware_verification_guide.md`.

## Current Phase
Hoàn tất triển khai mã nguồn & kiểm chứng biên dịch/TDD (chờ kiểm thử trên phần cứng thật ở Phase 5)

## Phases

### Phase 1: Yêu cầu, Sơ đồ chân & Design Spec
- [x] Xác định nguồn 15 tín hiệu theo cấu hình phần cứng Hybrid (4 biến trở `ADC0`, 6 công tắc ngoài + 2 nút EVB, TPMS & ắc quy mặc định + override qua CAN)
- [x] Chốt nền tảng S32DS 3.5/3.6 + S32K1 RTD 2.0.0+ (`_Ip` layer) + FreeRTOS 10.5.1 + OSIF
- [x] Chốt giao tiếp CAN Classic 500 kbps (`FlexCAN0` `PTE4/PTE5` qua UJA1169 `J13` ↔ `MCP2515`) và ma trận frame `0x100`/`0x101`/`0x102`/`0x200`
- [x] Hoàn thiện và duyệt tài liệu thiết kế `docs/superpowers/specs/2026-12-06-s32k144-freertos-can-design.md`
- **Status:** complete

### Phase 2: Cấu hình S32DS/RTD & Khung Kernel (`FreeRTOSConfig.h`, `app_config.h`)
- [x] Lập checklist cấu hình chi tiết cho S32 Configuration Tools (`Clock_Ip` 80 MHz / SOSC 8 MHz / LPO 128 kHz, `Port_Ci_Port_Ip` pins & pull-ups, `Adc_Ip` ADC0 12-bit, `FlexCAN_Ip` 500 kbps MB0..MB3 & `BOFFREC=0`, `IntCtrl_Ip` priority `>= 5`, `Wdog_Ip` 2000 ms & `debug=false`, `OsIf` = FreeRTOS) tại `s32k144_cluster_rtos/docs/s32_config_tools_checklist.md`
- [x] Tạo `s32k144_cluster_rtos/src/FreeRTOSConfig.h` (`tick=1000 Hz`, `configMAX_PRIORITIES=7`, `heap_4` `12288 B`, `configUSE_TIMERS=0`, `configCHECK_FOR_STACK_OVERFLOW=2`, `configUSE_MALLOC_FAILED_HOOK=1`, `configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY=5`, macro `SVC/PendSV/SysTick`)
- [x] Tạo `s32k144_cluster_rtos/src/app_config.h` (hằng số chân EVB/Header, kênh `ADC0`, dải quy đổi, ngưỡng P1, CAN IDs, stack & priority từng task)
- **Status:** complete

### Phase 3: Các Module Lõi Độc Lập (`vehicle_state`, `can_protocol`, `alert_logic`)
- [x] Tạo `vehicle_state.h` & `vehicle_state.c` (`VehicleState_t`, `g_stateMutex`, snapshot helper, quản lý `override_mask`, `g_alertEvents`, `g_wdogEvents`, `g_canRxQueue`) — pass TDD `test_vehicle_state`
- [x] Tạo `can_protocol.h` & `can_protocol.c` (đóng gói Little-Endian `0x100`/`0x101`/`0x102` và giải mã `0x200` `ACK`/`SET_RATE`/`SET_SIM`/`PING`) — pass TDD `test_can_protocol`
- [x] Tạo `alert_logic.h` & `alert_logic.c` (tính 7 bit `P1_*` đồng bộ với `TelemetryStore.qml`, xử lý giữ & tự xóa `ack_mask`) — pass TDD `test_alert_logic`
- **Status:** complete

### Phase 4: Triển khai 7 Task FreeRTOS, Callbacks & `main.c`
- [x] Tạo `tasks/task_digital.c` (`DigitalInTask` `10 ms`, debounce `30 ms`, `SW2` xoay `P→R→N→D`, `SW3` ACK, notify `CanTxTask` tức thì khi công tắc/số đổi)
- [x] Tạo `tasks/task_analog.c` (`AnalogInTask` `20 ms`, quét tuần tự 4 kênh `ADC0` bằng `Adc_Ip_StartConversion()` + `ADC0` callback notify timeout `10 ms`, lọc IIR Q4 `alpha=0.25`, tôn trọng `override_mask`)
- [x] Tạo `tasks/task_can.c` (`FlexCAN0` callback `RX_COMPLETE` re-arm `FlexCAN_Ip_Receive(..., FALSE)` + `xQueueSendFromISR()`, `CanRxTask` timeout `200 ms`, `CanTxTask` chu kỳ `tx_period_ms` + retry `0x101` tức thì + `0x102` `200 ms` + xử lý `BUSY`/`AbortTransfer` & `can_bus_fault`)
- [x] Tạo `tasks/task_alert.c` (`AlertTask` `50 ms`/event, điều khiển nguyên tử `PTD15` Red LED & `PTE0` Buzzer theo `active_mask`/`unacked_mask`)
- [x] Tạo `tasks/task_supervisor.c` (`SupervisorTask` `500 ms` kiểm tra `g_wdogEvents` với `miss_cnt <= 2` / `1500 ms` trước khi `Wdog_Ip_Service()`, và `StatusLedTask` `50 ms` điều khiển nguyên tử `PTD16` Green `1 Hz` + `PTD0` Blue CAN status / `4 Hz` fault)
- [x] Tạo `main.c` (khởi tạo `Clock_Ip`, `Port_Ci_Port_Ip`, `Adc_Ip` + check calibration, `FlexCAN_Ip`, tạo IPC & 7 task, mask IRQ trước `IntCtrl_Ip` + `CanApp_InitMailboxes` + `Wdog_Ip`, cài StackOverflow/MallocFailed hooks, gọi `vTaskStartScheduler()`)
- **Status:** complete

### Phase 5: Kiểm chứng Build, Ngoại vi, CAN Bus & Watchdog
- [x] Kiểm chứng biên dịch chéo bằng `arm-none-eabi-gcc` 11.4 + FreeRTOS Cortex-M4F + `heap_4.c` (`0 error, 0 warning`, `.text = 15,268 B`, `.bss = 16,072 B`, `ucHeap = 0x3000` đặt gọn tại `0x2000013c` trong SRAM, heap dư ước tính `~5.6 KB` > `5 KB`) và chạy 4 bộ unit test TDD trên host (`100% PASS`)
- [x] Lập kịch bản kiểm chứng phần cứng chi tiết tại `s32k144_cluster_rtos/docs/hardware_verification_guide.md`
- [ ] *(Thực hiện trên board thật)* Test ngoại vi độc lập trên EVB (4 biến trở `ADC0`, `SW2` đổi số, 6 công tắc debounce, còi `PTE0` + LED đỏ `PTD15` & `SW3` ACK + tái kêu khi tái lỗi)
- [ ] *(Thực hiện trên board thật)* Test CAN Classic `500 kbps` (nguồn 12V + `120 Ω`) với MCP2515: bắt đủ `0x100`/`0x101`/`0x102`, kiểm tra `alive_cnt`, gửi lệnh `0x200` (`ACK`, `SET_RATE`, `SET_SIM`, `PING`)
- [ ] *(Thực hiện trên board thật)* Test phục hồi lỗi CAN (`can_bus_fault` trên `PTD0` khi rút dây & Auto Bus-Off Recovery) và WDOG reset khi suspend 1 worker task
- **Status:** offline_verified_pending_hardware

### Phase 6: Rà soát Bàn Giao
- [x] Rà soát độc lập toàn bộ code khung và hướng dẫn tích hợp S32DS đối chiếu với `docs/superpowers/specs/2026-12-06-s32k144-freertos-can-design.md`, khắc phục triệt để 6 lỗi tiềm ẩn (RMW `IP_PTD->PDOR`, kiểm tra `xTaskCreate == pdPASS`, cập nhật tức thì `CMD_SET_RATE`, retry `0x101` khi MB1 bận tạm thời, thứ tự bật IRQ khi boot, chống tràn ngược tick LED CAN)
- [x] Cập nhật trạng thái hoàn tất trong `progress.md` và bàn giao cho người dùng import vào S32DS
- **Status:** complete

## Key Questions
1. Có giữ nguyên cấu trúc S32DS RTD 2.0.0 với `_Ip` drivers không? → Đã chốt **Có**, không ghép chung `driver_gpio.c` / `driver_usart.c` bare-metal cũ.
2. Đường truyền giữa S32K144 và Digital Cluster (MCP2515) đi theo hướng nào? → Đã chốt **FlexCAN0 + UJA1169 (`J13`) ↔ MCP2515 ở 500 kbps**, bỏ UART JSON.

## Decisions Made
| Decision | Rationale |
|----------|-----------|
| Dùng S32K1 RTD 2.0.0+ (`_Ip` layer) + FreeRTOS 10.5.1 + OSIF | Khớp GCC 11.4 / S32DS 3.5+, có sẵn driver CAN/ADC/WDOG/GPIO cho demo nhanh và ổn định |
| Giao tiếp CAN Classic 500 kbps (`0x100`, `0x101`, `0x102` TX; `0x200` RX) | Tương thích trực tiếp với MCP2515 bên Digital Cluster, gói gọn 15 tín hiệu + `alert_mask` trong 3 frame 8-byte, bỏ được `snprintf` float nặng stack |
| Cấu hình phần cứng Hybrid (4 biến trở `ADC0` + 6 công tắc + 2 nút EVB) | Thực tế để đấu nối nhanh trên breadboard; TPMS & ắc quy mặc định ổn định nhưng chỉnh được qua CAN `0x200 SET_SIM` |
| Chia 7 task (`Supervisor`, `DigitalIn`, `AnalogIn`, `CanRx`, `Alert`, `CanTx`, `StatusLed`) + `VehicleState_t` bảo vệ bởi `g_stateMutex` | Tách biệt rõ trách nhiệm, đọc snapshot nhất quán, bọc critical section cho ghi chân trên `IP_PTD` |
| Giám sát `g_wdogEvents` bằng `miss_cnt <= 2` (`1500 ms` < WDOG `2000 ms`) | Cho phép `CanTxTask` đổi `tx_period_ms` lên đến `1000 ms` mà không gây false reset Watchdog |

## Errors Encountered
| Error | Attempt | Resolution |
|-------|---------|------------|
| `S32K144_64_flash.ld` đặt `.bss` ở `m_data_2` (`28 KB`) thay vì `m_data` (`32 KB`) | 1 | `ucHeap` `12 KB` (`0x3000`) đặt gọn an toàn trong cả `m_data` lẫn `m_data_2` (tổng `.bss` = `16,072 B < 28,672 B`) |
| RMW trên `IP_PTD->PDOR`, `ok &= xTaskCreate` với `-1`, và `CanTx_StepOnce` ghi đè `next_fast_tick` ở chu kỳ đầu khi `tx_period_ms != 50` | 1 | Phát hiện qua review độc lập & TDD; bổ sung `App_WritePinAtomic`, so sánh `== pdPASS`, và cờ `has_sent_fast` |

## Notes
- Không sử dụng `PTA4`, `PTC4`, `PTC5`, `PTA10` (SWD/JTAG) và `PTB14..PTB17` (SBC UJA1169 `LPSPI1`).
- Cấp nguồn **12V DC ngoài** cho EVB và gắn **2 điện trở `120 Ω`** trên bus CAN trước khi test CAN thật.
