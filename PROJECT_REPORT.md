# Báo Cáo Dự Án: Automotive HMI — Digital Instrument Cluster

- **Dự án:** Hệ thống màn hình đồng hồ lái kỹ thuật số cho ô tô (Automotive HMI Digital Instrument Cluster)
- **Workspace:** `e:\Project\hmi-automotive`
- **Ngày hoàn thiện:** 23/11/2026
- **Nền tảng triển khai:**
  1. **Web Prototype & Simulator (`front-end/`)**: Vite + React 19 + TypeScript + Web Serial API
  2. **Qt 6 / Qt Design Studio HMI (`qt-hmi/`)**: Qt Quick 6 (QML) + `QtQuick.Shapes` + C++ `QSerialPort` (CMake)
  3. **Tài liệu phần cứng (`S32K144-Board-Learning-Material/`)**: Vi điều khiển ô tô NXP S32K144 (UART `115200 bps`)

---

## 1. Tổng Quan Mục Tiêu & Phạm Vi Chức Năng

Dự án thiết kế và xây dựng giao diện cụm đồng hồ lái kỹ thuật số (Instrument Cluster) theo chuẩn công thái học buồng lái ô tô (chống chói nền tối, chỉ số dễ liếc nhanh, đèn báo chuẩn ISO-2575), tích hợp đầy đủ **9 tín hiệu gốc** và **4 nhóm chức năng mở rộng**:

### A. 9 Tín hiệu gốc từ sơ đồ hệ thống
| Tín hiệu | Kiểu dữ liệu / Dải giá trị | Mô tả hiển thị |
| :--- | :--- | :--- |
| `turn_left`, `turn_right` | `boolean` | Mũi tên xi-nhan trái/phải (`42px`), nhấp nháy đồng bộ 1.5 Hz (`333ms`). |
| `hazard_light` | `boolean` | Đèn cảnh báo nguy hiểm, ghi đè kích hoạt đồng bộ cả 2 xi-nhan + tam giác đỏ. |
| `speed_sim` | `0–240 km/h` | Số tốc độ cỡ lớn (`tabular-nums`) kèm cung tốc độ nâng cao phía trên. |
| `rpm_sim` | `0–8000 RPM` | Đồng hồ vòng tua 270° (`380×325px`), vùng Redline đỏ từ `≥ 6500 RPM`. |
| `fuel_sim` | `0–100 %` | Hiển thị dạng **6 cục xăng rời (`E–F`)**, đổi màu hổ phách/đỏ khi sắp cạn. |
| `door_alert` (`FL/FR/RL/RR`) | `boolean` | Đèn báo cửa trên Telltale Bar + hiển thị trực tiếp 4 cánh cửa **xanh lá (`OK`)** hoặc **bung cánh hổ phách/đỏ (`OPEN`)** trên sơ đồ xe. |
| `seat_belt_alert` | `boolean` | Cảnh báo dây an toàn (tự nâng từ P2 lên P1 Khẩn cấp khi xe chạy `≥ 15 km/h`). |
| `batteries` | `10.0–15.5 V` | Hiển thị chỉ số điện áp (`V`), đổi màu cảnh báo trực tiếp qua màu sắc số & khung. |

### B. 4 Nhóm chức năng mở rộng theo yêu cầu
1. **Vị trí số (`P / R / N / D`) & Phanh đỗ (`EPB / Parking Brake`)**:
   - Đặt ở **dưới cùng** khu vực tốc độ & TPMS.
   - `D` nhấn xanh cyan, `R` nhấn hổ phách cảnh báo lùi; `Phanh đỗ: Kéo` hiển thị đỏ kèm icon `(P)` trên Telltale Bar.
2. **Nhiên liệu thấp & Quá nhiệt động cơ (`coolant_temp_sim`)**:
   - **Nhiên liệu thấp**: `≤ 15%` bật cảnh báo P2 (Amber), `≤ 7%` nâng lên P1 (Red).
   - **Nhiệt độ động cơ (`50–130°C`)**: Hiển thị dạng chỉ số màu tương tự ắc quy; `≥ 105°C` cảnh báo P2 (Amber), `≥ 115°C` quá nhiệt P1 (Red) yêu cầu dừng xe.
