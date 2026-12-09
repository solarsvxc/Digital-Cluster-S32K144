# Task Plan: Port Automotive HMI to Qt Design Studio (QML / Qt Quick 6)

## Goal
Chuyển đổi toàn bộ thiết kế và logic của màn hình **HMI Automotive Digital Instrument Cluster** từ `front-end/` (React/TypeScript) sang **Qt Design Studio / Qt Quick 6 (QML)** tại `qt-hmi/`, giữ nguyên 100% bố cục 2 vùng đã chốt, hệ thống màu/font cockpit, 6 cục nhiên liệu, ô số nhiệt độ & ắc quy, sơ đồ xe + 4 lốp TPMS + cửa `OK/OPEN`, thanh số `P/R/N/D` + phanh đỗ, dải cảnh báo ưu tiên P1/P2/P3 và bảng giả lập + cầu nối UART S32K144.

## Phases
- [x] **Phase 1: Discovery & Mapping (`front-end/` → `qt-hmi/`)**
  - Kiểm tra cấu trúc `qt-hmi/` và ánh xạ toàn bộ Design Tokens, Telemetry Signals, Alert Engine, Presets và UI Components sang QML.
- [x] **Phase 2: Qt Design Studio Project & Singleton Modules**
  - Tạo `hmi-automotive.qmlproject`, `qtquickcontrols2.conf`, `imports/HmiTheme/Theme.qml` và `imports/HmiTelemetry/TelemetryStore.qml`.
  - Tạo `content/components/IsoIcon.qml` (vector `QtQuick.Shapes` đổi màu động không cần plugin phụ) và xuất 11 file `.svg` vào `content/assets/icons/`.
- [x] **Phase 3: Core HMI QML Components (`content/components/`)**
  - `TelltaleBar.qml`, `AlertBanner.qml`, `PowertrainZone.qml`, `DriveTPMSZone.qml`.
- [x] **Phase 4: Simulator Drawer & S32K144 Serial Bridge**
  - `SimulatorDrawer.qml`, `content/App.qml` (Timer 1.5Hz, Auto-Drive, phím tắt `1–4`, `B`, `[`, `]`, `H`).
  - `CMakeLists.txt`, `src/main.cpp`, `src/S32K144SerialBridge.h/.cpp` (C++ Qt 6 `QSerialPort` đọc JSON UART `115200 bps` từ S32K144).
- [x] **Phase 5: Static Review & Handoff for Qt Design Studio**
  - Rà soát cảnh báo layout (`Row` → `RowLayout` với `Qt.AlignBaseline`) và kiểm tra cân bằng dấu ngoặc trên toàn bộ 10 file QML/qmlproject.
  - Sẵn sàng mở trực tiếp `qt-hmi/hmi-automotive.qmlproject` trong **Qt Design Studio** hoặc biên dịch `CMakeLists.txt` bằng **Qt Creator (Qt 6.5+)**.
