# Automatic Conveyor Belt for Sorting Products by Color

Mô hình **băng chuyền phân loại sản phẩm tự động theo màu sắc** sử dụng ESP32-S3, cảm biến màu TCS3200 (module GY-31), cảm biến hồng ngoại FC-51, động cơ DC, servo và dashboard IoT CoreIoT.

Đây là bài tập lớn môn **Hệ thống nhúng** — Trường Đại học Bách Khoa, Đại học Quốc gia TP. Hồ Chí Minh.

## 1. Giới thiệu

Hệ thống vận chuyển vật thể trên băng chuyền, nhận diện màu tại trạm đọc màu và điều khiển cơ cấu gạt để phân loại sản phẩm vào các hộp tương ứng:

| Màu nhận diện | Cơ cấu phân loại | Vị trí |
|---|---|---|
| Đỏ (Red) | Servo 1 | Hộp 1 |
| Xanh dương (Blue) | Servo 2 | Hộp 2 |
| Xanh lá (Green) | Servo 3 | Hộp 3 |
| Màu khác / không xác định | Không gạt | Hộp cuối |

Sau khi nhấn START, hệ thống có thể vận hành tự động. Dashboard CoreIoT hỗ trợ theo dõi trạng thái, chế độ hoạt động, số lượng từng nhóm màu và gửi lệnh điều khiển từ xa.

## 2. Phần cứng sử dụng

| Linh kiện | Chức năng |
|---|---|
| ESP32-S3 DevKitC-1 N16R8 | Bộ điều khiển trung tâm, xử lý cảm biến, điều khiển động cơ/servo và Wi-Fi |
| GY-31 (TCS3200) | Cảm biến nhận diện thành phần màu R, G, B |
| 4 cảm biến IR FC-51 | Phát hiện vật tại trạm đọc màu và trước các servo |
| 3 servo SG90 | Gạt sản phẩm vào các hộp phân loại |
| Động cơ DC 775 (động cơ 24 V, vận hành theo thiết kế ở 12 V) | Kéo băng chuyền |
| MOSFET IRLR7843 | Đóng/ngắt động cơ bằng PWM |
| Diode SR5100 | Diode dập xung ngược cho động cơ |
| Module LM2596S | Hạ áp 12 V xuống 5 V cấp riêng cho servo |
| Cầu chì 5 A, công tắc | Bảo vệ và đóng/ngắt nguồn động lực |

## 3. Kiến trúc hệ thống

1. Cảm biến IR0 phát hiện vật tại trạm đọc màu.
2. ESP32-S3 tạm dừng băng chuyền, chờ vật ổn định rồi đọc cảm biến TCS3200.
3. Firmware đọc màu tối đa ba lần; nếu có ít nhất hai kết quả trùng nhau thì chốt kết quả đó.
4. Kết quả được đưa vào hàng đợi xử lý của servo 1.
5. Khi vật đi qua cảm biến trước mỗi servo, hệ thống kiểm tra màu của vật đầu hàng đợi:
   - Đúng màu của servo hiện tại: servo gạt vật vào hộp tương ứng.
   - Không đúng màu: chuyển thông tin vật sang hàng đợi của servo tiếp theo.
   - Không đúng màu tại servo 3: vật đi thẳng xuống hộp cuối.
6. Số lượng sản phẩm được cập nhật và gửi lên CoreIoT.

Firmware sử dụng các hàng đợi riêng cho từng servo để xử lý nhiều vật liên tiếp theo đúng thứ tự trên băng chuyền.

## 4. Sơ đồ mạch và đấu nối

### 4.1. Sơ đồ nguyên lý

Sơ đồ nguyên lý được thiết kế trên EasyEDA Pro, thể hiện khu động lực 12 V, nguồn servo 5 V, ESP32-S3, cảm biến màu, cảm biến IR và các nút nhấn.

![Sơ đồ nguyên lý mạch điện](Automatic-conveyor-README-and-assets/automatic-conveyor-readme-assets/Picture1.png)

### 4.2. Sơ đồ đi dây thực tế

