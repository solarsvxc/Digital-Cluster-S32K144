# Triển Khai Qt 6 HMI Lên Raspberry Pi 4 (MCP2515 SocketCAN ↔ Arduino Mega 2560)

Hướng dẫn cấu hình **Raspberry Pi OS Bookworm (64-bit / 32-bit)**, bật giao diện **SocketCAN (`can0`)** cho module **MCP2515**, và biên dịch chạy ứng dụng **Qt 6.4+** kết nối với ECU **Arduino Mega 2560 + MCP2515** (`arduino_cluster/`).

---

## 1. Bật SPI & Driver MCP2515 (`can0`) trên Raspberry Pi 4

1. Mở file cấu hình boot `/boot/firmware/config.txt` (hoặc `/boot/config.txt` trên bản cũ) và thêm đúng tần số thạch anh của module MCP2515 (`8000000` nếu dùng thạch anh 8 MHz, hoặc `16000000` nếu 16 MHz):
   ```ini
   dtparam=spi=on
   dtoverlay=mcp2515-can0,oscillator=8000000,interrupt=25
   dtoverlay=spi-bcm2835
   ```
   *(Nối chân: `MCP2515 CS → GPIO8 (CE0)`, `MOSI → GPIO10`, `MISO → GPIO9`, `SCK → GPIO11`, `INT → GPIO25`, cấp `VCC 5V` cho mạch TJA1050/MCP2515 và chia áp/logic 3.3V nếu cần; gắn đủ 2 điện trở `120 Ω` hai đầu `CANH/CANL`).*

2. Khởi động lại Pi 4 và bật `can0` ở tốc độ **`500 kbps`** khớp với `FlexCAN0` trên S32K144:
   ```bash
   sudo ip link set can0 down 2>/dev/null || true
   sudo ip link set can0 up type can bitrate 500000 restart-ms 100
   ip -details link show can0
   ```

3. Kiểm tra nhanh gói tin từ S32K144 trước khi chạy HMI:
   ```bash
   sudo apt install -y can-utils
   candump can0
   # Kỳ vọng thấy: 100#... (50 ms), 101#... (50 ms), 102#... (200 ms)
   ```

---

## 2. Cài Đặt Qt 6 & Biên Dịch trên Raspberry Pi OS Bookworm

```bash
sudo apt update
sudo apt install -y \
  cmake g++ ninja-build \
  qt6-base-dev qt6-declarative-dev \
  qml6-module-qtquick qml6-module-qtquick-controls \
  qml6-module-qtquick-layouts qml6-module-qtquick-shapes \
  qml6-module-qtquick-window fonts-jetbrains-mono
```

Biên dịch & chạy kiểm thử codec CAN:
```bash
cd ~/hmi-automotive/qt-hmi
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
```

---

## 3. Chạy Giao Diện Toàn Màn Hình trên Raspberry Pi 4

- Chế độ cửa sổ desktop (tự co giãn tỷ lệ `1440×856` vừa mọi màn `800×480`, `1024×600`, `1280×720`, `1920×1080`):
  ```bash
  ./build/hmi_automotive_qt --fullscreen --can-iface=can0
  ```
- Chạy trực tiếp trên màn hình không cần desktop (EGLFS/KMS):
  ```bash
  QT_QPA_PLATFORM=eglfs ./build/hmi_automotive_qt --fullscreen --can-iface=can0
  ```
- Phím tắt hữu ích: `F11` bật/tắt toàn màn hình, `1–4` / `B` / `[` `]` / `H` để thử nhanh khi chưa cắm bus CAN. Khi kết nối CAN thật và có lỗi **P1 Khẩn cấp**, nút **"Tắt còi"** trên thanh `AlertBanner` sẽ gửi frame `0x200` (`CMD_ACK_ALERT`) để tắt buzzer trên S32K144.
