# Bằng chứng kiểm thử

- **Giai đoạn 1**. Không có bộ kiểm thử gốc. PASS trên Apple Clang 21 với chương trình kiểm tra tạm thời, đỉnh 0 đến 6 trên bốn mẫu lần lượt 3.2, 8.4, 20.2 và 15 km. Win32 chưa chạy.

- **Giai đoạn 2**. PASS khi chạy lại bốn mẫu và biên dịch chéo bản gốc bằng LLVM-MinGW UCRT x64, Clang 23.1.8. Chưa thử MSYS2 và giao diện Windows.

- **Giai đoạn 3**. PASS tests/routing.cpp trên macOS và biên dịch chéo Win64. Các điều khiển mới và bảng so sánh thuộc bước tiếp theo.

- **Giai đoạn 4**. PASS kiểm thử dữ liệu màu và trọng số cùng bộ lõi, biên dịch chéo Win64 thành công. Chưa kiểm tra điểm ảnh, menu và sự kiện trên Windows.

- **Giai đoạn 5**. PASS ví dụ 3 phút ban đầu, 6.5 phút nếu giữ tuyến cũ, 4.5 phút khi đổi tuyến, gồm kiểm tra đóng đường, mất kết nối và biên dịch chéo. Cần thử trực quan hộp thoại và bố cục.

## Ma trận kiểm thử

Các kết quả PASS dưới đây chỉ áp dụng cho phạm vi đã chạy. Lõi dùng Apple Clang 21 trên macOS arm64, cả bản thường và bản có AddressSanitizer cùng UndefinedBehaviorSanitizer. Phần giao diện dùng LLVM-MinGW UCRT x64 và Wine Devel 11.23. Không bật NDEBUG vì kiểm thử sử dụng assert.

| # | Kết quả | Phép kiểm tra đã thực hiện |
|---|---|---|
| 1 | PASS | Đồ thị demo chọn A–B–D, 2 km và 3 phút khi bình thường. |
| 2 | PASS | A–B vẫn dài 1 km khi thời gian tăng từ 1,5 lên 5 phút. Có kiểm tra thêm cấu hình 10 km/h. |
| 3 | PASS | A–B nặng làm tuyến nhanh nhất chuyển sang A–C–D, 4,5 phút so với 6,5 phút nếu giữ tuyến. |
| 4 | PASS | A–B nặng và A–C vừa cho A–C–D trong 5,85 phút. |
| 5 | PASS | Đóng A–B loại cạnh ở cả hai chế độ, tuyến cũ bị chặn. |
| 6 | PASS | Đóng hai đường ra khỏi A cho đường đi rỗng, kể cả khi so sánh. |
| 7 | PASS | Khôi phục đưa về A–B–D và 3 phút. |
| 8 | PASS | Kiểm tra giá trị màu và trọng số ở hai chế độ. Đọc pixel A–B trên bitmap GDI+ và chuỗi nhãn thời gian của cả năm trạng thái dưới Wine. |
| 9 | PASS | Khi A–B nặng, chế độ km giữ A–B–D, chế độ phút chọn A–C–D. |
| 10 | PASS | Đọc sample.csv, TXT, GEO cũ, ghi và đọc lại XY2/GEO2, bốn mẫu. Kiểm tra trạng thái heap, nới lỏng, dừng sớm. Trên Wine gọi hàm thêm đỉnh, thêm đường, xóa đỉnh, Step, Auto với một nhịp WM_TIMER, Reset và nút All normal. |

Các ca bổ sung bao gồm ID sai, đồ thị rỗng và rời rạc, cạnh trùng, trọng số âm, NaN, tốc độ sai, tệp lỗi, cạnh bằng 0, trùng nguồn và đích, hai đường bằng nhau. Kết quả các tình huống A đến F theo thứ tự là 3, 3,9, 4,5, 4,5, 5,85 và 3 phút.

**NOT TESTED trên Windows 10/11 thật**. Cần chạy build.bat bằng GCC UCRT64, thử hộp thoại tệp và menu chuột phải bằng chuột, đổi DPI và giao diện sáng, kéo thả, phóng to, chờ Auto đến cuối, xác minh tải và bộ nhớ đệm OSM/OSRM có và không có mạng. Ảnh tạo từ phép vẽ trực tiếp của ứng dụng dưới Wine. Không dùng ảnh này để xác nhận hành vi Windows thật.

### Lặp lại trên máy phát triển

Từ thư mục gốc, chạy lệnh kiểm thử trong README. Trên macOS có thể thêm `-g -fsanitize=address,undefined -fno-omit-frame-pointer` vào lệnh clang++. Để chạy bộ kiểm thử vẽ trong MSYS2 UCRT64, dùng thư mục gốc có data/demo.txt. Lệnh này tạo năm PNG trong thư mục làm việc.

```sh
g++ -std=c++17 -O2 -static tests/dashboard.cpp src/graph_io.cpp src/dijkstra.cpp src/map_data.cpp -o dashboard.exe -lgdi32 -lcomdlg32 -luuid -loleaut32 -lole32 -luser32 -lkernel32 -lwininet -lgdiplus
./dashboard.exe
```

Với bản dựng chéo thay g++ bằng x86_64-w64-mingw32-clang++ và chạy tệp EXE bằng Wine. Không biên dịch thêm graphics_ui.cpp khi dựng dashboard.exe vì bài kiểm thử đã nạp lớp App trong cùng đơn vị biên dịch.

- **Giai đoạn 6**. PASS cả 10 nhóm trong phạm vi bảng, kể cả sanitizer cho lõi. Dưới Wine cửa sổ EXE hiện, phản hồi WM_NULL và thoát mã 0 sau WM_CLOSE. Đã xem lại năm ảnh kết xuất. NOT TESTED trên Windows thật và GCC MSYS2.

- **Giai đoạn 7**. PASS khi chạy lại bộ C++ thường và sanitizer, biên dịch chéo, thử cửa sổ EXE và bộ GDI+ dưới Wine. Đã kiểm tra liên kết nội bộ và mở cả 11 trang bằng Chrome, xác nhận ảnh, phím chuyển trang và lời dẫn. Còn các mục Windows và dịch vụ bản đồ nêu trong ma trận.