![Sơ đồ nguyên lý mạch điện](Automatic-conveyor-README-and-assets/automatic-conveyor-readme-assets/Picture2.png)

### 4.3. Bảng chân ESP32-S3

Bảng dưới đây lấy theo khai báo chân trong file firmware `bang_chuyen_phan_loai.ino`.

| Chức năng | GPIO ESP32-S3 | Ghi chú |
|---|---:|---|
| Điều khiển motor | GPIO 1 | PWM 20 kHz, qua MOSFET IRLR7843 |
| Servo 1 — đỏ | GPIO 14 | PWM 50 Hz |
| Servo 2 — xanh dương | GPIO 41 | PWM 50 Hz |
| Servo 3 — xanh lá | GPIO 42 | PWM 50 Hz |
| Cảm biến IR1 | GPIO 21 | Cảm biến trước servo 1 |
| Cảm biến IR2 | GPIO 47 | Cảm biến trước servo 2 |
| Cảm biến IR3 | GPIO 38 | Cảm biến trước servo 3 |
| Cảm biến IR0 | GPIO 7 | Phát hiện vật tại trạm đọc màu |
| TCS3200 S2 | GPIO 4 | Chọn bộ lọc màu |
| TCS3200 S3 | GPIO 5 | Chọn bộ lọc màu |
| TCS3200 OUT | GPIO 6 | Ngõ ra xung cảm biến |
| Nút START/STOP | GPIO 39 | Bật/tắt băng chuyền |
| Nút MODE | GPIO 40 | Chuyển chế độ tự động/thủ công |
| Nút RESET | GPIO 2 | Xóa bộ đếm và hàng đợi |

**Tổng cộng: 14 GPIO được sử dụng.**

> Lưu ý: Bảng chân mô tả đúng cấu hình trong firmware đi kèm repository. Hãy đối chiếu tên chân in trên đúng phiên bản board ESP32-S3 DevKitC-1 N16R8 trước khi đấu nối. Không cấp 5 V trực tiếp vào GPIO ESP32-S3.

### 4.4. Nguyên tắc cấp nguồn

Hệ thống sử dụng ba nhánh cấp nguồn riêng:

- **Nguồn 12 V:** cấp cho động cơ băng chuyền và đầu vào module LM2596S.
- **Nguồn 5 V:** đầu ra LM2596S, cấp riêng cho ba servo SG90.
- **Nguồn USB:** cấp cho ESP32-S3; cảm biến sử dụng mức nguồn 3,3 V từ board theo sơ đồ.

Các nhánh nguồn có **GND chung** để đảm bảo tín hiệu điều khiển có cùng mức tham chiếu. Dòng tải động cơ cần đi bằng dây phù hợp và không đi qua breadboard. Sơ đồ sử dụng cầu chì 5 A, diode dập xung ngược và điện trở kéo xuống tại mạch MOSFET.

## 5. Phần mềm và công nghệ

- **Firmware:** Arduino framework trên ESP32-S3.
- **Ngôn ngữ:** C/C++.
- **Thư viện:** `WiFi.h`, `PubSubClient.h`, `ArduinoJson.h`.
- **Nhận diện màu:** TCS3200, đọc xung OUT và chuẩn hóa thành phần R, G, B.
- **Điều khiển động cơ:** PWM 20 kHz.
- **Điều khiển servo:** PWM 50 Hz.
- **Giao tiếp IoT:** Wi-Fi và MQTT với CoreIoT.
- **Dashboard:** CoreIoT, hiển thị trạng thái, chế độ, số lượng từng màu và thông tin màu vừa đọc.

## 6. Chức năng dashboard CoreIoT

Thiết bị gửi dữ liệu telemetry lên CoreIoT khi có sự kiện và theo chu kỳ 5 giây. Các dữ liệu chính gồm:

- Trạng thái băng chuyền: chạy/dừng.
- Chế độ hoạt động: tự động/thủ công.
- Số lượng sản phẩm đỏ, xanh dương, xanh lá và không xác định.
- Tổng số sản phẩm.
- Màu vừa đọc và tỷ lệ phần trăm R, G, B.
- Cường độ tín hiệu Wi-Fi (RSSI).