3. **Hành vi cảnh báo phân tầng ưu tiên (`AlertEngine`)**:
   - **P1 — Khẩn cấp (Đỏ `#ef4444`)**: Khóa hiển thị trên dải `AlertBanner` với nhịp pulse viền đến khi hết lỗi (Quá nhiệt `≥ 115°C`, chạy xe khi đang kéo phanh tay, mở cửa khi di chuyển/vào số D-R, lốp `< 26` hoặc `> 40 PSI`, nhiên liệu `≤ 7%`, dây an toàn khi `≥ 15 km/h`, ắc quy `< 11.5V` hoặc `> 15.2V`).
   - **P2 — Cảnh báo (Hổ phách `#f59e0b`)**: Hiển thị theo hàng đợi ưu tiên, cho phép bấm **`Xác nhận`** để thu gọn về thanh Telltale và tự động reset nếu lỗi hết rồi tái phát.
   - **P3 — Thông tin (Cyan `#38bdf8`)**: Thông báo trạng thái như bật đèn Hazard.
4. **Áp suất 4 lốp (`TPMS`: `FL`, `FR`, `RL`, `RR`)**:
   - Sơ đồ khung xe góc nhìn từ trên xuống (`216×336px`) đặt giữa 4 thẻ áp suất lốp.
   - Hỗ trợ chuyển đổi đơn vị **`PSI` / `BAR`**.
   - Ngưỡng màu trực tiếp trên từng bánh xe và thẻ số: Chuẩn `30–36 PSI` (Cyan), Lệch chuẩn `26–29` / `37–40 PSI` (Amber), Nguy hiểm `< 26` / `> 40 PSI` (Red).

---

## 2. Kiến Trúc Hệ Thống

```mermaid
flowchart LR
    S32K["Board NXP S32K144\n(UART 115200 bps JSON)"] --> WebSerial["Web Serial Bridge\n(front-end/serialBridge.ts)"]
    S32K --> QtSerial["C++ QSerialPort Bridge\n(qt-hmi/S32K144SerialBridge)"]
    Sim["Simulator / Phím tắt\n(1-4, B, [, ], H)"] --> WebState["React Telemetry State\n+ alertEngine.ts"]
    WebSerial --> WebState
    QtSerial --> QtStore["QML Singleton\nTelemetryStore.qml"]
    Sim --> QtStore

    WebState --> WebUI["Web HMI Cluster\n(React + SVG + CSS Tokens)"]
    QtStore --> QtUI["Qt 6 HMI Cluster\n(QML + QtQuick.Shapes)"]
```

### Hệ thống Design Tokens (Đồng bộ 1:1 giữa Web và Qt 6)
| Token | Mã màu Hex | Vai trò |
| :--- | :--- | :--- |
| `Cockpit Void` | `#06090f` | Nền buồng lái chống chói ban đêm |
| `Instrument Slate` | `#0e141f` | Bề mặt cụm đồng hồ chính |
| `Instrument Recess` | `#090d16` | Nền lõm cho Telltale Bar, ô chỉ số, thanh số |
| `Hairline Bezel` | `#1e293b` | Đường chia vùng sắc nét `1px` |
| `Primary Readout` | `#f8fafc` | Chữ số tốc độ, vòng tua, thông số bình thường |
| `Telemetry Cyan` | `#38bdf8` | Cung tốc độ/RPM hoạt động, 6 cục nhiên liệu, số `D` |
| `ISO Emerald` | `#22c55e` | Xi-nhan trái/phải, trạng thái cửa đóng kín (`OK`) |
| `ISO Amber` | `#f59e0b` | Cảnh báo P2, số `R`, nhiên liệu thấp, lốp lệch chuẩn |
| `ISO Crimson` | `#ef4444` | Cảnh báo P1, quá nhiệt, phanh đỗ `(P)`, Hazard, Redline |

- **Typography**: `Barlow` (nhãn UI & thông báo cảnh báo) kết hợp `JetBrains Mono` (số tốc độ, RPM, PSI, °C, V đều độ rộng không rung giật).

---

## 3. Quá Trình Thiết Kế & Các Vòng Tinh Chỉnh UI

