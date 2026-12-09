<div align="center">

**TRƯỜNG ĐẠI HỌC CÔNG NGHỆ THÔNG TIN VÀ TRUYỀN THÔNG VIỆT – HÀN**  
**KHOA KỸ THUẬT MÁY TÍNH VÀ ĐIỆN TỬ**

---

<br>

# BÁO CÁO ĐỒ ÁN CHUYÊN NGÀNH 2

### ĐỀ TÀI:
## THIẾT KẾ VÀ TRIỂN KHAI HỆ THỐNG MÀN HÌNH ĐỒNG HỒ LÁI KỸ THUẬT SỐ Ô TÔ (DIGITAL INSTRUMENT CLUSTER) TRÊN S32K144 VÀ QT 6 HMI

<br>

| | |
| :--- | :--- |
| **Sinh viên thực hiện:** | **Nguyễn Nguyên Dương** — MSV: `23CE017` — `duongnn.23ce@vku.udn.vn` |
| | **Lê Anh Trường** — MSV: `23CE068` — `truongla.23ce@vku.udn.vn` |
| **Giảng viên hướng dẫn:** | **TS. Vương Công Đạt** |

<br>

**Đà Nẵng, năm 2026**

</div>

---

## LỜI CẢM ƠN

Trước tiên, chúng em xin gửi lời cảm ơn chân thành đến Ban Giám hiệu Trường Đại học Công nghệ Thông tin và Truyền thông Việt – Hàn (VKU), quý thầy cô Khoa Kỹ thuật Máy tính và Điện tử đã trang bị cho chúng em nền tảng kiến thức chuyên môn vững chắc về hệ thống nhúng, vi điều khiển và lập trình giao diện trong suốt thời gian học tập tại trường.

Đặc biệt, chúng em xin bày tỏ lòng biết ơn sâu sắc đến **TS. Vương Công Đạt** — Giảng viên hướng dẫn đã tận tình định hướng đề tài, góp ý chuyên môn, theo dõi sát sao và hỗ trợ chúng em giải quyết nhiều vướng mắc kỹ thuật trong suốt quá trình nghiên cứu, thiết kế và hoàn thiện báo cáo Đồ án Chuyên ngành 2.

Mặc dù đã có nhiều cố gắng trong quá trình tìm hiểu, thiết kế và kiểm chứng hệ thống, do giới hạn về thời gian và điều kiện thiết bị thực nghiệm thực tế, báo cáo khó tránh khỏi những thiếu sót nhất định. Chúng em rất mong nhận được những ý kiến đóng góp quý báu từ quý thầy cô để hoàn thiện đề tài tốt hơn.

<div align="right">

*Đà Nẵng, tháng 12 năm 2026*  
**Nhóm sinh viên thực hiện**  
Nguyễn Nguyên Dương – Lê Anh Trường

</div>

---

## NHẬN XÉT CỦA GIẢNG VIÊN HƯỚNG DẪN

......................................................................................................................................................  
......................................................................................................................................................  
......................................................................................................................................................  
......................................................................................................................................................  
......................................................................................................................................................  
......................................................................................................................................................  
......................................................................................................................................................  
......................................................................................................................................................  
......................................................................................................................................................  
......................................................................................................................................................  
......................................................................................................................................................  
......................................................................................................................................................  

<div align="right">

*Đà Nẵng, ngày ...... tháng ...... năm 2026*  
**Giảng viên hướng dẫn**  
*(Ký và ghi rõ họ tên)*

</div>

---

## MỤC LỤC

