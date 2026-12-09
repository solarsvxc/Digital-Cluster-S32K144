# Progress Log (Qt Design Studio Port)

## 2026-11-23
- **Phase 1 (Completed)**:
  - Khởi tạo bộ `planning-with-files` tại `qt-hmi/` (`task_plan.md`, `findings.md`, `progress.md`) và lập bản thiết kế `qt_design_plan.md`.
- **Phase 2 (Completed)**:
  - Tạo `hmi-automotive.qmlproject`, `qtquickcontrols2.conf`, module singleton `HmiTheme` (`Theme.qml`) và `HmiTelemetry` (`TelemetryStore.qml`).
  - Tạo `IsoIcon.qml` (11 biểu tượng ISO chuẩn vector bằng `QtQuick.Shapes`) và xuất 11 file `.svg` vào `content/assets/icons/`.
- **Phase 3 & 4 (Completed)**:
  - Tạo đầy đủ `TelltaleBar.qml`, `AlertBanner.qml`, `PowertrainZone.qml`, `DriveTPMSZone.qml`, `SimulatorDrawer.qml`, và `App.qml`.
  - Tạo cầu nối C++ Qt 6 `QSerialPort` (`CMakeLists.txt`, `src/main.cpp`, `src/S32K144SerialBridge.h/.cpp`) sẵn sàng nối trực tiếp board S32K144 qua UART `115200 bps`.
- **Phase 5 (Completed)**:
  - Sửa cảnh báo QML `anchors.baseline` trong `Row` sang `RowLayout` + `Qt.AlignBaseline`.
  - Xác nhận cân bằng cú pháp trên toàn bộ 10 file `.qml` / `.qmlproject` (máy hiện chưa cài `qmllint` trong `C:\Qt` hoặc PATH nên cần mở kiểm thử trực quan bằng Qt Design Studio / Qt Creator).

- **UI Update (Qt HMI)**:
  - Đã xóa `SimulatorDrawer.qml` và gỡ phần bảng điều khiển giả lập phía dưới khỏi `App.qml`; khung cụm đồng hồ nay tự co giãn lấp đầy cửa sổ (`1440×856`), không cần thanh cuộn.
