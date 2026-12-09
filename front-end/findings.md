# Findings: Automotive HMI Requirements & Signal Architecture

## 1. Existing Workspace Context
- Workspace root: `e:\Project\hmi-automotive`
- `front-end/`: Hiện đang trống, là nơi chứa mã nguồn giao diện HMI.
- `S32K144-Board-Learning-Material/`: Tài liệu và bài tập lập trình vi điều khiển ô tô NXP S32K144 (GPIO, Driver, Exercises) — cho thấy HMI front-end nên được thiết kế theo hướng **tách biệt tầng tín hiệu (Telemetry State)** để vừa chạy được với **Simulator UI** trên trình duyệt, vừa dễ dàng nối với dữ liệu thật qua Web Serial / WebSocket từ S32K144.
- `.agent/skills/planning-with-files`: Không tồn tại sẵn trong workspace; đã áp dụng cấu trúc 3 file chuẩn (`task_plan.md`, `findings.md`, `progress.md`) tại `front-end/`.

## 2. Signal Inventory (Gốc + Mở rộng)

| Nhóm | Tín hiệu | Kiểu dữ liệu / Miền giá trị | Ngưỡng & Hành vi |
| :--- | :--- | :--- | :--- |
| **Lighting** | `turn_left`, `turn_right` | `boolean` | Nhấp nháy đồng bộ chu kỳ ~1.5Hz (667ms), mũi tên xanh lá `#22C55E`. |
| **Lighting** | `hazard_light` | `boolean` | Ghi đè kích hoạt cả `turn_left` + `turn_right` nhấp nháy đồng bộ + icon tam giác đỏ. |
| **Driving** | `speed_sim` | `number` (0–240 km/h) | Hiển thị số lớn `tabular-nums` ở trung tâm + vòng cung/thanh tiến trình. |
| **Driving** | `rpm_sim` | `number` (0–8000 RPM) | Gauge bên trái, vùng Redline `>= 6500 RPM` chuyển cảnh báo đỏ. |
| **Powertrain** | `gear_position` *(Mới)* | `'P' \| 'R' \| 'N' \| 'D'` | Highlight vị trí số đang chọn; `R` hiển thị màu hổ phách/đỏ nhẹ để nhận biết lùi. |
| **Powertrain** | `parking_brake` *(Mới)* | `boolean` (Engaged/Released) | Icon `(P)` đỏ khi đang kéo. Nếu `parking_brake === true` và `speed_sim > 0` (hoặc vào số `D`/`R`) -> Kích hoạt cảnh báo Critical. |
| **Fluids & Thermal** | `fuel_sim` | `number` (0–100 %) | `<= 15%`: Cảnh báo Warning (Amber) "Low Fuel"; `<= 7%`: Critical (Red) nhấp nháy icon cây xăng. |
| **Fluids & Thermal** | `coolant_temp_sim` *(Mới)* | `number` (50–130 °C) | Bình thường `70–100°C`; `>= 105°C`: Warning; `>= 115°C`: Critical Overheat (đỏ + banner dừng xe). |
| **Safety** | `door_alert` | `boolean` hoặc 4 cửa `{fl, fr, rl, rr}` | Mở cửa khi `P`: Warning (Amber); Mở cửa khi `speed_sim > 0` hoặc số `D/R`: Critical (Red). |
| **Safety** | `seat_belt_alert` | `boolean` | Chưa thắt dây khi bật khóa / vào số `D/R`: Warning (Amber); khi `speed_sim > 15 km/h`: Critical (Red). |
| **Electrical** | `batteries` | `number` (10.0–15.0 V) | Bình thường `12.4–14.4V`; `< 11.8V` hoặc `> 15.0V`: Cảnh báo ắc quy/máy phát. |
| **Chassis / TPMS** | `tpms` *(Mới)* | `{ fl, fr, rl, rr }` (PSI: 0–50) | Chuẩn: `30–36 PSI`; Cảnh báo nhẹ (Amber): `26–29` hoặc `37–40 PSI`; Nguy hiểm (Red): `< 26` hoặc `> 40 PSI`. |

## 3. Alert Priority Matrix (Hành vi cảnh báo)
1. **Priority 1 — CRITICAL (Đỏ `#EF4444`)**:
   - Engine Overheat (`coolant_temp_sim >= 115°C`)
   - Parking Brake Engaged while Driving (`parking_brake && speed_sim > 0`)
   - Door Open while Driving (`door_alert && speed_sim > 0`)
   - Severe Tire Pressure Loss (`any tire < 26 PSI`)
   - Critical Battery (`batteries < 11.5V`)
   - *Hành vi*: Chiếm vị trí Alert Stage trung tâm, viền/pulse nhẹ có kiểm soát, không tự ẩn cho đến khi hết điều kiện lỗi.
2. **Priority 2 — WARNING (Hổ phách `#F59E0B`)**:
   - Low Fuel (`fuel_sim <= 15%`)
   - Seatbelt Unfastened (`seat_belt_alert` khi đứng yên / tốc độ thấp)
   - Tire Pressure Low/High (`26–29` hoặc `37–40 PSI`)
   - Door Open while Parked (`door_alert && speed_sim === 0`)
   - *Hành vi*: Hiển thị ở Alert Queue dưới dạng pill/banner phụ, cho phép nhấn "Acknowledge" để thu gọn về Telltale icon.
3. **Priority 3 — INFO / STATUS (Xanh lá / Cyan)**:
   - Turn Left / Turn Right / Hazard / Gear Shift feedback.
