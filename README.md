# SmartFarm Cà Chua

Mô hình nhà kính trồng cà chua dùng ESP32 để theo dõi nhiệt độ, độ ẩm không khí và độ ẩm đất. Người dùng có thể điều khiển tại nhà kính bằng nút nhấn, xem trạng thái trên màn hình TFT, theo dõi lịch sử trên web hoặc điều khiển từ ứng dụng Flutter.

<p align="center">
  <img src="docs/images/mo-hinh-6347.jpg" width="32%" alt="Mặt trước nhà kính khi bật đèn">
  <img src="docs/images/mo-hinh-6406.jpg" width="32%" alt="Hai luống trồng và đường ống tưới nhìn từ trên">
  <img src="docs/images/mo-hinh-6390.jpg" width="32%" alt="Mạch ESP32, relay, nút nhấn và máy bơm">
</p>

**Trước khi chạy với cây thật**, đổi `SOIL_SIMULATION` từ `1` sang `0` trong [config.h](SmartFarm_CaChua/src/config.h) và nạp lại firmware. Bản trình diễn tạo độ ẩm đất trong khoảng 55–80%. Với dải này, độ ẩm đất sẽ không xuống dưới ngưỡng kích hoạt bơm 55%.

## Hệ thống hoạt động thế nào?

ESP32 đọc cảm biến và xử lý điều khiển tại chỗ. Backend Spring Boot lấy dữ liệu qua WiFi, lưu lịch sử vào PostgreSQL và cung cấp API cho dashboard và điện thoại. Chế độ thủ công cảnh báo khi thao tác trái với khuyến nghị. Chế độ tự động dùng các ngưỡng mặc định sau.

| Thông số | Khi thấp | Khi cao |
| --- | --- | --- |
| Nhiệt độ | Dưới 18 °C, bật đèn sưởi | Trên 30 °C, bật quạt và phun sương |
| Độ ẩm đất | Dưới 55%, bật bơm tưới | Trên 72%, bật quạt và mở cửa sổ |
| Độ ẩm không khí | Dưới 65%, phun sương tạo ẩm | Trên 75%, bật quạt và mở cửa sổ thông gió |

Để tránh đóng ngắt liên tục, yêu cầu tạo ẩm kết thúc khi độ ẩm lên đến 66%, yêu cầu thông gió kết thúc khi độ ẩm giảm còn 74%. Quạt, cửa sổ và bộ phun sương có thể tiếp tục hoạt động nếu một quy tắc khác vẫn cần chúng.

## Sơ đồ và phần cứng

![Sơ đồ nguyên lý SmartFarm Cà Chua phiên bản 2.1](docs/images/so-do.png)

**Đối chiếu chân trước khi đấu dây.** Sơ đồ ghi GPIO14 cho đầu ra analog của cảm biến đất. Firmware chính dùng GPIO34 và dành GPIO33 cho nút làm khô đất, với còi bị tắt. Xem [bảng chân trong firmware](SmartFarm_CaChua/src/config.h) để đối chiếu với bo thực tế.

| Thiết bị | GPIO trên ESP32 |
| --- | --- |
| DHT22 / cảm biến đất | 0 / 34 |
| Relay đèn sưởi / quạt / bơm / phun sương | 17 / 16 / 15 / 21 |
| Servo cửa sổ | 4 |

## Chạy dự án trên Windows

### 1. Nạp firmware chính

Cài PlatformIO và mở thư mục [SmartFarm_CaChua](SmartFarm_CaChua). Trong PowerShell tại thư mục này, chạy lệnh sau một lần.

```powershell
Copy-Item src/secrets.example.h src/secrets.h
```

Điền mã template, token thiết bị Blynk, mật khẩu điểm truy cập (ít nhất 8 ký tự) và mật khẩu OTA trong `src/secrets.h`. Git bỏ qua tệp này. Kết nối ESP32 bằng USB và chạy trong terminal PlatformIO.

```powershell
pio run -e esp32dev -t upload
pio device monitor -b 115200
```

Khi ESP32 phát WiFi `SmartFarm_CaChua`, kết nối bằng mật khẩu đã đặt, mở `http://192.168.4.1` và chọn WiFi của nhà kính. Ghi lại IP thiết bị trong Serial Monitor. Mở `http://<IP-ESP32>/status` để xem dữ liệu. Trường `soil_sim` bằng 1 cho biết firmware đang mô phỏng độ ẩm đất.

Thư mục [esp32](esp32) chứa sketch Arduino thay thế gửi dữ liệu tới backend, với sơ đồ chân riêng. Dùng dự án PlatformIO ở trên cho mô hình trong ảnh.

### 2. Khởi động backend và dashboard

Cài JDK 21 và PostgreSQL, tạo cơ sở dữ liệu `smartfarm_cachua`. Tài khoản mặc định là `postgres`. Có thể đặt `DB_URL` và `SPRING_DATASOURCE_USERNAME` cho máy khác. Trong [backend](backend), thay các giá trị mẫu trước khi chạy.

```powershell
$env:DB_PASSWORD = '<mat-khau-PostgreSQL>'
$env:ESP32_BASE_URL = 'http://<IP-ESP32>'
.\mvnw.cmd spring-boot:run
```

Giữ terminal mở. Trên máy chạy backend, mở [dashboard](http://localhost:8085/) hoặc [API trạng thái](http://localhost:8085/api/v1/dashboard). Kiểm tra `device.online` và thời gian `latestReading.recordedAt` qua hai lần tải. Khi đổi WiFi, cập nhật `ESP32_BASE_URL` trong terminal và khởi động lại backend. [Hướng dẫn tìm lại IP trên Windows](Huong-dan-ket-noi-lai-ESP32.docx) dùng đường dẫn ví dụ trên máy triển khai.

Các [tệp SQL](database) mô tả cấu trúc dữ liệu. Backend dùng Hibernate để cập nhật bảng. Chạy `.\mvnw.cmd test` để kiểm tra khởi động với H2.

### 3. Kết nối ứng dụng Flutter

Cài Flutter có Dart 3.12 trở lên. Trong [mobile](mobile), chạy `flutter pub get` rồi `flutter run`. Mở **Cài đặt → URL API** và nhập `http://<IP-máy-chạy-backend>:8085/api/v1`. Điện thoại cần truy cập được máy tính qua mạng nội bộ.

## Camera và nhận diện lá

| Lá khỏe | Nghi nhiễm nấm |
| --- | --- |
| ![Hai lá được gắn nhãn khỏe](docs/images/la-khoe.png) | ![Lá được gắn nhãn nhiễm nấm](docs/images/nhiem-nam.png) |

Ảnh chụp luồng camera hiển thị độ tin cậy của từng dự đoán. Backend có API nhận kết quả tại `POST /api/v1/raspberry/leaf`. Dịch vụ camera trên Raspberry Pi và trọng số mô hình AI cần được cung cấp riêng.

<details>
<summary>Xem thêm 7 ảnh lắp ráp và vận hành</summary>

![Góc nhìn từ mái](docs/images/mo-hinh-6302.jpg)
![Cảm biến và hai luống trồng](docs/images/mo-hinh-6331.jpg)
![Mặt trước mô hình](docs/images/mo-hinh-6359.jpg)
![Cửa mái và đèn](docs/images/mo-hinh-6371.jpg)
![Quạt và đầu phun](docs/images/mo-hinh-6381.jpg)
![Bảng điều khiển bên hông](docs/images/mo-hinh-6398.jpg)
![Chi tiết đường ống và đầu dò đất](docs/images/mo-hinh-6413.jpg)

</details>
