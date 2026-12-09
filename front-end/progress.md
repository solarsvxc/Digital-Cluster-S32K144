# Progress Log

## 2026-11-23
- **Phase 1 & 2 (Completed)**:
  - Phân tích ảnh sơ đồ tín hiệu gốc và các yêu cầu mở rộng (Gear/EPB, Low Fuel/Overheat, Alert Behavior, TPMS 4 lốp).
  - Lập bản thiết kế 2-pass (`hmi_design_plan.md`) và khởi tạo bộ planning-with-files (`task_plan.md`, `findings.md`, `progress.md`).
- **Phase 3, 4 & 5 (Completed)**:
  - Khởi tạo Vite + React 19 + TypeScript trong `front-end/`.
  - Xây dựng `src/types/telemetry.ts`, `src/engine/alertEngine.ts`, `src/engine/presets.ts`, `src/services/serialBridge.ts`.
  - Xây dựng giao diện cụm đồng hồ 3 vùng (`TelltaleBar`, `PowertrainZone`, `CenterDriveZone`, `ChassisTPMSZone`, `AutomotiveIcons`, `SimulatorDrawer`) và token CSS (`src/styles/tokens.css`).
- **Phase 6 (Completed)**:
  - `npm run build` (`tsc -b && vite build`) thành công trong 583ms, 0 lỗi TypeScript.
  - Đã kiểm thử logic `evaluateAlerts` với kịch bản bình thường và kịch bản đa lỗi đồng thời (Overheat + EPB Driving + Flat Tire + Low Fuel).

- **UI Revision (User Feedback Applied)**:
  - Đổi thanh nhiên liệu thành **6 cục xăng rời** (`fuel-blocks-row`, 6/6 đầy bình, chuyển màu amber/crimson khi thấp).
  - Bỏ thanh tiến trình ở **Nhiệt độ động cơ** và **Ắc quy**, chỉ hiển thị con số và cảnh báo trực tiếp qua màu sắc (`numeric-tile`).
  - Gộp **Tốc độ (`km/h`)** (trên cùng) và **Vị trí số `P/R/N/D` + Phanh đỗ** (dưới cùng) vào cùng section **Áp suất 4 lốp (TPMS)** (`DriveTPMSZone.tsx`), kết hợp dải `AlertBanner` toàn chiều rộng dưới thanh Telltale.
  - Sửa chấm xanh thừa trên cung tốc độ khi `speed === 0`.
