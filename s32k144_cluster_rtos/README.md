# S32K144 FreeRTOS + RTD Firmware — Digital Instrument Cluster (CAN Classic 500 kbps)

Bộ khung mã nguồn và tài liệu cấu hình chuẩn cho vi điều khiển **NXP S32K144EVB-Q100** chạy **FreeRTOS 10.5.1 + S32K1 RTD 2.0.0+ (`_Ip` layer)** trong **S32 Design Studio 3.5 / 3.6**, giao tiếp hai chiều với Digital Cluster (`MCP2515`) qua **CAN Classic 2.0A @ 500 kbps**.

## Cấu Trúc Thư Mục

```text
s32k144_cluster_rtos/
├── docs/
│   ├── s32_config_tools_checklist.md   # Hướng dẫn cấu hình S32CT (Clock, Pins, ADC0, FlexCAN0, WDOG, NVIC)
│   └── hardware_verification_guide.md  # Kịch bản kiểm chứng S32DS, EVB, CAN 500 kbps & Watchdog
├── src/                                # Mã nguồn đưa vào project S32DS
│   ├── FreeRTOSConfig.h                # Cấu hình kernel (80 MHz, 1 kHz, heap_4 12 KB, NVIC prio >= 5)
│   ├── app_config.h                    # Sơ đồ chân EVB/J1/J3/J4, dải quy đổi, ngưỡng P1, CAN IDs, stacks
│   ├── vehicle_state.h / .c            # Shared VehicleState_t, g_stateMutex, override_mask, queues/events
│   ├── can_protocol.h / .c             # Đóng gói Little-Endian 0x100/0x101/0x102 & giải mã 0x200
│   ├── alert_logic.h / .c              # Đánh giá 7 lỗi P1 cục bộ (khớp 1:1 TelemetryStore.qml) & ACK
│   ├── tasks/
│   │   ├── app_tasks.h                 # Prototype 7 task, callbacks & bộ lọc thuần
│   │   ├── task_digital.c              # DigitalInTask (10 ms, debounce 30 ms, SW2 P->R->N->D, SW3 ACK)
│   │   ├── task_analog.c               # AnalogInTask (20 ms, 4 kênh ADC0 + ISR notify, IIR Q4 alpha=0.25)
│   │   ├── task_can.c                  # CanTxTask, CanRxTask, Can0_Callback (re-arm MB3) & Bus-Off guard
│   │   ├── task_alert.c                # AlertTask (50 ms/event, PTD15 Red LED & PTE0 Buzzer)
│   │   └── task_supervisor.c           # SupervisorTask (500 ms Wdog_Ip) & StatusLedTask (PTD16/PTD0)
│   └── main.c                          # Khởi tạo RTD, IPC, 7 task, hooks an toàn & vTaskStartScheduler()
└── tests/                              # Unit test TDD trên host + script cross-compile ARM GCC 11.4
    ├── run_verification.ps1            # Chạy toàn bộ unit test & biên dịch thử ELF + .map cho Cortex-M4F
    ├── test_can_protocol.c
    ├── test_alert_logic.c
    ├── test_vehicle_state.c
    ├── test_task_logic.c
    └── stubs/                          # Stub RTD/FreeRTOS độc lập (CHỈ dùng cho tests/, KHÔNG copy vào S32DS)
```

## Tích Hợp Nhanh Vào S32 Design Studio

1. Thực hiện theo [docs/s32_config_tools_checklist.md](docs/s32_config_tools_checklist.md) để tạo project S32DS (`S32K144` + `RTD 2.0.0+` + `FreeRTOS 10.5.1`) và bấm **Update Code**.
2. Chép toàn bộ nội dung `src/` vào thư mục `src/` của project S32DS (không chép `tests/`).
3. Thêm `${ProjDirPath}/src` và `${ProjDirPath}/src/tasks` vào **Include paths (`-I`)** của trình biên dịch C.
4. Build `Debug_FLASH` và thực hiện kiểm thử phần cứng theo [docs/hardware_verification_guide.md](docs/hardware_verification_guide.md).