Dự án được triển khai bài bản theo mô hình **`planning-with-files`** (`task_plan.md`, `findings.md`, `progress.md`) và quy trình thiết kế 2-pass (`frontend-design`), sau đó tinh chỉnh trực tiếp qua 4 vòng kiểm duyệt thực tế:

1. **Vòng 1 — Khởi tạo cụm 3 vùng trên Web (`front-end/`)**: Xây dựng toàn bộ 13+ tín hiệu, bộ máy ưu tiên cảnh báo, bảng giả lập 6 kịch bản và kiểm chứng hiển thị trực quan trên trình duyệt.
2. **Vòng 2 — Tái cấu trúc sang bố cục 2 vùng gọn gàng**:
   - Đổi thanh nhiên liệu thành **6 cục xăng rời** (bỏ chữ `6/6 (100%)`).
   - Bỏ thanh tiến trình ở **Nhiệt độ động cơ** và **Ắc quy**, chỉ hiển thị số và cảnh báo trực tiếp bằng màu sắc.
   - Gộp **Tốc độ (`km/h`)** (trên cùng) + **Áp suất 4 lốp & sơ đồ xe** (ở giữa) + **Vị trí số `P/R/N/D` & Phanh đỗ** (dưới cùng) vào cùng một vùng `DriveTPMSZone`.
   - Đưa `AlertBanner` thành dải ưu tiên toàn chiều rộng ngay dưới thanh `TelltaleBar`.
   - Bổ sung trạng thái **cửa đóng kín màu xanh lá + chữ `OK`** trên sơ đồ xe.
3. **Vòng 3 — Tối ưu tỷ lệ quan sát buồng lái**:
   - Phóng to icon trên `TelltaleBar` **1.5×** (`42px` xi-nhan, `30–33px` đèn báo ISO).
   - Phóng to vòng tua **RPM** lên `380×325px` và sơ đồ xe **1.5×** lên `216×336px` mà không ảnh hưởng cụm `km/h`.
   - Nâng cao cung tốc độ phía trên số `0 km/h` và bỏ chấm xanh thừa khi tốc độ bằng `0`.
4. **Vòng 4 — Port sang Qt 6 / Qt Design Studio (`qt-hmi/`) & tinh gọn cho màn hình thực tế**:
   - Chuyển đổi toàn bộ giao diện, logic `AlertEngine`, icon vector (`IsoIcon.qml` + 11 `.svg`), và cầu nối `QSerialPort` C++ cho S32K144.
   - Gỡ bỏ `SimulatorDrawer` phía dưới trên bản Qt để cụm đồng hồ lấp đầy toàn bộ cửa sổ (`1440×856`).
   - Khắc phục các lỗi tương thích thực tế trên Qt 6 (`font.pixelSize` kiểu nguyên `int`, tương thích rộng Qt 6.5+, căn giữa `TelltaleBar`, giữ đúng chiều cao vùng 2 cột và căn giữa cụm `0 km/h`).

---

## 4. Cấu Trúc Thư Mục Dự Án

### A. Phiên bản Web Prototype & Simulator (`front-end/`)
- Quản lý kế hoạch: `task_plan.md`, `findings.md`, `progress.md`
- Cấu hình dự án: `package.json`, `vite.config.ts`, `tsconfig*.json`, `index.html`
- Mã nguồn `src/`:
  - `types/telemetry.ts` — Kiểu dữ liệu toàn bộ tín hiệu xe
  - `engine/alertEngine.ts` — Bộ máy đánh giá và sắp xếp cảnh báo P1/P2/P3
  - `engine/presets.ts` — 6 kịch bản kiểm thử nhanh
  - `services/serialBridge.ts` — Adapter Web Serial API kết nối S32K144
  - `styles/tokens.css` — Hệ thống design tokens và layout responsive
  - `components/`: `AutomotiveIcons.tsx`, `TelltaleBar.tsx`, `AlertBanner.tsx`, `PowertrainZone.tsx`, `DriveTPMSZone.tsx`, `SimulatorDrawer.tsx`
  - `App.tsx`, `main.tsx`