- [LỜI CẢM ƠN](#lời-cảm-ơn)
- [NHẬN XÉT CỦA GIẢNG VIÊN HƯỚNG DẪN](#nhận-xét-của-giảng-viên-hướng-dẫn)
- [DANH MỤC BẢNG BIỂU](#danh-mục-bảng-biểu)
- [DANH MỤC HÌNH ẢNH](#danh-mục-hình-ảnh)
- [LỜI NÓI ĐẦU](#lời-nói-đầu)
- [TỔNG QUAN ĐỀ TÀI](#tổng-quan-đề-tài)
- [CHƯƠNG 1. TỔNG QUAN VỀ ĐỀ TÀI](#chương-1-tổng-quan-về-đề-tài)
  - [1.1. Đặt vấn đề và bối cảnh ứng dụng](#11-đặt-vấn-đề-và-bối-cảnh-ứng-dụng)
  - [1.2. Hiện trạng kỹ thuật và các giải pháp tham khảo](#12-hiện-trạng-kỹ-thuật-và-các-giải-pháp-tham-khảo)
  - [1.3. Mục tiêu, đối tượng và phạm vi thực hiện](#13-mục-tiêu-đối-tượng-và-phạm-vi-thực-hiện)
  - [1.4. Phương pháp nghiên cứu và quy trình phát triển](#14-phương-pháp-nghiên-cứu-và-quy-trình-phát-triển)
- [CHƯƠNG 2. CƠ SỞ LÝ THUYẾT](#chương-2-cơ-sở-lý-thuyết)
  - [2.1. Vi điều khiển ô tô NXP S32K144 và bộ driver RTD](#21-vi-điều-khiển-ô-tô-nxp-s32k144-và-bộ-driver-rtd)
  - [2.2. Hệ điều hành thời gian thực FreeRTOS 10.5.1](#22-hệ-điều-hành-thời-gian-thực-freertos-1051)
  - [2.3. Giao thức truyền thông CAN Classic 2.0A](#23-giao-thức-truyền-thông-can-classic-20a)
  - [2.4. Nền tảng phần cứng Raspberry Pi 4, MCP2515 (SocketCAN) và Qt 6 / QML](#24-nền-tảng-phần-cứng-raspberry-pi-4-mcp2515-socketcan-và-qt-6--qml)
- [CHƯƠNG 3. THIẾT KẾ HỆ THỐNG](#chương-3-thiết-kế-hệ-thống)
  - [3.1. Kiến trúc tổng thể hệ thống](#31-kiến-trúc-tổng-thể-hệ-thống)
  - [3.2. Thiết kế phần cứng và phân bổ chân kết nối](#32-thiết-kế-phần-cứng-và-phân-bổ-chân-kết-nối)
  - [3.3. Thiết kế kiến trúc phần mềm nhúng trên S32K144](#33-thiết-kế-kiến-trúc-phần-mềm-nhúng-trên-s32k144)
  - [3.4. Thiết kế giao thức CAN Classic 500 kbps và cầu nối dữ liệu HMI](#34-thiết-kế-giao-thức-can-classic-500-kbps-và-cầu-nối-dữ-liệu-hmi)
  - [3.5. Thiết kế giao diện Qt 6 HMI và bộ máy cảnh báo phân tầng](#35-thiết-kế-giao-diện-qt-6-hmi-và-bộ-máy-cảnh-báo-phân-tầng)
- [CHƯƠNG 4. XÂY DỰNG MÔ HÌNH VÀ THỰC NGHIỆM](#chương-4-xây-dựng-mô-hình-và-thực-nghiệm)
  - [4.1. Môi trường phát triển và công cụ xây dựng](#41-môi-trường-phát-triển-và-công-cụ-xây-dựng)
  - [4.2. Xây dựng và cấu hình Firmware S32K144 (`s32k144_cluster_rtos`)](#42-xây-dựng-và-cấu-hình-firmware-s32k144-s32k144_cluster_rtos)
  - [4.3. Triển khai Raspberry Pi 4 (SocketCAN + MCP2515) và ứng dụng Qt 6 HMI (`qt-hmi`)](#43-triển-khai-raspberry-pi-4-socketcan--mcp2515-và-ứng-dụng-qt-6-hmi-qt-hmi)
  - [4.4. Phương pháp thực nghiệm và các kịch bản kiểm thử](#44-phương-pháp-thực-nghiệm-và-các-kịch-bản-kiểm-thử)
- [CHƯƠNG 5. KẾT QUẢ VÀ KẾT LUẬN](#chương-5-kết-quả-và-kết-luận)
  - [5.1. Kết quả đạt được](#51-kết-quả-đạt-được)
  - [5.2. Đánh giá ưu điểm và hạn chế](#52-đánh-giá-ưu-điểm-và-hạn-chế)
  - [5.3. Kết luận và hướng phát triển](#53-kết-luận-và-hướng-phát-triển)
- [TÀI LIỆU THAM KHẢO](#tài-liệu-tham-khảo)

---

## DANH MỤC BẢNG BIỂU

- **Bảng 1.** Kế hoạch và tiến độ thực hiện đồ án.
- **Bảng 2.** Danh mục 15 tín hiệu thu thập và hiển thị trên cụm đồng hồ lái.
- **Bảng 3.** Thông số kỹ thuật cơ bản của vi điều khiển NXP S32K144.
- **Bảng 4.** Cấu hình Bit Timing cho bus CAN Classic 500 kbps trên FlexCAN0.
- **Bảng 5.** Bảng phân bổ chân trên bo mạch NXP S32K144EVB-Q100 (cấu hình Hybrid 15 tín hiệu).
- **Bảng 6.** Bảng kết nối giao tiếp SPI giữa Raspberry Pi 4 và module MCP2515.
- **Bảng 7.** Bảng cấu hình cây xung nhịp hệ thống (`Clock_Ip`) và các ngoại vi S32K144.
- **Bảng 8.** Bảng phân bổ 7 Task FreeRTOS, mức ưu tiên và dung lượng Stack.
- **Bảng 9.** Đặc tả các khung truyền CAN Classic 500 kbps (`0x100`, `0x101`, `0x102`, `0x200`).
- **Bảng 10.** Bảng Design Tokens màu sắc và kiểu chữ đồng bộ trên Qt 6 HMI (`Theme.qml`).
- **Bảng 11.** Bảng quy tắc phân tầng và ngưỡng cảnh báo P1 / P2 / P3 (`AlertEngine`).
- **Bảng 12.** Danh sách công cụ và phiên bản phần mềm sử dụng trong đồ án.
- **Bảng 13.** Cấu trúc tệp mã nguồn firmware `s32k144_cluster_rtos/`.
- **Bảng 14.** Cấu trúc tệp mã nguồn ứng dụng Qt 6 HMI (`qt-hmi/`).
- **Bảng 15.** Kết quả kiểm thử đơn vị (Host TDD) trên bộ test C99 (`-Wall -Wextra -Werror`).
- **Bảng 16.** Thống kê sử dụng bộ nhớ Flash/SRAM của firmware `s32k144_cluster_rtos.elf`.
- **Bảng 17.** Kết quả kiểm chứng giao diện Qt 6 HMI theo kịch bản cảnh báo và phím tắt.
- **Bảng 18.** Khung ghi nhận kết quả đo thực tế trên cặp phần cứng S32K144EVB ↔ Raspberry Pi 4 (`MCP2515`).

---

## DANH MỤC HÌNH ẢNH

- **Hình 1.** Cấu trúc khung chuẩn CAN Classic 2.0A (Standard 11-bit ID).
- **Hình 2.** Sơ đồ khối kiến trúc tổng thể hệ thống Digital Instrument Cluster.
- **Hình 3.** Sơ đồ luồng dữ liệu, đồng bộ `VehicleState_t` và giám sát Watchdog giữa 7 Task FreeRTOS.
- **Hình 4.** Sơ đồ bố cục giao diện 2 vùng của Qt 6 HMI (`1440×856`).

---

## LỜI NÓI ĐẦU

Trong kỷ nguyên công nghiệp ô tô hiện đại và xe điện thông minh (SDV – *Software-Defined Vehicle*), buồng lái kỹ thuật số (*Digital Cockpit*) ngày càng giữ vai trò trung tâm trong trải nghiệm người lái và an toàn vận hành. Thay thế cho cụm đồng hồ cơ học truyền thống vốn cố định về bố cục và hạn chế khả năng cảnh báo ngữ cảnh, màn hình đồng hồ lái kỹ thuật số (**Digital Instrument Cluster**) cho phép hiển thị trực quan tốc độ, vòng tua động cơ, vị trí số, mức nhiên liệu, nhiệt độ nước làm mát, điện áp ắc quy, áp suất từng lốp (TPMS) và các cảnh báo an toàn theo mức độ ưu tiên.

Bên cạnh yếu tố thẩm mỹ và công thái học giao diện người–máy (HMI), một hệ thống cụm đồng hồ đạt chuẩn công nghiệp ô tô còn đòi hỏi kiến trúc phân tách rõ ràng giữa **khối thu thập & giám sát thời gian thực** (chạy trên vi điều khiển chuẩn ô tô kết hợp hệ điều hành thời gian thực RTOS và mạng truyền thông CAN) với **khối xử lý đồ họa** (chạy trên nền tảng máy tính nhúng có khả năng tăng tốc phần cứng và hiển thị đa lớp).

Xuất phát từ định hướng thực tiễn đó, nhóm chúng em thực hiện đề tài **"Thiết kế và triển khai hệ thống màn hình đồng hồ lái kỹ thuật số ô tô (Digital Instrument Cluster) trên S32K144 và Qt 6 HMI"**. Trong đề tài này, khối ECU thu thập tín hiệu và xử lý an toàn cục bộ được xây dựng trên bo mạch **NXP S32K144EVB-Q100** sử dụng **FreeRTOS 10.5.1** và **S32K1 RTD 2.0.0+**, trao đổi dữ liệu qua bus **CAN Classic 500 kbps** tới bo mạch **Raspberry Pi 4** gắn module **MCP2515 (SPI / SocketCAN)** vận hành giao diện **Qt 6 / QML**.

Báo cáo trình bày có hệ thống từ cơ sở lý thuyết, kiến trúc phần cứng – phần mềm, giao thức truyền thông CAN, quá trình xây dựng và kiểm thử hướng kiểm thử (TDD) cho đến kết quả đạt được và hướng phát triển tiếp theo.

---

## TỔNG QUAN ĐỀ TÀI

1. **Tên đề tài:**  
   Thiết kế và triển khai hệ thống màn hình đồng hồ lái kỹ thuật số ô tô (Digital Instrument Cluster) trên S32K144 và Qt 6 HMI.
2. **Lý do chọn đề tài:**  
   - Giao diện cụm đồng hồ lái trên ô tô hiện đại chuyển dịch mạnh sang nền tảng số hóa, đòi hỏi độ trễ thấp, khả năng cảnh báo phân tầng rõ ràng theo tiêu chuẩn ISO-2575 và tính ổn định cao.
   - Vi điều khiển **NXP S32K144** (Cortex-M4F, hỗ trợ FlexCAN, ADC 12-bit, Watchdog và chuẩn công nghiệp AEC-Q100) kết hợp **FreeRTOS** là nền tảng thực hành tiêu biểu cho kỹ thuật nhúng ô tô.
   - **Raspberry Pi 4** kết hợp module **MCP2515 (SocketCAN)** và **Qt 6 / QML** cung cấp môi trường triển khai HMI hiệu năng cao, sát với mô hình phân tách ECU – Cluster trong công nghiệp.
3. **Mục tiêu và nhiệm vụ nghiên cứu:**  
   - *Mục tiêu:* Xây dựng hoàn chỉnh kiến trúc firmware thời gian thực trên S32K144 thu thập 15 tín hiệu xe, truyền nhận hai chiều qua CAN Classic 500 kbps, tự giám sát an toàn cục bộ và hiển thị đồng bộ trên màn hình Qt 6 HMI chạy trên Raspberry Pi 4.
   - *Nhiệm vụ:* (i) Nghiên cứu phần cứng S32K144EVB-Q100, RTD `_Ip`, FreeRTOS 10.5.1, giao thức CAN 2.0A, MCP2515/SocketCAN và Qt 6 QML; (ii) Thiết kế sơ đồ chân Hybrid 15 tín hiệu, kiến trúc 7 task RTOS và bộ khung CAN `0x100/0x101/0x102/0x200`; (iii) Lập trình firmware theo phương pháp TDD và xây dựng giao diện Qt 6 chuẩn Design Tokens; (iv) Kiểm chứng bằng unit test, biên dịch chéo ARM Cortex-M4F, chạy thử giao diện Qt 6 và thiết lập kịch bản đo kiểm trên phần cứng thật.
4. **Mô tả hệ thống:**  
   Hệ thống gồm hai nút chức năng liên kết qua bus CAN 500 kbps:
   - **Nút ECU (S32K144EVB-Q100):** Đọc 4 kênh analog (`ADC0` cho tốc độ, vòng tua, nhiệt độ động cơ, nhiên liệu), 2 nút nhấn EVB (`SW2` đổi số `P→R→N→D`, `SW3` xác nhận còi) và 6 công tắc tín hiệu thân xe (`xi-nhan trái/phải`, `hazard`, `phanh đỗ EPB`, `dây an toàn`, `cửa xe`); quản lý 7 task trên FreeRTOS, tự đánh giá 7 lỗi khẩn cấp P1 cục bộ (bật LED đỏ và còi báo ngay cả khi mất HMI) và giám sát bằng Hardware Watchdog (`2000 ms`).
   - **Nút Digital Cluster (Raspberry Pi 4 + MCP2515 + Qt 6 HMI):** Tiếp nhận gói tin từ bus CAN qua `MCP2515` (giao tiếp SPI, `SocketCAN can0`), hiển thị cụm đồng hồ 2 vùng (`PowertrainZone` và `DriveTPMSZone`), thanh `TelltaleBar` chuẩn ISO-2575 và dải `AlertBanner` phân tầng `P1/P2/P3`.
5. **Đối tượng và phạm vi nghiên cứu:**  
   - *Đối tượng:* Firmware điều khiển thời gian thực trên NXP S32K144, giao thức CAN Classic 2.0A, cấu hình MCP2515/SocketCAN trên Raspberry Pi 4 và ứng dụng đồ họa Qt 6 QML.
   - *Phạm vi:* Tập trung triển khai và kiểm chứng hệ thống trên cấu hình Hybrid 15 tín hiệu (biến trở + công tắc mô phỏng cảm biến thực, TPMS & ắc quy giữ giá trị mặc định và cho phép ghi đè kiểm thử qua CAN RX `0x200`). Bản nguyên mẫu Web (`front-end/`) chỉ được xem là bước thiết kế tiền nhiệm chốt giao diện trước khi port sang Qt 6.
6. **Phương pháp nghiên cứu:**  
   - Nghiên cứu lý thuyết từ tài liệu kỹ thuật chính thức (NXP Reference Manual, RTD User Guide, FreeRTOS, SocketCAN, Qt 6, ISO-2575).
   - Thiết kế mô-đun hóa theo đặc tả kỹ thuật (*Spec-Driven Design*) và phát triển hướng kiểm thử (*TDD*) với bộ stub độc lập trên host trước khi biên dịch chéo cho ARM Cortex-M4F.
   - Thực nghiệm giao diện trực quan trên Qt 6 (`1440×856`) và xây dựng quy trình kiểm chứng 4 bước trên phần cứng thực tế.
7. **Kế hoạch thực hiện:**

| STT | Thời gian | Nội dung thực hiện |
| :---: | :--- | :--- |
| 1 | Từ 10/09/2026 đến 08/10/2026 | Lên ý tưởng, nghiên cứu tài liệu S32K144, CAN, Qt 6 và chuẩn bị linh kiện |
| 2 | Từ 10/10/2026 đến 03/11/2026 | Thiết kế giao diện HMI, nguyên mẫu thiết kế, chuyển đổi sang Qt 6 QML |
| 3 | Từ 04/11/2026 đến 25/11/2026 | Thiết kế kiến trúc FreeRTOS + CAN 500 kbps, lập trình firmware TDD và biên dịch ARM GCC |
| 4 | Từ 26/11/2026 đến 06/12/2026 | Tích hợp kịch bản kiểm chứng Raspberry Pi 4 + Qt 6 và hoàn thành báo cáo |

*Bảng 1. Kế hoạch và tiến độ thực hiện đồ án.*

---

# CHƯƠNG 1. TỔNG QUAN VỀ ĐỀ TÀI

## 1.1. Đặt vấn đề và bối cảnh ứng dụng

Trên các phương tiện ô tô thế hệ cũ, cụm đồng hồ sau vô-lăng (*Instrument Cluster*) được cấu tạo từ các đồng hồ kim cơ học kết hợp đèn sợi đốt rời rạc. Cấu trúc này có nhược điểm là không thể tái cấu trúc bố cục hiển thị theo ngữ cảnh lái, khó truyền đạt thông điệp cảnh báo chi tiết (như phân biệt bánh xe nào bị non hơi, hoặc lý do phát sinh cảnh báo nguy hiểm) và thiếu khả năng cập nhật phần mềm linh hoạt.

Trong kiến trúc điện – điện tử ô tô hiện đại, các dữ liệu vận hành từ cảm biến động cơ, hộp số, hệ thống phanh, thân xe (BCM) và cảm biến áp suất lốp (TPMS) được thu thập bởi các bộ điều khiển điện tử (ECU) rồi truyền tải đồng bộ qua mạng **CAN** (*Controller Area Network*) lên cụm đồng hồ kỹ thuật số. Để đáp ứng đồng thời hai yêu cầu khắt khe:
1. **Tính xác định thời gian thực (*Real-Time Determinism*) và an toàn chức năng:** Thu thập cảm biến, lọc nhiễu, phát hiện sự cố khẩn cấp (quá nhiệt động cơ, chạy xe khi đang kéo phanh đỗ, mở cửa khi xe di chuyển...) phải diễn ra ổn định theo chu kỳ mili-giây và có cơ chế tự phục hồi khi treo tác vụ hoặc lỗi đường truyền.
2. **Công thái học và khả năng đọc nhanh (*Glanceability*):** Giao diện màn hình phải sử dụng nền tối chống chói ban đêm, biểu tượng đèn báo tuân thủ chuẩn **ISO-2575**, các con số không bị rung giật khi thay đổi liên tục (`tabular-nums`) và sắp xếp cảnh báo theo mức độ ưu tiên để tránh gây nhiễu tâm lý người lái.

Việc kết hợp giữa một vi điều khiển chuẩn ô tô (**NXP S32K144** chạy **FreeRTOS**) làm nút ECU thu thập – giám sát an toàn, với một máy tính nhúng (**Raspberry Pi 4** gắn **MCP2515** chạy **Qt 6 HMI**) làm màn hình hiển thị tạo thành một mô hình nghiên cứu vừa sát với kiến trúc thực tế trên xe hơi, vừa phù hợp để sinh viên làm chủ toàn bộ chuỗi công nghệ từ tầng thanh ghi phần cứng đến tầng giao diện người dùng.

## 1.2. Hiện trạng kỹ thuật và các giải pháp tham khảo

Khi tiếp cận bài toán thiết kế Digital Instrument Cluster ở quy mô học thuật và nguyên mẫu kỹ thuật, có hai hướng triển khai phổ biến:

- **Hướng 1 — Lập trình bare-metal đơn luồng kết nối UART nối tiếp:** Vi điều khiển chạy một vòng lặp `while(1)` tuần tự đọc ADC, kiểm tra phím bấm rồi đóng gói chuỗi văn bản/JSON gửi qua UART lên máy tính. Cách tiếp cận này đơn giản khi khởi đầu, nhưng bộc lộ hạn chế lớn khi số lượng tín hiệu tăng lên: thao tác đọc ADC hoặc truyền chuỗi UART dài dễ làm trễ chu kỳ quét phím, thiếu cơ chế bảo vệ dữ liệu dùng chung, không có truyền thông chuẩn ô tô (CAN bus) và không tự đánh giá được cảnh báo khẩn cấp độc lập khi màn hình gặp sự cố.
- **Hướng 2 — Phân tầng ECU (FreeRTOS + CAN Classic) kết hợp Cluster Host (Linux + Qt 6):** Toàn bộ việc lấy mẫu tín hiệu, lọc nhiễu, truyền nhận CAN và giám sát an toàn được tách thành các tác vụ (Task) có mức ưu tiên rõ ràng trên FreeRTOS, bảo vệ bằng Watchdog phần cứng. Cụm hiển thị tách riêng sang Raspberry Pi 4 chạy Qt 6, giao tiếp qua bus CAN tốc độ `500 kbps`.

Trong dự án này, nhóm đã trải qua giai đoạn xây dựng nguyên mẫu giao diện ban đầu trên nền tảng Web (`front-end/`) để kiểm nghiệm bố cục buồng lái và hệ thống màu sắc (Design Tokens), sau đó **chuyển đổi toàn bộ giao diện sang Qt 6 / QML (`qt-hmi/`)** hướng tới triển khai trên **Raspberry Pi 4**, đồng thời nâng cấp hoàn toàn phần nhúng lên **kiến trúc FreeRTOS + RTD + CAN Classic 500 kbps (`s32k144_cluster_rtos/`)**.

## 1.3. Mục tiêu, đối tượng và phạm vi thực hiện

Đề tài hướng tới xây dựng hoàn chỉnh hệ thống hiển thị đồng hồ lái gồm **15 tín hiệu** (kết hợp 9 nhóm tín hiệu gốc và 4 nhóm chức năng mở rộng) được liệt kê chi tiết trong Bảng 2.

| STT | Nhóm tín hiệu | Tên biến / Tín hiệu | Dải giá trị / Kiểu | Vai trò trên hệ thống |
| :---: | :--- | :--- | :--- | :--- |
| 1 | Xi-nhan trái | `turn_left` | `bool` | Mũi tên xanh lá trên Telltale Bar, nhấp nháy 1.5 Hz (`333 ms`) |
| 2 | Xi-nhan phải | `turn_right` | `bool` | Mũi tên xanh lá trên Telltale Bar, nhấp nháy 1.5 Hz (`333 ms`) |
| 3 | Đèn nguy hiểm | `hazard_light` | `bool` | Ghi đè nháy đồng bộ cả 2 xi-nhan + tam giác đỏ + cảnh báo P3 |
| 4 | Tốc độ xe | `speed_sim` | `0 – 240.0 km/h` | Số lớn trung tâm + cung tốc độ; tham gia logic P1 dây an toàn/EPB |
| 5 | Vòng tua máy | `rpm_sim` | `0 – 8000 RPM` | Đồng hồ cung 270°, vùng Redline đỏ từ `≥ 6500 RPM` |
| 6 | Mức nhiên liệu | `fuel_sim` | `0 – 100 %` | Thanh 6 cục rời (`E–F`), cảnh báo P2 (`≤ 15%`) và P1 (`≤ 7%`) |
| 7 | Nhiệt độ nước làm mát | `coolant_temp_sim` | `50 – 130 °C` | Chỉ số màu số học; cảnh báo P2 (`≥ 105°C`) và P1 quá nhiệt (`≥ 115°C`) |
| 8 | Điện áp ắc quy | `batteries` | `10.0 – 15.5 V` | Đổi màu trực tiếp; cảnh báo P1 khi `< 11.5 V` hoặc `> 15.2 V` |
| 9 | Cửa xe (`FL/FR/RL/RR`) | `door_alert` / `doors_mask` | 4-bit `bool` | Đèn báo cửa + sơ đồ xe từ trên xuống (`OK` xanh / `OPEN` cam-đỏ) |
| 10 | Dây an toàn | `seat_belt_alert` | `bool` | P2 khi đứng yên/chậm; tự nâng lên P1 khẩn cấp khi tốc độ `≥ 15 km/h` |
| 11 | Vị trí số | `gear_position` | `P / R / N / D` | Thanh chọn số cuối vùng `DriveTPMSZone`; `D` cyan, `R` hổ phách |
| 12 | Phanh đỗ điện tử | `parking_brake` (EPB) | `bool` | Icon `(P)` đỏ; kích hoạt P1 khẩn cấp nếu xe chạy (`speed > 0`) |
| 13–15 | Áp suất 4 lốp (TPMS) | `tpms_fl/fr/rl/rr` | `0 – 50.0 PSI` | Hỗ trợ đổi đơn vị `PSI/BAR`; 3 mức màu chuẩn/cảnh báo/nguy hiểm |

*Bảng 2. Danh mục 15 tín hiệu thu thập và hiển thị trên cụm đồng hồ lái.*

**Phạm vi nghiên cứu và triển khai:**
- Trọng tâm báo cáo đi sâu vào hai thành phần cốt lõi trong workspace: firmware nhúng **`s32k144_cluster_rtos/`** (NXP S32K144 + FreeRTOS + RTD + CAN Classic 500 kbps) và ứng dụng hiển thị **`qt-hmi/`** (Qt 6 QML hướng triển khai trên Raspberry Pi 4 + MCP2515).
- Cấu hình phần cứng trên bo mạch S32K144EVB-Q100 áp dụng phương án **Hybrid 15 tín hiệu**: 4 biến trở thật trên `ADC0`, 2 nút nhấn trên EVB và 6 công tắc ngoài cho 10 tín hiệu động; 5 tín hiệu còn lại (điện áp ắc quy và 4 lốp TPMS) giữ giá trị mặc định ổn định và cho phép ghi đè qua bản tin CAN RX `0x200` (`CMD_SET_SIM`) để kiểm thử đầy đủ mọi kịch bản cảnh báo.

## 1.4. Phương pháp nghiên cứu và quy trình phát triển

Đồ án được triển khai theo quy trình kỹ thuật chặt chẽ gồm bốn bước:
1. **Nghiên cứu và lập đặc tả (*Specification-First*):** Khảo sát sơ đồ chân thực tế của bo mạch `S32K144EVB-Q100`, tránh xung đột các chân dành riêng (`SWD/JTAG`, `LPSPI1` nối chip `UJA1169`), chốt ánh xạ CAN ID, định dạng byte Little-Endian và đồng bộ ngưỡng cảnh báo 1:1 giữa firmware C và `TelemetryStore.qml`.
2. **Phát triển hướng kiểm thử (*TDD – Test-Driven Development*):** Các khối logic thuần (`can_protocol`, `alert_logic`, `vehicle_state`, bộ lọc IIR và máy trạng thái CAN/Digital) được viết unit test chạy trên máy host bằng trình biên dịch `MinGW GCC` với cờ nghiêm ngặt `-Wall -Wextra -Werror` trước khi ghép vào phần cứng.
3. **Biên dịch chéo và kiểm tra phân bổ bộ nhớ:** Toàn bộ firmware + nhân FreeRTOS + `heap_4.c` được biên dịch chéo bằng `arm-none-eabi-gcc 11.4` (thuộc bộ công cụ S32 Design Studio 3.6) để kiểm tra file `.elf` và bản đồ bộ nhớ `.map`.
4. **Kiểm chứng giao diện và kịch bản phần cứng:** Kiểm tra trực quan Qt 6 HMI ở độ phân giải `1440×856` và xây dựng quy trình 4 bước kiểm thử trên bo mạch S32K144EVB ↔ Raspberry Pi 4 (`MCP2515`).

---

# CHƯƠNG 2. CƠ SỞ LÝ THUYẾT

## 2.1. Vi điều khiển ô tô NXP S32K144 và bộ driver RTD

**NXP S32K144** là vi điều khiển 32-bit thuộc dòng S32K1xx đạt chuẩn độ tin cậy ô tô **AEC-Q100 Grade 1**, sử dụng lõi **ARM Cortex-M4F** tích hợp bộ xử lý dấu phẩy động đơn chính xác (FPU) và tập lệnh DSP. Trong đề tài, nhóm sử dụng bo mạch đánh giá **S32K144EVB-Q100** (gói LQFP-100).

| Thông số kỹ thuật | Giá trị / Đặc điểm trên S32K144 |
| :--- | :--- |
| Lõi vi xử lý | ARM Cortex-M4F, xung nhịp tối đa 112 MHz (cấu hình chạy **80 MHz**) |
| Bộ nhớ | **512 KB** Flash (P-Flash), **64 KB** SRAM (`SRAM_L` 32 KB + `SRAM_U` 32 KB) |
| Bộ chuyển đổi tương tự (ADC) | 2 module `ADC0`/`ADC1` 12-bit (`0..4095`), hỗ trợ hiệu chuẩn nội & ngắt hoàn tất |
| Truyền thông CAN | 3 module `FlexCAN` (trong đó `FlexCAN0` hỗ trợ CAN Classic và CAN FD) |
| Giám sát an toàn | Hardware Watchdog (`WDOG`), bộ đếm LPO nội 128 kHz độc lập với PLL chính |
| Nguồn & Transceiver trên EVB | Tích hợp sẵn **SBC UJA1169** nối nội qua `LPSPI1` và `PTE4/PTE5` (`CAN0_RX/TX`) |

*Bảng 3. Thông số kỹ thuật cơ bản của vi điều khiển NXP S32K144.*

> *[Placeholder chèn ảnh: Ảnh chụp / sơ đồ khối bo mạch NXP S32K144EVB-Q100 và các jumper nguồn/CAN]*

Một lưu ý phần cứng quan trọng trên `S32K144EVB-Q100` là bộ thu phát CAN `UJA1169` nằm ở chế độ ngủ khi chỉ cấp nguồn USB 5V; bo mạch cần được cấp **nguồn ngoài 12V DC** (giữ jumper `J107` ở vị trí mặc định) để đưa `UJA1169` vào trạng thái hoạt động (*Forced Normal Mode*) trên chân `J13 (CANH/CANL)`.

Về mặt phần mềm driver, hệ thống sử dụng bộ **NXP S32K1 Real-Time Drivers (RTD) phiên bản 2.0.0+** ở tầng **Low-Level IP (`_Ip`, non-AUTOSAR)** sinh mã cấu hình từ **S32 Configuration Tools (S32CT)**. Các module `_Ip` sử dụng gồm: `Clock_Ip`, `Port_Ci_Port_Ip`, `Gpio_Dio_Ip`, `IntCtrl_Ip`, `Adc_Ip`, `FlexCAN_Ip`, `Wdog_Ip` và lớp trừu tượng hệ điều hành `OsIf` (cấu hình dùng backend FreeRTOS).

## 2.2. Hệ điều hành thời gian thực FreeRTOS 10.5.1

**FreeRTOS** là nhân hệ điều hành thời gian thực mã nguồn mở gọn nhẹ, phù hợp với vi điều khiển tài nguyên hạn chế như Cortex-M4F. Trong đồ án, FreeRTOS được cấu hình theo chế độ **lập lịch ưu tiên có trưng dụng (*Preemptive Priority Scheduling*)** với tần số tick `1000 Hz` (`1 ms/tick`):
- **Quản lý bộ nhớ động (`heap_4.c`):** Dành cố định `12 KB` (`configTOTAL_HEAP_SIZE = 12288`) trong vùng `m_data` của SRAM để cấp phát một lần lúc khởi động cho các task, mutex, queue và event group, tránh phân mảnh bộ nhớ khi chạy dài hạn.
- **Bảo vệ vùng găng và ngắt an toàn (`BASEPRI`):** Cortex-M4F trên S32K144 dùng 4 bit ưu tiên NVIC (`0..15`, số càng nhỏ ưu tiên càng cao). Mức ngưỡng `configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY` được đặt bằng **`5`**. Mọi ngắt ngoại vi (`ADC0`, `FlexCAN0`) gọi API FreeRTOS (`FromISR`) phải cấu hình độ ưu tiên **`≥ 5`** (cụ thể là **`6`**) để cơ chế `taskENTER_CRITICAL()` hoạt động an toàn.
- **Cơ chế đồng bộ IPC:**
  - `Mutex` (`g_stateMutex`): Bảo vệ cấu trúc dữ liệu dùng chung `VehicleState_t` khi nhiều task đọc/ghi đồng thời.
  - `Queue` (`g_canRxQueue`): Hàng đợi 8 phần tử truyền bản tin `0x200` giải mã từ `Can0_Callback` sang `CanRxTask`.
  - `EventGroup` (`g_wdogEvents` và `g_alertEvents`): Cho phép từng task báo nhịp sống (*heartbeat bit*) về `SupervisorTask` và đánh thức `AlertTask` tức thì khi có sự cố hoặc thao tác xác nhận (`ACK`).
  - `Task Notification`: Đánh thức `AnalogInTask` ngay khi `ADC0` chuyển đổi xong trong ISR và kích hoạt `CanTxTask` gửi khẩn khung `0x101` khi trạng thái đèn báo thay đổi.

## 2.3. Giao thức truyền thông CAN Classic 2.0A

**CAN (*Controller Area Network*)** là chuẩn bus truyền thông nối tiếp vi sai (*differential pair* `CANH`/`CANL`) chống nhiễu cao, hoạt động theo cơ chế đa chủ (*multi-master*) và phân xử bus không phá hủy dựa trên mã định danh (**Arbitration ID** — ID càng nhỏ độ ưu tiên càng cao).

```text
+-----+-------------+-----+-----+-----+------------------+-------+-----+-----+-----+
| SOF | 11-bit ID   | RTR | IDE | r0  | DLC (4 bit = 8)  | Data  | CRC | ACK | EOF |
| (1) | (0x100..200)| (0) | (0) | (0) | 0..8 Bytes       | 0..64b| 16b |  2b |  7b |
+-----+-------------+-----+-----+-----+------------------+-------+-----+-----+-----+
```
*Hình 1. Cấu trúc khung chuẩn CAN Classic 2.0A (Standard 11-bit ID).*

Hệ thống sử dụng **CAN Classic 2.0A** (Standard 11-bit ID, `DLC = 8` bytes) ở tốc độ **500 kbps**. Để `FlexCAN0` trên S32K144 khớp chính xác tốc độ truyền với module `MCP2515` phía Raspberry Pi 4 (thạch anh 8 MHz hoặc 16 MHz), xung PE Clock cho `FlexCAN0` được chọn là `SOSCDIV2_CLK = 8 MHz`, chia theo 16 *Time Quanta* (`TQ`) cho mỗi bit:

| Tham số Bit Timing | Giá trị thiết lập | Giải thích |
| :--- | :---: | :--- |
| Nguồn xung CAN (`PE Clock`) | `8 MHz` | Từ `SOSCDIV2_CLK`, sai số tần số `0.00%` tại `500 kbps` |
| Bộ chia trước (`Prescaler`) | `1` (`PRESDIV = 0`) | Tần số $f_{\text{TQ}} = 8\text{ MHz} \Rightarrow 1\text{ TQ} = 125\text{ ns}$ |
| Tổng số TQ mỗi bit | `16 TQ` | $16 \times 125\text{ ns} = 2000\text{ ns} \Rightarrow 500\text{ kbps}$ |
| Phân đoạn bit (`Sync + Prop + PSeg1 + PSeg2`) | `1 + 5 + 7 + 3 = 16 TQ` | Điểm lấy mẫu (*Sample Point*) $= \frac{1 + 5 + 7}{16} = \mathbf{81.25\%}$ |
| Độ rộng nhảy đồng bộ (`RJW`) | `2 TQ` | Bù sai lệch pha xung nhịp giữa hai nút mạng |
| Tự phục hồi Bus-Off (`BOFFREC`) | `0` (Enable Auto-Recovery) | Tự động kết nối lại bus khi sự cố nhiễu vật lý chấm dứt |

*Bảng 4. Cấu hình Bit Timing cho bus CAN Classic 500 kbps trên FlexCAN0.*

## 2.4. Nền tảng phần cứng Raspberry Pi 4, MCP2515 (SocketCAN) và Qt 6 / QML

Để tách biệt phần thu thập dữ liệu thời gian thực khỏi tác vụ dựng đồ họa độ phân giải cao (`1440×856`), màn hình cụm đồng hồ được đặt trên **Raspberry Pi 4 Model B** chạy hệ điều hành **Raspberry Pi OS (Linux)**:
- **Kết nối CAN trên Raspberry Pi 4 qua MCP2515:** Module **MCP2515** (tích hợp bộ điều khiển CAN SPI và IC thu phát `TJA1050`/`MCP2551`) kết nối với Raspberry Pi 4 qua bus **SPI0**. Nhân Linux hỗ trợ sẵn trình điều khiển `mcp251x` thuộc kiến trúc **SocketCAN**, ánh xạ module phần cứng thành giao diện mạng chuẩn `can0` ở tốc độ `500000 bps`. Nhờ SocketCAN, việc giám sát gói tin (`candump can0`), gửi lệnh thử nghiệm (`cansend can0 200#...`) hay kết nối vào ứng dụng C++/Qt 6 trở nên đồng nhất và chuẩn hóa. *(Lưu ý an toàn phần cứng: GPIO của Raspberry Pi 4 dùng mức logic `3.3V`, do đó module MCP2515 cần cấp `3.3V` cho phần logic SPI hoặc dùng mạch chuyển mức nếu dùng phiên bản 5V).*
- **Nền tảng Qt 6 / QML:** Qt 6 cho phép thiết kế giao diện buồng lái mượt mà thông qua ngôn ngữ khai báo **QML** kết hợp tăng tốc phần cứng đồ họa, thư viện vẽ hình học vector **`QtQuick.Shapes`** (vẽ cung tròn RPM và tốc độ sắc nét ở mọi độ phân giải), icon **SVG** chuẩn ISO-2575 và cơ chế **Property Binding** phản ứng tức thì khi dữ liệu trong `TelemetryStore.qml` thay đổi. Phía tầng C++ (`CMake`, `QObject`, `Signals & Slots`) đảm nhiệm giao tiếp thiết bị ngoại vi và đẩy dữ liệu lên QML theo thời gian thực.

---

# CHƯƠNG 3. THIẾT KẾ HỆ THỐNG

## 3.1. Kiến trúc tổng thể hệ thống

Hệ thống được thiết kế theo mô hình **2 nút mạng phân tách** liên kết hai chiều qua bus **CAN Classic 500 kbps**:

```mermaid
flowchart LR
    subgraph HW_IN["Tín hiệu đầu vào (Hybrid 15 tín hiệu)"]
        ADC["4 Biến trở ADC0\nSpeed, RPM, Coolant, Fuel"]
        SW["6 Công tắc ngoài + 2 Nút EVB\nTurn L/R, Hazard, EPB, Seatbelt, Door, Gear, ACK"]
    end

    subgraph S32K["ECU Node: NXP S32K144EVB-Q100 (FreeRTOS 10.5.1 + RTD)"]
        TASKS["7 Tasks FreeRTOS\nDigitalIn / AnalogIn / CanTx / CanRx\nAlert / StatusLed / Supervisor"]
        P1_LOCAL["Đánh giá 7 lỗi P1 cục bộ\nLED Đỏ PTD15 + Còi PTE0"]
        WDOG["Hardware WDOG\n2000 ms"]
        FLEXCAN["FlexCAN0 + SBC UJA1169"]
        TASKS --> P1_LOCAL
        TASKS --> WDOG
        TASKS --> FLEXCAN
    end

    subgraph CAN_BUS["Bus CAN Classic 2.0A @ 500 kbps (120 Ω hai đầu)"]
        FRAMES["TX: 0x100, 0x101, 0x102\nRX: 0x200 (ACK, RATE, SET_SIM, PING)"]
    end

    subgraph RPI4["Cluster Host: Raspberry Pi 4 (Raspberry Pi OS)"]
        MCP["Module MCP2515 (SPI0)\nSocketCAN can0 @ 500 kbps"]
        QT_BRIDGE["Lớp tiếp nhận dữ liệu\n(SocketCAN Adapter / S32K144SerialBridge)"]
        QT_STORE["TelemetryStore.qml\n+ AlertEngine P1/P2/P3"]
        QT_UI["Qt 6 QML Cluster (1440×856)\nTelltaleBar + AlertBanner\nPowertrainZone + DriveTPMSZone"]
        MCP --> QT_BRIDGE --> QT_STORE --> QT_UI
    end

    ADC --> TASKS
    SW --> TASKS
    FLEXCAN <--> FRAMES <--> MCP
```

*Hình 2. Sơ đồ khối kiến trúc tổng thể hệ thống Digital Instrument Cluster.*

Luồng dữ liệu hoạt động khép kín theo hai chiều:
- **Chiều Telemetry (S32K144 → Raspberry Pi 4):** S32K144 lấy mẫu cảm biến và công tắc, lọc nhiễu, đóng gói thành 3 khung CAN (`0x100`, `0x101`, `0x102`) phát lên bus `CANH/CANL` theo chu kỳ định sẵn (hoặc phát tức thì đối với khung `0x101` khi có thay đổi đèn báo/P1). Raspberry Pi 4 nhận gói tin qua `MCP2515` (`can0`), cập nhật `TelemetryStore.qml` và tái dựng hình ảnh trên Qt 6 HMI.
- **Chiều Điều khiển & Kiểm thử (Raspberry Pi 4 → S32K144):** Từ phía Cluster (hoặc công cụ `cansend` trên Pi 4), lệnh `0x200` được gửi xuống S32K144 để xác nhận còi (`CMD_ACK_ALERT`), thay đổi tần suất gửi `0x100` (`CMD_SET_RATE` trong dải `20–1000 ms`), ghi đè giá trị kiểm thử (`CMD_SET_SIM` cho TPMS/ắc quy/tín hiệu mô phỏng) hoặc kiểm tra kết nối (`CMD_PING`).

## 3.2. Thiết kế phần cứng và phân bổ chân kết nối

### 3.2.1. Phân bổ chân trên NXP S32K144EVB-Q100

Theo đặc tả trong `s32k144_cluster_rtos/src/app_config.h`, các chân dành riêng trên bo mạch được giữ nguyên tuyệt đối để tránh mất kết nối nạp/debug hoặc hỏng giao tiếp SBC:
- **Debug SWD / JTAG:** `PTA4`, `PTC4`, `PTC5`, `PTA10`.
- **SBC UJA1169 (`LPSPI1`):** `PTB14`, `PTB15`, `PTB16`, `PTB17`.

Bảng 5 tổng hợp phân bổ toàn bộ chân ngoại vi sử dụng:

| Nhóm ngoại vi | Tín hiệu | Chân MCU (Header EVB) | Cấu hình RTD | Quy ước mức logic / Dải đo |
| :--- | :--- | :--- | :--- | :--- |
| **FlexCAN0** | `CAN0_RX` / `CAN0_TX` | `PTE4` / `PTE5` (nội SBC) | `ALT5` | Nối sẵn `UJA1169` → `J13 CANH/CANL` |
| **Analog (`ADC0`)** | `speed_sim` | `PTC14` (`ADC0_SE12`) | Analog (`MUX=0`) | Biến trở `RV1` tích hợp trên EVB (`0–240.0 km/h`) |
| | `rpm_sim` | `PTB0` (`J4-05`, `ADC0_SE4`) | Analog (`MUX=0`) | Biến trở ngoài #1 (`0–8000 RPM`) |
| | `coolant_temp_sim` | `PTB1` (`J4-07`, `ADC0_SE5`) | Analog (`MUX=0`) | Biến trở ngoài #2 (`50–130 °C`) |
| | `fuel_sim` | `PTA6` (`J4-09`, `ADC0_SE2`) | Analog (`MUX=0`) | Biến trở ngoài #3 (`0–100 %`) |
| **Digital Input** | `BTN_GEAR_NEXT` | `PTC12` (`SW2` trên EVB) | GPIO Input | Active-high (`1` = nhấn, xoay vòng `P→R→N→D`) |
| | `BTN_ALERT_ACK` | `PTC13` (`SW3` trên EVB) | GPIO Input | Active-high (`1` = nhấn, xác nhận tắt còi P1) |
| | `turn_left` / `turn_right` | `PTB8` (`J1-05`) / `PTB9` (`J1-07`) | Pull-up nội | Active-low (gạt xuống `GND` = bật) |
| | `hazard_light` / `parking_brake` | `PTB10` (`J1-09`) / `PTB11` (`J1-11`) | Pull-up nội | Active-low (gạt xuống `GND` = bật) |
| | `seat_belt_alert` / `door_alert` | `PTD5` (`J1-12`) / `PTD3` (`J1-14`) | Pull-up nội | Active-low (`GND` = chưa thắt dây / mở cửa) |
| **Digital Output** | `LED_BLUE_CAN` / `LED_GREEN_HB` | `PTD0` / `PTD16` (RGB EVB) | GPIO Output | Active-low (`0` = sáng) — `StatusLedTask` |
| | `LED_RED_ALERT` | `PTD15` (RGB EVB) | GPIO Output | Active-low (`0` = sáng) — `AlertTask` |
| | `BUZZER_OUT` | `PTE0` (`J3-06`) | GPIO Output | Active-high (`1` = kêu) — `AlertTask` |

*Bảng 5. Bảng phân bổ chân trên bo mạch NXP S32K144EVB-Q100 (cấu hình Hybrid 15 tín hiệu).*

### 3.2.2. Kết nối phần cứng Raspberry Pi 4 và module MCP2515

Phía Cluster sử dụng **Raspberry Pi 4** nối với module **MCP2515** qua giao diện **SPI0** theo Bảng 6. Hai đầu đường dây `CANH` – `CANL` nối giữa `J13` (S32K144EVB) và cổng domino của `MCP2515` được mắc song song điện trở đầu cuối `120 Ω` nhằm triệt tiêu phản xạ sóng tín hiệu ở tốc độ `500 kbps`.

| Chân trên MCP2515 | Chức năng | Chân trên Raspberry Pi 4 (Header 40-pin) | Ghi chú kỹ thuật |
| :--- | :--- | :--- | :--- |
| `VCC` | Nguồn cấp | Pin 1 (`3.3V`) hoặc Pin 2 (`5V` nếu tách logic) | Bảo đảm mức logic `SPI` đưa về Pi 4 không vượt quá `3.3V` |
| `GND` | Mass chung | Pin 6 (`GND`) | Nối mass chung hệ thống |
| `CS` | Chip Select SPI0 | Pin 24 (`GPIO8 / CE0`) | Chọn chip MCP2515 trên kênh `SPI0.0` |
| `SI` (`MOSI`) | Dữ liệu Master → Slave | Pin 19 (`GPIO10 / SPI0_MOSI`) | Truyền lệnh cấu hình và khung TX từ Pi 4 |
| `SO` (`MISO`) | Dữ liệu Slave → Master | Pin 21 (`GPIO9 / SPI0_MISO`) | Đọc khung CAN RX từ MCP2515 |
| `SCK` | Xung nhịp SPI | Pin 23 (`GPIO11 / SPI0_SCLK`) | Xung đồng bộ SPI |
| `INT` | Ngắt phần cứng | Pin 22 (`GPIO25`) | Báo cho driver `mcp251x` khi có frame mới |

*Bảng 6. Bảng kết nối giao tiếp SPI giữa Raspberry Pi 4 và module MCP2515.*

## 3.3. Thiết kế kiến trúc phần mềm nhúng trên S32K144

### 3.3.1. Cấu hình xung nhịp và nguyên tắc khởi tạo an toàn

Hệ thống dùng thạch anh ngoài `SOSC = 8 MHz`, nhân tần qua `SPLL` lên `160 MHz` để cấp cho lõi và các ngoại vi theo Bảng 7.

| Miền xung / Ngoại vi | Giá trị cấu hình | Vai trò trong hệ thống |
| :--- | :--- | :--- |
| `CORE_CLK` / `SYS_CLK` | `80 MHz` | Xung nhịp lõi Cortex-M4F và `SysTick` (`1 kHz` = `1 ms/tick`) |
| `BUS_CLK` | `40 MHz` | Xung nhịp bus ngoại vi nội |
| `SOSCDIV2_CLK` | `8 MHz` | Nguồn xung PE Clock cho `FlexCAN0` (`500 kbps`) |
| `FIRCDIV2_CLK` / `SOSCDIV2` | `8 MHz` | Nguồn xung lấy mẫu cho `ADC0` 12-bit |
| `LPO_CLK` | `128 kHz` | Nguồn xung độc lập cho Hardware Watchdog (`WDOG`, timeout `2000 ms`) |

*Bảng 7. Bảng cấu hình cây xung nhịp hệ thống (`Clock_Ip`) và các ngoại vi S32K144.*

Trong hàm `App_BootInitBeforeScheduler()` (`src/main.c`), thứ tự khởi tạo được thiết kế nghiêm ngặt nhằm tránh ngắt ngoại vi bắn vào khi các đối tượng FreeRTOS chưa sẵn sàng: (1) Khởi tạo Clock và Pin Mux; (2) Đưa toàn bộ LED và còi về trạng thái tắt an toàn; (3) Khởi tạo và hiệu chuẩn `ADC0`, khởi tạo `FlexCAN0`; (4) Tạo toàn bộ `Mutex`, `Queue`, `EventGroup` và 7 Task (`App_CreateAllTasks`); (5) Khóa ngắt bằng `portDISABLE_INTERRUPTS()` để giữ `BASEPRI`; (6) Bật `IntCtrl_Ip_Init()`, kích hoạt `MB3` RX (`CanApp_InitMailboxes`), bật `Wdog_Ip_Init()` và gọi `vTaskStartScheduler()`.

### 3.3.2. Phân chia 7 Task FreeRTOS và cơ chế đồng bộ

Toàn bộ firmware chia thành **7 Task** tách biệt trách nhiệm rõ ràng, giao tiếp thông qua cấu trúc dùng chung `VehicleState_t` được bảo vệ bởi `g_stateMutex` (`timeout = 10 ms`) và các nguyên thủy IPC như Hình 3 và Bảng 8.

```mermaid
flowchart TB
    ISR_ADC["ISR: Adc0_ConvCompleteNotif\n(NVIC Prio = 6)"] -->|vTaskNotifyGiveFromISR| T_ANA["AnalogInTask\nPrio 4 | 20 ms"]
    ISR_CAN["ISR: Can0_Callback\n(NVIC Prio = 6)"] -->|xQueueSendFromISR| Q_RX["g_canRxQueue (8)"]
    Q_RX --> T_CRX["CanRxTask\nPrio 3 | Event"]

    T_DIG["DigitalInTask\nPrio 4 | 10 ms\nDebounce 30 ms"] <-->|g_stateMutex| STATE["VehicleState_t\n(Shared Snapshot\n+ override_mask)"]
    T_ANA <-->|g_stateMutex| STATE
    T_CRX <-->|g_stateMutex| STATE
    STATE -->|Read Snapshot| T_ALT["AlertTask\nPrio 3 | 50 ms / Event"]
    STATE -->|Read Snapshot| T_CTX["CanTxTask\nPrio 2 | 50/200 ms"]

    T_DIG -->|EVT_ALERT_EVALUATE / ACK| EVT_ALT["g_alertEvents"]
    T_CRX -->|EVT_ACK_CAN| EVT_ALT
    EVT_ALT --> T_ALT
    T_DIG -->|NOTIFY_TX_IMMEDIATE_0X101| T_CTX

    T_DIG & T_ANA & T_CRX & T_ALT & T_CTX & T_LED["StatusLedTask\nPrio 1 | 50 ms"] -->|6 Heartbeat Bits| EVT_WD["g_wdogEvents"]
    EVT_WD --> T_SUP["SupervisorTask\nPrio 5 | 500 ms"] -->|All 6 bits OK| WDOG["Wdog_Ip_Service\n(Timeout 2000 ms)"]
```

*Hình 3. Sơ đồ luồng dữ liệu, đồng bộ `VehicleState_t` và giám sát Watchdog giữa 7 Task FreeRTOS.*

| STT | Tên Task | Priority | Chu kỳ / Kích hoạt | Stack (Words / Bytes) | Bit WDOG | Nhiệm vụ chính |
| :---: | :--- | :---: | :--- | :---: | :---: | :--- |
| 1 | `SupervisorTask` | `5` | `500 ms` (`vTaskDelayUntil`) | `160` / `640 B` | — | Kiểm tra đủ 6 bit heartbeat trong `g_wdogEvents` (cho phép trễ tối đa 2 chu kỳ = `1500 ms`), hợp lệ mới gọi `Wdog_Ip_Service()` |
| 2 | `DigitalInTask` | `4` | `10 ms` | `160` / `640 B` | `Bit 0` | Quét 2 nút EVB + 6 công tắc ngoài, lọc chống dội `30 ms` (3 mẫu liên tiếp), đổi số `P→R→N→D`, gửi `EVT_ACK_BTN` và đánh thức `CanTxTask` gửi khẩn `0x101` |
| 3 | `AnalogInTask` | `4` | `20 ms` + ISR Notify | `192` / `768 B` | `Bit 1` | Đọc tuần tự 4 kênh `ADC0`, lọc IIR bậc 1 điểm tĩnh Q4 ($\alpha = 0.25$), quy đổi sang đơn vị kỹ thuật (`speed_x10`, `rpm`, `coolant_c`, `fuel_pct`) |
| 4 | `CanRxTask` | `3` | Chờ `g_canRxQueue` (`200 ms`) | `224` / `896 B` | `Bit 2` | Giải mã lệnh `0x200`: `ACK_ALERT`, `SET_RATE`, `SET_SIM` (ghi `override_mask`), `PING`; cập nhật `tx_period_ms` tức thì |
| 5 | `AlertTask` | `3` | `50 ms` / `g_alertEvents` | `192` / `768 B` | `Bit 3` | Gọi `AlertLogic_Step()` đánh giá 7 lỗi P1 cục bộ, điều khiển `PTD15` (Red LED: tắt / sáng đứng / nháy 4 Hz) và `PTE0` (còi bíp `200 ms ON / 300 ms OFF`) |
| 6 | `CanTxTask` | `2` | `50 ms` (`0x100`), `200 ms` (`0x101/0x102`) | `224` / `896 B` | `Bit 4` | Đóng gói `0x100` (`MB0`), `0x101` (`MB1`), `0x102` (`MB2`), có cơ chế thử lại `2 ms` nếu `MB1` bận tạm thời cho bản tin tức thì |
| 7 | `StatusLedTask` | `1` | `50 ms` | `128` / `512 B` | `Bit 5` | Điều khiển LED xanh lá `PTD16` (nhịp tim `1 Hz`) và LED xanh dương `PTD0` (chớp khi có hoạt động CAN RX/TX trong `200 ms`) |

*Bảng 8. Bảng phân bổ 7 Task FreeRTOS, mức ưu tiên và dung lượng Stack.*

Hai cơ chế bảo vệ đặc biệt được cài đặt trong firmware:
- **Ghi chân GPIO nguyên tử (`App_WritePinAtomic`):** Vì `PTD15` (thuộc `AlertTask`, prio 3) và `PTD16`, `PTD0` (thuộc `StatusLedTask`, prio 1) nằm trên cùng thanh ghi cổng `IP_PTD->PDOR`, mọi thao tác ghi chân đều được bọc trong `taskENTER_CRITICAL()` / `taskEXIT_CRITICAL()` để loại bỏ hoàn toàn xung đột *Read-Modify-Write*.
- **Lọc nhiễu IIR Q4 không dùng FPU:** Để giữ chi phí tính toán tối thiểu trong `AnalogInTask`, công thức lọc thông thấp bậc 1 $\alpha = 0.25$ được triển khai hoàn toàn bằng phép dịch bit số nguyên:
  $$y_{\text{Q4}}[n] = \frac{3 \cdot y_{\text{Q4}}[n-1] + (x[n] \ll 4) + 2}{4}$$

## 3.4. Thiết kế giao thức CAN Classic 500 kbps và cầu nối dữ liệu HMI

Toàn bộ dữ liệu đa byte trên bus CAN được mã hóa theo chuẩn **Little-Endian**, độ dài cố định `DLC = 8` bytes, khớp 1:1 giữa `can_protocol.c` và bảng đặc tả Bảng 9:

| CAN ID (11-bit) | Hướng / Mailbox | Chu kỳ | Bố cục 8 Byte dữ liệu (`Byte 0 .. Byte 7`) |
| :---: | :---: | :---: | :--- |
| **`0x100`** (`POWERTRAIN_STATUS`) | S32K → Cluster (`MB0`) | `50 ms` (mặc định, chỉnh `20..1000 ms`) | `B0..1`: `speed_x10` (`0..2400` = `0..240.0 km/h`)<br>`B2..3`: `rpm` (`0..8000`)<br>`B4`: `coolant_temp_c + 40` (`90..170` = `50..130°C`)<br>`B5`: `fuel_pct` (`0..100%`)<br>`B6`: `battery_x10` (`100..155` = `10.0..15.5V`)<br>`B7`: `[7:4]` `alive_counter` (`0..15`), `[1:0]` `gear` (`0=P, 1=R, 2=N, 3=D`) |
| **`0x101`** (`BODY_TELLTALES`) | S32K → Cluster (`MB1`) | `200 ms` + gửi tức thì khi đổi | `B0`: Bit cờ (`b0: turn_left`, `b1: turn_right`, `b2: hazard`, `b3: EPB`, `b4: seatbelt`, `b5: door_alert`)<br>`B1`: `doors_mask` (`b0..b3`: `FL/FR/RL/RR`)<br>`B2`: `alert_mask` (7-bit lỗi P1 đang kích hoạt)<br>`B3`: `ack_mask` (7-bit lỗi P1 đã xác nhận)<br>`B4..7`: Dự phòng (`0x00`) |
| **`0x102`** (`TPMS_PRESSURE`) | S32K → Cluster (`MB2`) | `200 ms` / `500 ms` | `B0..3`: `tpms_fl/fr/rl/rr_x2` (đơn vị `0.5 PSI`, ví dụ `66` = `33.0 PSI`)<br>`B4`: 4 cặp 2-bit trạng thái lốp (`00`: Normal, `01`: Warning, `10`: Critical)<br>`B5..7`: Dự phòng (`0x00`) |
| **`0x200`** (`CLUSTER_CMD`) | Cluster → S32K (`MB3` RX) | Theo sự kiện | `B0`: Mã lệnh (`0x01`: `ACK_ALERT` kèm `B1=ack_req_mask`; `0x02`: `SET_RATE` kèm `B1..2=rate_ms`; `0x03`: `SET_SIM` kèm `B1=field_id`, `B2..3=value`; `0x04`: `PING`) |

*Bảng 9. Đặc tả các khung truyền CAN Classic 500 kbps (`0x100`, `0x101`, `0x102`, `0x200`).*

Phía **Raspberry Pi 4 / Qt 6 HMI**: dữ liệu từ giao diện `can0` (SocketCAN) sau khi giải mã các khung `0x100`, `0x101`, `0x102` sẽ cập nhật trực tiếp các thuộc tính reactive trên Singleton `TelemetryStore.qml`. Trong mã nguồn `qt-hmi/` hiện tại, tầng C++ đã tích hợp sẵn lớp `S32K144SerialBridge` (`QSerialPort` `115200 bps` 8N1 đọc chuỗi JSON kết hợp hàm `TelemetryStore.applyJsonLine(line)`) cùng bộ phím tắt giả lập nội bộ (`1/2/3/4`, `B`, `[`, `]`, `H`) và chế độ `Auto-Drive` để kiểm thử giao diện độc lập ngay cả khi chưa cắm phần cứng thật.

## 3.5. Thiết kế giao diện Qt 6 HMI và bộ máy cảnh báo phân tầng

### 3.5.1. Hệ thống Design Tokens và bố cục 2 vùng

Giao diện `qt-hmi/` áp dụng chuẩn màu buồng lái ban đêm chống chói đồng bộ 1:1 với hệ thống tokens (`Theme.qml`):

| Token trong `Theme.qml` | Mã Hex | Vai trò công thái học trên cụm đồng hồ |
| :--- | :---: | :--- |
| `cockpitVoid` | `#06090f` | Nền buồng lái tối chống chói ban đêm |
| `instrumentSlate` | `#0e141f` | Bề mặt hai vùng đồng hồ chính |
| `instrumentRecess` | `#090d16` | Nền lõm cho `TelltaleBar`, ô chỉ số và thanh số `P/R/N/D` |
| `hairlineBezel` | `#1e293b` | Đường viền phân vùng `1px` sắc nét |
| `primaryReadout` | `#f8fafc` | Chữ số tốc độ, vòng tua, chỉ số bình thường |
| `telemetryCyan` | `#38bdf8` | Cung tốc độ/RPM hoạt động, 6 cục nhiên liệu, số `D`, lốp chuẩn |
| `isoEmerald` | `#22c55e` | Xi-nhan trái/phải, trạng thái 4 cửa đóng kín (`OK`) |
| `isoAmber` | `#f59e0b` | Cảnh báo P2, số `R`, nhiên liệu thấp (`≤ 15%`), lốp lệch chuẩn |
| `isoCrimson` | `#ef4444` | Cảnh báo P1 khẩn cấp, Redline (`≥ 6500 RPM`), phanh đỗ `(P)`, Hazard |

*Bảng 10. Bảng Design Tokens màu sắc và kiểu chữ đồng bộ trên Qt 6 HMI (`Theme.qml`).*

Bố cục khung cửa sổ `1440×856` được tối giản thành 2 tầng trên – dưới gọn gàng (loại bỏ bảng giả lập thừa để hiển thị toàn màn hình cockpit trên Raspberry Pi 4):
1. **Dải trên cùng:** Thanh `TelltaleBar` chứa mũi tên xi-nhan trái/phải và 9 đèn báo chuẩn **ISO-2575** (vẽ từ 11 file vector `.svg`), ngay dưới là dải `AlertBanner` toàn chiều rộng.
2. **Hai vùng hiển thị song song (`PowertrainZone` & `DriveTPMSZone`):**
   - *Bên trái (`PowertrainZone`):* Đồng hồ vòng tua RPM 270° (`QtQuick.Shapes`), thanh 6 cục nhiên liệu rời (`E–F`), cùng hai ô chỉ số màu số học cho **Nhiệt độ nước làm mát (`°C`)** và **Ắc quy (`V`)**.
   - *Bên phải (`DriveTPMSZone`):* Tốc độ trung tâm (`0–240 km/h` kèm cung tốc độ phía trên), sơ đồ thân xe nhìn từ trên xuống hiển thị đồng thời **áp suất 4 lốp (`PSI`/`BAR`)** và **trạng thái 4 cánh cửa (`OK` xanh / `OPEN` cam-đỏ)**, dưới cùng là thanh chọn số `P / R / N / D` và trạng thái phanh đỗ `EPB`.

```text
+------------------------------------------------------------------------------+
|  HMI Automotive Cluster                         [Trạng thái kết nối / Sim]   |
+------------------------------------------------------------------------------+
|  [<]   (Seatbelt) (Door) (Fuel) (Temp) (Batt) (EPB) (TPMS) (Hazard)    [>]   |
+------------------------------------------------------------------------------+
|  [AlertBanner: P1 Khẩn cấp (Đỏ, khóa) | P2 Cảnh báo (Hổ phách + Xác nhận)]  |
+--------------------------------------+---------------------------------------+
|            PowertrainZone            |             DriveTPMSZone             |
|   - Đồng hồ RPM 270° (Redline 6500)  |   - Tốc độ lớn (km/h) + cung tốc độ   |
|   - 6 cục nhiên liệu rời (E --- F)   |   - Sơ đồ xe: 4 lốp TPMS + 4 cửa xe   |
|   - Nhiệt độ (°C)  |  Ắc quy (V)     |   - Thanh số P/R/N/D + Phanh đỗ (EPB) |
+--------------------------------------+---------------------------------------+
```
*Hình 4. Sơ đồ bố cục giao diện 2 vùng của Qt 6 HMI (`1440×856`).*

### 3.5.2. Bộ máy cảnh báo phân tầng (`AlertEngine`) đồng bộ ECU – HMI

Ngưỡng cảnh báo **P1 (Khẩn cấp)** được đồng bộ tuyệt đối giữa hàm `AlertLogic_EvaluateP1()` trong firmware `s32k144_cluster_rtos` và hàm `evaluateAlerts()` trong `TelemetryStore.qml` như Bảng 11:

| Cấp độ | Bitmask P1 (ECU) | Điều kiện kích hoạt | Hành vi trên S32K144 (Cục bộ) | Hành vi trên Qt 6 HMI |
| :---: | :---: | :--- | :--- | :--- |
| **P1** (Đỏ) | `Bit 0` | Quá nhiệt động cơ (`coolant >= 115°C`) | LED Đỏ nháy 4 Hz + Còi bíp; nhấn SW3 hoặc gửi CAN `ACK` chuyển LED sáng đứng | Khóa hiển thị trên `AlertBanner` với hiệu ứng viền cảnh báo đến khi hết lỗi |
| **P1** (Đỏ) | `Bit 1` | Kéo phanh tay khi xe chạy (`EPB && speed > 0`) | Kích hoạt còi + LED Đỏ cục bộ | Khóa hiển thị trên `AlertBanner` + nháy icon `(P)` |
| **P1** (Đỏ) | `Bit 2` | Mở cửa khi chạy / vào số (`door && (speed > 0 \|\| D \|\| R)`) | Kích hoạt còi + LED Đỏ cục bộ | Khóa hiển thị trên `AlertBanner` + tô đỏ cửa mở |
| **P1** (Đỏ) | `Bit 3` | Áp suất lốp nguy hiểm (`< 26.0` hoặc `> 40.0 PSI`) | Kích hoạt còi + LED Đỏ cục bộ | Khóa `AlertBanner` + tô đỏ bánh xe và thẻ TPMS |
| **P1** (Đỏ) | `Bit 4` | Nhiên liệu cạn kiệt (`fuel <= 7%`) | Kích hoạt còi + LED Đỏ cục bộ | Khóa `AlertBanner` + tô đỏ cục nhiên liệu |
| **P1** (Đỏ) | `Bit 5` | Chưa thắt dây an toàn khi chạy (`seatbelt && speed >= 15 km/h`) | Tự nâng cấp lên P1 cục bộ | Tự nâng từ P2 lên P1 trên `AlertBanner` |
| **P1** (Đỏ) | `Bit 6` | Ắc quy bất thường (`< 11.5V` hoặc `> 15.2V`) | Kích hoạt còi + LED Đỏ cục bộ | Khóa `AlertBanner` + tô đỏ ô điện áp |
| **P2** (Cam) | — | Lốp lệch chuẩn (`26–29.5` / `36.5–40 PSI`), xăng `8–15%`, nhiệt `105–114°C`, mở cửa khi đỗ `P/N`, dây an toàn `< 15 km/h` | Chỉ truyền trạng thái qua CAN `0x101`/`0x102` | Hiển thị theo hàng đợi ưu tiên; cho phép bấm **`Xác nhận`** để thu gọn về Telltale |
| **P3** (Cyan) | — | Bật đèn `Hazard` | Truyền cờ trong `0x101` | Thông báo thông tin trên `AlertBanner` |

*Bảng 11. Bảng quy tắc phân tầng và ngưỡng cảnh báo P1 / P2 / P3 (`AlertEngine`).*

---

# CHƯƠNG 4. XÂY DỰNG MÔ HÌNH VÀ THỰC NGHIỆM

## 4.1. Môi trường phát triển và công cụ xây dựng

| Thành phần | Công cụ / Phiên bản | Mục đích sử dụng |
| :--- | :--- | :--- |
| **IDE & SDK nhúng** | S32 Design Studio `3.5 / 3.6`, S32K1 RTD `2.0.0+`, FreeRTOS `10.5.1` | Cấu hình S32CT, biên dịch và nạp debug bo mạch S32K144EVB-Q100 |
| **Trình biên dịch ARM** | `arm-none-eabi-gcc` `11.4` (`D:\NXP\S32DS.3.6.10`) | Biên dịch chéo firmware sang ảnh nhị phân `.elf` cho Cortex-M4F |
| **Trình biên dịch Host TDD** | `MinGW GCC` `13.1` (`-std=c99 -Wall -Wextra -Werror`) | Biên dịch và chạy 4 bộ unit test logic độc lập phần cứng |
| **Cluster OS & CAN** | Raspberry Pi OS (Linux), kernel driver `mcp251x` (`SocketCAN`), `can-utils` | Kích hoạt giao diện `can0 @ 500 kbps` qua `MCP2515` SPI trên Pi 4 |
| **Framework HMI** | Qt `6.5+` (`Quick`, `QuickControls2`, `SerialPort`), `CMake 3.21+` | Xây dựng ứng dụng hiển thị `hmi_automotive_qt` trên desktop & Raspberry Pi 4 |

*Bảng 12. Danh sách công cụ và phiên bản phần mềm sử dụng trong đồ án.*

## 4.2. Xây dựng và cấu hình Firmware S32K144 (`s32k144_cluster_rtos`)

Thư mục `s32k144_cluster_rtos/` được tổ chức tách bạch hoàn toàn khỏi các file bare-metal mẫu cũ trong `S32K144-Board-Learning-Material/` nhằm tránh xung đột thanh ghi và bảng vector ngắt:

| Đường dẫn | Chức năng chính |
| :--- | :--- |
| `src/FreeRTOSConfig.h` | Cấu hình kernel (`80 MHz`, `1 kHz`, `heap_4 12 KB`, `BASEPRI >= 5`, ánh xạ `SVC/PendSV/SysTick`) |
| `src/app_config.h` | Khai báo toàn bộ chân GPIO/ADC/CAN, dải quy đổi, ngưỡng P1, CAN IDs và kích thước Stack 7 task |
| `src/vehicle_state.h / .c` | Quản lý `VehicleState_t`, `g_stateMutex`, `override_mask`, `g_canRxQueue`, `g_wdogEvents`, `g_alertEvents` |
| `src/can_protocol.h / .c` | Đóng gói Little-Endian khung `0x100/0x101/0x102`, phân loại lốp và giải mã khung `0x200` |
| `src/alert_logic.h / .c` | Đánh giá 7 bit P1 cục bộ, quản lý cơ chế `ACK` và tính trạng thái chân LED đỏ / còi theo thời gian |
| `src/tasks/task_digital.c` | `DigitalInTask`: quét 8 đầu vào số, chống dội `30 ms`, xoay số `P→R→N→D`, gửi thông báo tức thì |
| `src/tasks/task_analog.c` | `AnalogInTask` + `Adc0_ConvCompleteNotif`: đọc 4 kênh `ADC0`, lọc IIR Q4, quy đổi đơn vị |
| `src/tasks/task_can.c` | `CanTxTask`, `CanRxTask`, `Can0_Callback` (tự re-arm `MB3` RX) và kiểm tra hoạt động bus |
| `src/tasks/task_alert.c` | `AlertTask`: thực thi đầu ra `PTD15` & `PTE0` bằng `App_WritePinAtomic()` |
| `src/tasks/task_supervisor.c` | `SupervisorTask` (kiểm tra 6 bit heartbeat trước khi service WDOG) và `StatusLedTask` |
| `src/main.c` | `App_BootInitBeforeScheduler()`, tạo 7 task, kiểm tra `xTaskCreate == pdPASS` và hooks an toàn |
| `tests/` | 4 file `test_*.c`, thư mục `stubs/` (FreeRTOS/RTD giả lập) và script `run_verification.ps1` |

*Bảng 13. Cấu trúc tệp mã nguồn firmware `s32k144_cluster_rtos/`.*

Trong quá trình rà soát và hoàn thiện mã nguồn theo quy trình TDD, nhóm đã xử lý các vấn đề kỹ thuật trọng yếu dễ phát sinh lỗi thực tế trên hệ thống nhúng đa nhiệm:
1. **Bảo vệ nguyên tử thanh ghi `IP_PTD->PDOR`:** Tách thao tác ghi GPIO thành `App_WritePinAtomic()` bọc vùng găng để ngăn `AlertTask` và `StatusLedTask` ghi đè nhầm trạng thái LED của nhau.
2. **Bảo đảm gửi tức thì khung `0x101`:** Khi người dùng bấm công tắc/nút trên xe mà `MB1` đang bận phát khung định kỳ trước đó, `CanTxTask` giữ cờ `pending_immediate_0x101` và thử lại sau `2 ms` thay vì đánh mất sự kiện chuyển trạng thái.
3. **Cập nhật chu kỳ `CMD_SET_RATE` tức thì:** Khi nhận lệnh giảm `tx_period_ms` từ `1000 ms` xuống `50 ms`, `CanTxTask` tính lại mốc thời gian kế tiếp từ `last_fast_tick` thay vì chờ hết chu kỳ `1000 ms` cũ.
4. **Chống tràn và sai thứ tự ngắt lúc khởi động:** Khởi tạo đủ IPC và 7 task trước khi gọi `IntCtrl_Ip_Init()`, đồng thời cố định mẫu `s_lastCanActivityTick` trước `xTaskGetTickCount()` trong `CanApp_HasRecentActivity()`.

## 4.3. Triển khai Raspberry Pi 4 (SocketCAN + MCP2515) và ứng dụng Qt 6 HMI (`qt-hmi`)

### 4.3.1. Cấu hình Raspberry Pi 4 với MCP2515 và SocketCAN

Trên hệ điều hành Raspberry Pi OS của Raspberry Pi 4, giao diện `can0` được kích hoạt thông qua Device Tree Overlay trong `/boot/firmware/config.txt` (hoặc `/boot/config.txt` tùy phiên bản OS):

```ini
dtparam=spi=on
dtoverlay=mcp2515-can0,oscillator=8000000,interrupt=25
dtoverlay=spi-bcm2835
```

Sau khi khởi động lại, giao diện mạng CAN tốc độ `500 kbps` được mở bằng tiện ích `iproute2`:

```bash
sudo ip link set can0 up type can bitrate 500000 restart-ms 100
```

### 4.3.2. Cấu trúc ứng dụng Qt 6 HMI (`qt-hmi/`)

Ứng dụng Qt 6 được tổ chức theo cấu trúc CMake chuẩn hỗ trợ biên dịch chạy trên cả máy tính phát triển (Windows/Linux) và trực tiếp trên **Raspberry Pi 4**:

| Thành phần trong `qt-hmi/` | Vai trò chi tiết |
| :--- | :--- |
| `CMakeLists.txt`, `hmi-automotive.qrc` | Khai báo target `hmi_automotive_qt`, liên kết `Qt6::Quick`, `Qt6::QuickControls2`, `Qt6::SerialPort` và nhúng tài nguyên QML/SVG |
| `src/main.cpp` | Khởi tạo `QGuiApplication`, `QQmlApplicationEngine`, đăng ký `S32K144SerialBridge` vào context QML |
| `src/S32K144SerialBridge.h / .cpp` | Cầu nối C++ đọc dữ liệu dòng telemetry qua `QSerialPort` (`115200 bps`), phát tín hiệu `telemetryLineReceived` |
| `imports/HmiTheme/Theme.qml` | Singleton chứa toàn bộ Design Tokens màu sắc, bo góc và typography (`Barlow`, `JetBrains Mono`) |
| `imports/HmiTelemetry/TelemetryStore.qml` | Singleton lưu trạng thái 15 tín hiệu, thực thi `evaluateAlerts()`, quản lý hàng đợi P1/P2/P3, `applyJsonLine()` |
| `content/App.qml` | Cửa sổ chính `1440×856`, đồng hồ nháy xi-nhan `1.5 Hz`, vòng lặp `Auto-Drive` và phím tắt `1–4, B, [, ], H` |
| `content/components/` | `TelltaleBar.qml`, `AlertBanner.qml`, `PowertrainZone.qml`, `DriveTPMSZone.qml`, `IsoIcon.qml` (kèm 11 file `.svg`) |

*Bảng 14. Cấu trúc tệp mã nguồn ứng dụng Qt 6 HMI (`qt-hmi/`).*

## 4.4. Phương pháp thực nghiệm và các kịch bản kiểm thử

Hoạt động thực nghiệm được chia thành 3 cấp độ nhằm tách biệt lỗi logic phần mềm khỏi lỗi đấu nối vật lý:

1. **Thực nghiệm 1 — Kiểm thử đơn vị (Host TDD) và biên dịch chéo Firmware:**
   Thực thi script tự động `s32k144_cluster_rtos/tests/run_verification.ps1`. Script biên dịch 4 bộ kiểm thử (`test_can_protocol.c`, `test_alert_logic.c`, `test_vehicle_state.c`, `test_task_logic.c`) bằng MinGW GCC với cờ `-Wall -Wextra -Werror` kết hợp bộ stub RTOS/RTD độc lập, sau đó biên dịch chéo toàn bộ `src/` cùng nhân FreeRTOS Cortex-M4F bằng `arm-none-eabi-gcc 11.4` để xuất `s32k144_cluster_rtos.elf` và kiểm tra sơ đồ bộ nhớ `.map`.
2. **Thực nghiệm 2 — Kiểm chứng giao diện và logic cảnh báo trên Qt 6 HMI:**
   Chạy ứng dụng ở kích thước `1440×856`, kiểm tra lần lượt các kịch bản: (i) Trạng thái mặc định; (ii) Chế độ `Auto-Drive`; (iii) Quá nhiệt động cơ (`≥ 115°C`); (iv) Nhiên liệu thấp (`≤ 15%` và `≤ 7%`); (v) Xịt lốp TPMS (`< 26 PSI`) kèm chuyển đổi đơn vị `PSI ↔ BAR`; (vi) Kéo phanh đỗ khi xe chạy và mở cửa khi vào số `D/R`; (vii) Nhấn `Xác nhận` thu gọn cảnh báo P2 về `TelltaleBar`.
3. **Thực nghiệm 3 — Kịch bản kiểm chứng trên phần cứng thực tế (`hardware_verification_guide.md`):**
   - *Bước 1 (Nạp & Heartbeat):* Import `src/` vào project S32DS (`Debug_FLASH`), nạp qua SWD, xác nhận LED xanh lá `PTD16` nháy đều `1 Hz`.
   - *Bước 2 (Ngoại vi EVB):* Vặn biến trở `RV1` (`PTC14`) và 3 biến trở ngoài, kiểm tra debounce nút `SW2` đổi số, tạo lỗi quá nhiệt/EPB để kiểm tra `PTE0` kêu còi + `PTD15` nháy `4 Hz`, bấm `SW3` xác nhận tắt còi.
   - *Bước 3 (CAN Bus S32K144 ↔ Raspberry Pi 4 + MCP2515):* Cấp nguồn `12V DC` cho EVB, nối `CANH/CANL` kèm điện trở `120 Ω` hai đầu, chạy `candump can0` trên Pi 4 quan sát khung `0x100/0x101/0x102`, đồng thời dùng `cansend can0 200#...` gửi các lệnh `SET_SIM`, `ACK_ALERT`, `SET_RATE`, `PING` và kiểm tra LED `PTD0` chớp tắt phản hồi.
   - *Bước 4 (An toàn Bus-Off & Watchdog):* Ngắn mạch tạm thời `CANH–CANL` để kích hoạt Bus-Off rồi thả ra kiểm tra tự phục hồi (`BOFFREC=0`), và thử treo tác vụ để xác nhận `Wdog_Ip` tự reset chip sau tối đa `2000 ms`.

> *[Placeholder chèn ảnh: Ảnh chụp kết quả chạy script `tests/run_verification.ps1` trên terminal]*

> *[Placeholder chèn ảnh: Ảnh chụp giao diện Qt 6 HMI ở trạng thái hoạt động bình thường & Auto-Drive]*

> *[Placeholder chèn ảnh: Ảnh chụp giao diện Qt 6 HMI ở các kịch bản cảnh báo P1 (Quá nhiệt / Xịt lốp TPMS / Mở cửa)]*

---

# CHƯƠNG 5. KẾT QUẢ VÀ KẾT LUẬN

## 5.1. Kết quả đạt được

### 5.1.1. Kết quả kiểm thử đơn vị (Host TDD) và biên dịch chéo Firmware

Toàn bộ 4 bộ kiểm thử tự động trong `s32k144_cluster_rtos/tests/run_verification.ps1` đã chạy đạt yêu cầu `0` lỗi, `0` cảnh báo biên dịch (`-Wall -Wextra -Werror`) theo Bảng 15:

| Bộ kiểm thử | Phạm vi kiểm chứng | Trạng thái |
| :--- | :--- | :---: |
| `test_can_protocol.c` | Đóng gói Little-Endian `0x100/0x101/0x102`, phân loại 3 mức TPMS, giải mã `0x200` (`ACK/RATE/SIM/PING`) và giới hạn biên `20..1000 ms` | **PASS** |
| `test_alert_logic.c` | Đánh giá đủ 7 bit lỗi P1, chuyển trạng thái `OFF / ACKED_STEADY / UNACKED_ACTIVE`, chu kỳ nháy LED `4 Hz` & còi `200/300 ms`, tự xóa ACK khi hết lỗi | **PASS** |
| `test_vehicle_state.c` | Khởi tạo mặc định an toàn, cơ chế `override_mask`, xoay vòng số `P→R→N→D`, thao tác mutex snapshot | **PASS** |
| `test_task_logic.c` | Lọc chống dội `30 ms`, lọc IIR Q4 ($\alpha = 0.25$), quy đổi ADC 12-bit, lập lịch `CanTx_StepOnce` (bao gồm retry `2 ms` và cập nhật `tx_period_ms`), kiểm tra WDOG miss-count | **PASS** |

*Bảng 15. Kết quả kiểm thử đơn vị (Host TDD) trên bộ test C99 (`-Wall -Wextra -Werror`).*

Khi biên dịch chéo bằng `arm-none-eabi-gcc 11.4` với cấu trúc nhân FreeRTOS Cortex-M4F (`port.c`, `heap_4.c`, `S32K144_64_flash.ld`), kích thước bộ nhớ thu được từ tệp `s32k144_cluster_rtos.elf` được ghi nhận tại Bảng 16:

| Phân vùng bộ nhớ | Dung lượng chiếm dụng | Giới hạn trên S32K144 | Đánh giá |
| :--- | :---: | :---: | :--- |
| `.text` (Mã lệnh) | `15.268 Bytes` (~`14.9 KB`) | `512 KB` Flash | Chiếm ~`3.1%` Flash (kể cả `.data`) |
| `.data` (Biến khởi tạo) | `1.068 Bytes` (~`1.04 KB`) | `32 KB` `m_data` SRAM | Rất gọn nhẹ |
| `.bss` (Biến chưa khởi tạo + `ucHeap`) | `16.072 Bytes` (~`15.7 KB`) | `32 KB` `m_data` SRAM | Gồm `ucHeap = 12 KB` (`0x3000`) đặt tại `0x2000013c` |
| Tổng SRAM tĩnh (`data + bss`) | `17.140 Bytes` (~`16.7 KB`) | `64 KB` Tổng SRAM | Còn dư rộng rãi cho stack hệ thống & RTD |

*Bảng 16. Thống kê sử dụng bộ nhớ Flash/SRAM của firmware `s32k144_cluster_rtos.elf`.*

### 5.1.2. Kết quả kiểm chứng giao diện Qt 6 HMI

Ứng dụng `qt-hmi/` đã được kiểm chứng trực quan trên Qt Creator / Qt 6 ở kích thước `1440×856` với các kết quả tổng hợp tại Bảng 17:

| Hạng mục kiểm chứng | Kết quả quan sát thực tế |
| :--- | :--- |
| Bố cục tổng thể `1440×856` | Cân đối 2 cột `PowertrainZone` và `DriveTPMSZone`, `TelltaleBar` căn giữa, không chồng lấn chữ/icon |
| Tương thích Qt 6.5+ | Xử lý triệt để kiểu nguyên `font.pixelSize`, căn giữa cụm `0 km/h`, loại bỏ bảng giả lập thừa |
| Hệ thống cảnh báo `P1 / P2 / P3` | Sắp xếp đúng thứ tự ưu tiên đa lỗi, nút `Xác nhận` P2 hoạt động chính xác và tự reset khi hết lỗi |
| Phím tắt & Chuyển đổi đơn vị | Phím `1/2/3/4` đổi số, `B` đổi phanh đỗ, `[`/`]`/`H` bật xi-nhan/Hazard, chuyển `PSI ↔ BAR` tức thì |

*Bảng 17. Kết quả kiểm chứng giao diện Qt 6 HMI theo kịch bản cảnh báo và phím tắt.*

### 5.1.3. Khung ghi nhận kết quả đo kiểm trên phần cứng thực tế (Pending Hardware)

Tại thời điểm hoàn tất báo cáo, toàn bộ mã nguồn firmware và hướng dẫn cấu hình/kiểm thử phần cứng đã hoàn thiện và vượt qua kiểm chứng offline (`Host TDD` + `Cross-Compile ARM`). Phần đo đạc trực tiếp trên cặp bo mạch thật **S32K144EVB-Q100 ↔ Raspberry Pi 4 + MCP2515** đang ở trạng thái chờ đấu nối phòng thực hành và sẽ được điền vào Bảng 18 khi tiến hành nghiệm thu phần cứng:

| Bài đo phần cứng | Thông số kỳ vọng | Kết quả đo thực tế | Trạng thái |
| :--- | :--- | :--- | :---: |
| Khởi động & Watchdog Reset | LED xanh lá nháy `1 Hz`; reset tự động `< 2000 ms` khi treo task | `[Điền kết quả đo]` | Chờ phần cứng |
| ADC0 & Nút bấm / Buzzer | Đọc mượt 4 kênh không nhiễu; nhấn `SW3` ngắt còi ngay, LED đỏ giữ sáng | `[Điền kết quả đo]` | Chờ phần cứng |
| CAN Classic `500 kbps` (`FlexCAN0` ↔ `can0`) | `candump can0` nhận đủ `0x100/0x101/0x102`; `0x200` `SET_SIM/ACK` phản hồi tức thì | `[Điền kết quả đo]` | Chờ phần cứng |
| Bus-Off Recovery (`BOFFREC=0`) | Tự phục hồi truyền nhận sau khi gỡ ngắn mạch `CANH–CANL` | `[Điền kết quả đo]` | Chờ phần cứng |

*Bảng 18. Khung ghi nhận kết quả đo thực tế trên cặp phần cứng S32K144EVB ↔ Raspberry Pi 4 (`MCP2515`).*

> *[Placeholder chèn ảnh: Ảnh chụp thực tế hệ thống S32K144EVB-Q100 kết nối Raspberry Pi 4 + MCP2515 chạy Qt 6 HMI]*

## 5.2. Đánh giá ưu điểm và hạn chế

**Ưu điểm:**
- **Kiến trúc chuẩn công nghiệp ô tô:** Phân tách rành mạch nút thu thập thời gian thực (S32K144 + FreeRTOS + RTD `_Ip`) và nút hiển thị đồ họa (Raspberry Pi 4 + Qt 6 QML) qua bus CAN Classic `500 kbps`.
- **Độ tin cậy và an toàn cao:** Firmware có Watchdog phần cứng giám sát cả 6 task nghiệp vụ, bảo vệ vùng găng khi ghi GPIO dùng chung và cơ chế cảnh báo P1 cục bộ hoạt động độc lập ngay cả khi màn hình bị treo.
- **Chất lượng mã nguồn và giao diện:** Logic nhúng được kiểm chứng bằng TDD (`4/4 PASS`), đồng bộ ngưỡng cảnh báo 1:1 với giao diện Qt 6 chuẩn ISO-2575 chống chói.

**Hạn chế:**
- **Chưa hoàn tất đo kiểm liên thông trên phần cứng thật tại thời điểm viết báo cáo:** Kết quả bus CAN giữa S32K144EVB và Raspberry Pi 4 (`MCP2515`) mới dừng ở mức kiểm chứng đơn vị, biên dịch `.elf` và lập kịch bản đo.
- **Tầng giao tiếp C++ trong `qt-hmi/`:** Hiện tại lớp `S32K144SerialBridge` trong mã nguồn đang dùng `QSerialPort` (UART JSON `115200 bps`); để `qt-hmi` đọc trực tiếp khung `0x100..0x102` từ `SocketCAN can0` trên Raspberry Pi 4 mà không cần script trung gian chuyển đổi, cần bổ sung module `QCanBus` (thuộc `QtSerialBus`) hoặc socket `PF_CAN` vào tầng C++.

## 5.3. Kết luận và hướng phát triển

Qua quá trình thực hiện Đồ án Chuyên ngành 2, nhóm đã hoàn thành việc thiết kế và xây dựng bộ giải pháp hoàn chỉnh cho **Hệ thống màn hình đồng hồ lái kỹ thuật số ô tô (Digital Instrument Cluster)** gồm firmware thời gian thực trên **NXP S32K144 (FreeRTOS + RTD + CAN Classic 500 kbps)** và ứng dụng đồ họa **Qt 6 HMI** hướng triển khai trên **Raspberry Pi 4 + MCP2515**. Hệ thống đã chứng minh tính khả thi về mặt kiến trúc, tài nguyên bộ nhớ gọn nhẹ (`~15 KB` mã lệnh, `~16.7 KB` SRAM) và giao diện hiển thị trực quan, đồng bộ chặt chẽ 15 tín hiệu xe cùng bộ máy cảnh báo 3 cấp.

**Hướng phát triển tiếp theo:**
1. **Hoàn thiện ghép nối trực tiếp SocketCAN trong `qt-hmi/`:** Tích hợp `QtSerialBus` (`QCanBus` với plugin `socketcan`) vào backend C++ của Qt 6 để giao tiếp hai chiều trực tiếp với `can0` trên Raspberry Pi 4 (bao gồm gửi lệnh `0x200 CMD_ACK_ALERT` khi người lái bấm `Xác nhận` trên màn hình cảm ứng).
2. **Thử nghiệm phần cứng toàn trình và đo đạc định lượng:** Hoàn tất đấu nối bo mạch thật `S32K144EVB-Q100` (nguồn 12V) ↔ `MCP2515` ↔ `Raspberry Pi 4`, đo độ trễ truyền thông CAN, độ tải CPU trên Pi 4 và khung hình FPS của Qt 6.
3. **Mở rộng tính năng dẫn đường và chuẩn hóa dữ liệu:** Bổ sung mô-đun bản đồ / dẫn đường rẽ từng chặng (*Turn-by-Turn Navigation*) vào vùng trung tâm cụm đồng hồ và mô tả toàn bộ khung tín hiệu bằng tệp chuẩn `.dbc`.

---

# TÀI LIỆU THAM KHẢO

[1] NXP Semiconductors, *S32K1xx Series Reference Manual (Rev. 14)*, NXP Documentation, 2021.  
[2] NXP Semiconductors, *S32K144EVB-Q100 Evaluation Board User Guide & Schematics*, NXP Documentation.  
[3] NXP Semiconductors, *S32K1 Real-Time Drivers (RTD) User Manual — Low-Level IP (`_Ip`) APIs*, NXP Documentation.  
[4] Amazon Web Services / FreeRTOS, *FreeRTOS Kernel Developer Documentation (v10.5.x)*, https://www.freertos.org/Documentation/.  
[5] Robert Bosch GmbH, *CAN Specification Version 2.0 (Part A – Standard Frame Format)*, Stuttgart, 1991.  
[6] Linux Kernel Documentation, *SocketCAN — Controller Area Network Protocol Family & MCP251x Driver*, https://docs.kernel.org/networking/can.html.  
[7] The Qt Company, *Qt 6 Documentation: Qt Quick, QtQuick.Shapes & QSerialPort*, https://doc.qt.io/qt-6/.  
[8] International Organization for Standardization, *ISO 2575: Road vehicles — Symbols for controls, indicators and tell-tales*.
