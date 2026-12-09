# Findings: Qt Design Studio Architecture & Front-end Mapping

## 1. Environment & Workspace Findings
- `qt-hmi/` hiện chỉ có thư mục rỗng `qt-hmi/content/`.
- Trên PATH Windows hiện tại chưa có sẵn CLI `qmake`, `qml`, `pyside6-uic`, hoặc `cmake` — do đó dự án cần cấu trúc chuẩn **Qt Design Studio `.qmlproject`** (có thể mở trực tiếp bằng Qt Design Studio GUI mà không phụ thuộc compiler cục bộ), kèm tùy chọn `CMakeLists.txt` nếu sau này biên dịch ứng dụng C++/Qt6 target nhúng hoặc desktop.

## 2. React (`front-end/`) → Qt Quick / QML Mapping

| Thành phần `front-end/` | Tương đương trong `qt-hmi/` (Qt 6 / QML) | Ghi chú kỹ thuật |
| :--- | :--- | :--- |
| `src/styles/tokens.css` | `imports/HmiTheme/Theme.qml` (Singleton) | Lưu các `readonly property color` (`cockpitVoid: "#06090f"`, `instrumentSlate: "#0e141f"`, `telemetryCyan: "#38bdf8"`, `isoEmerald: "#22c55e"`, `isoAmber: "#f59e0b"`, `isoCrimson: "#ef4444"`). |
| `JetBrains Mono` (`tabular-nums`) | `FontLoader` + `font.family` + `font.features: ({ "tnum": 1 })` | Đảm bảo số `km/h`, `RPM`, `PSI`, `°C`, `V` không bị giật ngang khi cập nhật liên tục. |
| `src/types/telemetry.ts` & `src/engine/alertEngine.ts` | `imports/HmiTelemetry/TelemetryStore.qml` | `QtObject` chứa toàn bộ tín hiệu và hàm JS `evaluateAlerts()`, `getTireStatus()`, `getFuelStatus()`, `getCoolantStatus()`, `getBatteryStatus()`. |
| `src/components/AutomotiveIcons.tsx` | `content/assets/icons/*.svg` + `Image` / `MultiEffect` | Tách 11 icon SVG ra file riêng; dùng `MultiEffect` (`colorization: 1.0`, `colorizationColor`) hoặc `ColorOverlay` để đổi màu động (tối `#253349`, xanh lá, hổ phách, đỏ). |
| `src/components/TelltaleBar.qml` | `content/components/TelltaleBar.qml` | `RowLayout` / `GridLayout` 3 phần (`92px` | `fillWidth` | `92px`), mũi tên `42×42`, 8 icon `30–33px` trong ô `54×48`. `Timer { interval: 333; repeat: true }` cho nhịp 1.5 Hz. |
| `src/components/AlertBanner.qml` | `content/components/AlertBanner.qml` | `Rectangle` toàn chiều rộng (`implicitHeight: 50`), `SequentialAnimation` đổi opacity viền cho P1 Critical. |
| `src/components/PowertrainZone.tsx` | `content/components/PowertrainZone.qml` | Đồng hồ RPM `380×325` dùng `Shape` + `PathAngleArc` (track, redline ≥6500, active sweep) + `Repeater` 9 vạch `0..8`; 6 cục xăng dùng `Repeater { model: 6 }`; 2 ô số `Nhiệt độ động cơ` & `Ắc quy`. |
| `src/components/DriveTPMSZone.tsx` | `content/components/DriveTPMSZone.qml` | Cung tốc độ dùng `Shape` + `PathQuad` nâng cao phía trên `0 km/h`; TPMS 4 lốp (`FL/FR/RL/RR`) + `Shape` khung xe `216×336` với 4 thanh cửa xanh `OK` / cánh mở `OPEN`; thanh `P/R/N/D` + `Phanh đỗ (EPB)` ở dưới cùng. |
| `src/components/SimulatorDrawer.tsx` | `content/components/SimulatorDrawer.qml` | Drawer đóng/mở mượt bằng `Behavior on implicitHeight`, 6 nút preset, `Slider` & `Button` chuẩn Qt Quick Controls 2 (`QtQuick.Controls`). |
| `src/services/serialBridge.ts` | `backend/SerialBridge.h/.cpp` (C++ `QSerialPort`) | Nhận chuỗi JSON từng dòng qua UART `115200 bps` từ board S32K144 và cập nhật trực tiếp vào `TelemetryStore`. |

## 3. Lưu ý tương thích Qt Design Studio
- Dùng **Qt Quick 6.5+** (`import QtQuick`, `import QtQuick.Controls`, `import QtQuick.Layouts`, `import QtQuick.Shapes`).
- Tránh các cú pháp JS quá mới không hỗ trợ trong QML engine (ví dụ optional chaining lồng nhau phức tạp hoặc TypeScript types); viết JS thuần ES6 sạch trong `.qml` / `.js`.
- Tất cả kích thước, khoảng cách, màu sắc phải đồng nhất với bản web đã duyệt ở `front-end/`.