### B. Phiên bản Qt 6 / Qt Design Studio (`qt-hmi/`)
- Quản lý kế hoạch: `task_plan.md`, `findings.md`, `progress.md`
- Cấu hình Qt: `hmi-automotive.qmlproject`, `CMakeLists.txt`, `hmi-automotive.qrc`, `qtquickcontrols2.conf`
- Modules Singleton `imports/`:
  - `HmiTheme/Theme.qml` & `qmldir`
  - `HmiTelemetry/TelemetryStore.qml` & `qmldir`
- Giao diện QML `content/`:
  - `App.qml`
  - `components/`: `IsoIcon.qml`, `TelltaleBar.qml`, `AlertBanner.qml`, `PowertrainZone.qml`, `DriveTPMSZone.qml`
  - `assets/icons/`: 11 file `.svg` chuẩn ISO (`turn-left`, `turn-right`, `hazard`, `seatbelt`, `door-open`, `fuel`, `coolant-temp`, `battery`, `parking-brake`, `tpms`, `alert-triangle`)
- Backend C++ UART `src/`:
  - `main.cpp`, `S32K144SerialBridge.h`, `S32K144SerialBridge.cpp`

---

## 5. Giao Thức Kết Nối UART Với Board NXP S32K144

Cả hai bản **Web (`Web Serial API`)** và **Qt 6 (`QSerialPort`)** dùng chung một chuẩn gói tin **JSON theo từng dòng (`\n`)** ở tốc độ **`115200 bps` (8N1)**:

```json
{"speed_sim":65,"rpm_sim":2200,"gear_position":"D","parking_brake":false,"fuel_sim":45,"coolant_temp_sim":92,"batteries":13.9,"turn_left":false,"turn_right":false,"hazard_light":false,"door_alert":false,"seat_belt_alert":false,"tpms":{"fl":33,"fr":33,"rl":32,"rr":32}}
```

---

## 6. Kết Quả Kiểm Chứng

- **Bản Web (`front-end/`)**:
  - `npm run build` (`tsc -b && vite build`): Thành công `0` lỗi TypeScript/bundler (~600ms).
  - Kiểm thử logic `evaluateAlerts`: Đạt chính xác thứ tự ưu tiên đa lỗi (`engine_overheat_crit` → `epb_driving_crit` → `tpms_crit` → `fuel_low_warn`) và ngưỡng áp suất lốp.
  - Kiểm thử trực quan trên trình duyệt (`1440×900` & responsive): Đã kiểm tra trạng thái mặc định, `Quá nhiệt động cơ`, `Nhiên liệu thấp`, `Xịt lốp sau trái`, chuyển đổi `PSI/BAR`, và trạng thái cửa `OK` ↔ `OPEN` không lỗi console hay chồng lấn.
- **Bản Qt 6 (`qt-hmi/`)**:
  - Chạy thực tế trên Qt Creator / Qt 6, đã xử lý triệt để các lỗi phát sinh (`font.pixelSize` số nguyên, chiều cao `RowLayout` 2 cột, căn giữa `TelltaleBar` và căn giữa cụm `0 km/h`), đồng thời xóa bảng giả lập phía dưới theo đúng yêu cầu màn hình cockpit sạch.

---

## 7. Hướng Dẫn Chạy Nhanh

### Chạy bản Web Simulator (`front-end/`)
```powershell
cd e:\Project\hmi-automotive\front-end
npm install
npm run dev
# Truy cập http://localhost:5173/
```

### Chạy bản Qt 6 (`qt-hmi/`)
1. **Qt Design Studio**: Mở `qt-hmi/hmi-automotive.qmlproject` và nhấn `Ctrl + R`.
2. **Qt Creator (kèm UART S32K144)**: Mở `qt-hmi/CMakeLists.txt` với bộ kit **Qt 6.5+** (có module `Qt Serial Port`), nhấn Build & Run.
3. **Phím tắt điều khiển nhanh trên cả 2 bản**:
   - `1 / 2 / 3 / 4`: Chuyển số `P / R / N / D`
   - `B`: Bật/tắt phanh đỗ (`EPB`)
   - `[` / `]`: Xi-nhan trái / phải
   - `H`: Đèn cảnh báo nguy hiểm (`Hazard`)