Dashboard hỗ trợ các lệnh RPC để bật/tắt băng chuyền, chuyển chế độ và xóa bộ đếm. Theo firmware, khi mất Wi-Fi, vòng điều khiển phân loại tại chỗ vẫn tiếp tục hoạt động; dữ liệu sẽ được gửi lại khi kết nối MQTT được thiết lập lại.

## 7. Cài đặt và nạp chương trình

### Yêu cầu

- Arduino IDE hoặc môi trường Arduino tương thích.
- Board package ESP32 của Espressif có hỗ trợ ESP32-S3.
- Board được chọn: ESP32-S3 DevKitC-1 (N16R8) hoặc cấu hình tương ứng với board thực tế.
- Cài đặt các thư viện:
  - PubSubClient
  - ArduinoJson

`WiFi.h` được cung cấp trong ESP32 Arduino Core.

### Các bước thực hiện

1. Clone repository:

   ```bash
   git clone https://github.com/dothanhdanhpizzz14022004/Automatic-conveyor-belt-for-sorting-products-by-color.git
   ```

2. Mở thư mục project và mở file `bang_chuyen_phan_loai.ino` bằng Arduino IDE.
3. Cập nhật thông tin Wi-Fi trong phần cấu hình đầu file:

   ```cpp
   const char* WIFI_TEN = "YOUR WIFI NAME";
   const char* WIFI_MK  = "YOUR WIFI PASSWORD";
   ```

4. Cấu hình thiết bị và token kết nối CoreIoT:

   ```cpp
   const char* TOKEN = "YOUR_COREIOT_DEVICE_TOKEN";
   const char* COREIOT_HOST = "app.coreiot.io";
   const int COREIOT_PORT = 1883;
   ```

5. Chọn đúng board ESP32-S3 và cổng COM.
6. Biên dịch (Verify), nạp chương trình (Upload), sau đó mở Serial Monitor ở tốc độ `115200 baud`.
7. Kiểm tra nguồn cấp, GND chung, cảm biến và cơ cấu chấp hành trước khi vận hành băng chuyền.

**Bảo mật:** Không commit Wi-Fi password hoặc device token thật lên GitHub. Nên thay các giá trị nhạy cảm bằng placeholder trước khi push repository công khai.

## 8. Thông số vận hành chính

| Thông số | Giá trị theo firmware/tài liệu thiết kế |
|---|---|
| Số nhóm phân loại chính | 3 màu |
| Nhóm màu còn lại | 1 hộp cuối |
| Số lần đọc màu tối đa | 3 lần/vật |
| Điều kiện chốt màu | Ít nhất 2 kết quả trùng nhau |
| PWM động cơ | 20 kHz |
| PWM servo | 50 Hz |
| Chu kỳ gửi telemetry định kỳ | 5 giây |
| Số GPIO sử dụng | 14 |
| Số nguồn cấp | 3 nhánh, chung GND |

## 9. Kết quả và hướng phát triển

Mô hình thực hiện được quy trình vận chuyển, nhận diện và phân loại ba màu đỏ, xanh dương, xanh lá; các vật thể không thuộc ba nhóm màu này được đưa xuống hộp cuối. Hệ thống tích hợp điều khiển động cơ, ba servo, bốn cảm biến IR, ba nút nhấn và dashboard CoreIoT.

Các hướng phát triển được đề xuất:

- Bổ sung camera và thuật toán AI để phân loại theo hình dạng hoặc đặc điểm phức tạp hơn.
- Bổ sung nút dừng khẩn cấp bằng phần cứng.
- Thiết kế PCB thay cho kết nối breadboard.
- Lưu lịch sử hoạt động và bổ sung cảnh báo lỗi trên dashboard.
- Cải thiện khả năng hiệu chuẩn cảm biến và vận hành trong điều kiện ánh sáng khác nhau.

Nếu thấy dự án hữu ích, hãy để lại một ⭐ cho repository.
