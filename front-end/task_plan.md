# Task Plan: Automotive HMI Instrument Cluster

## Goal
Thiết kế và xây dựng màn hình **HMI Automotive (Digital Instrument Cluster)** cho ô tô, tích hợp đầy đủ các tín hiệu từ sơ đồ hiện có (`turn left`, `turn right`, `hazzard light`, `speed_sim`, `fuel_sim`, `door alert`, `seat belt alert`, `rpm_sim`, `batteries`) và mở rộng các chức năng mới:
1. **Vị trí số & Phanh tay**: Hiển thị `P / R / N / D` và trạng thái phanh đỗ (Parking Brake).
2. **Nhiên liệu thấp & Quá nhiệt động cơ**: Cảnh báo mức nhiên liệu thấp (`fuel_sim`) và nhiệt độ/quá nhiệt nước làm mát động cơ (`coolant_temp_sim`).
3. **Hành vi cảnh báo (Alert Behavior)**: Phân tầng ưu tiên (Critical / Warning / Info), hàng đợi thông báo, telltale icons, và logic xung đột an toàn (vd: vào số D/R khi phanh tay đang kéo hoặc cửa chưa đóng).
4. **Áp suất 4 lốp (TPMS)**: Hiển thị áp suất 4 bánh xe (FL, FR, RL, RR) theo PSI/Bar kèm cảnh báo ngưỡng thấp/xịt lốp/quá áp.

## Phases
- [x] **Phase 1: Discovery & Requirements Mapping**
  - Đối chiếu danh sách tín hiệu trong sơ đồ gốc (`media_1795420211118_10f2a54e.png`).
  - Bổ sung tín hiệu mới cho Gear/EPB, Coolant Temp, TPMS 4 lốp và Alert Engine.
- [x] **Phase 2: Frontend Design Plan (2-Pass Critique)**
  - Pass 1: Xác định Color Tokens, Typography (`tabular-nums`), Layout ASCII Wireframe (3-zone cockpit + collapsible Simulator Drawer).
  - Pass 2: Rà soát chống lỗi thiết kế AI-generic, tối ưu khả năng đọc nhanh khi lái xe (glanceability) và cấu trúc Alert Priority.
- [x] **Phase 3: Project Setup & Architecture (`front-end/`)**
  - Khởi tạo ứng dụng Vite + React + TypeScript tại `front-end/`.
  - Thiết kế `src/types/telemetry.ts` và bộ máy đánh giá cảnh báo `src/engine/alertEngine.ts`.
- [x] **Phase 4: Core HMI Cluster Implementation**
  - Top Telltale Bar (`TelltaleBar.tsx`, `AutomotiveIcons.tsx`).
  - Left Zone (`PowertrainZone.tsx`: RPM SVG Gauge, Coolant Temp, Fuel Level, Battery Voltage).
  - Center Zone (`CenterDriveZone.tsx`: Digital Speedometer, Gear P/R/N/D, Parking Brake badge, Priority Alert Stage).
  - Right Zone (`ChassisTPMSZone.tsx`: Top-down Vehicle Silhouette, 4-Tire TPMS PSI/BAR + 4-Door Open overlay).
- [x] **Phase 5: Signal Simulator & S32K144 Bridge Readiness**
  - `SimulatorDrawer.tsx`: Kịch bản mẫu nhanh, thanh trượt/công tắc toàn bộ tín hiệu, phím tắt bàn phím, chế độ Chạy thử tự động.
  - `serialBridge.ts`: Kết nối Web Serial API (UART 115200 bps, JSON line-delimited) sẵn sàng cho board S32K144.
- [x] **Phase 6: Verification & Visual Audit**
  - Kiểm tra `tsc -b && vite build` không lỗi.
  - Kiểm thử logic ưu tiên cảnh báo đa lỗi trên `alertEngine.ts`.
