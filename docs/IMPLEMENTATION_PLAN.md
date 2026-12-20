# Kế hoạch triển khai

Thực hiện tuần tự 1. kiểm kê, 2. thiết kế, 3. lõi định tuyến và tệp, 4. giao diện, 5. so sánh, 6. kiểm thử, 7. báo cáo và trình bày. Mỗi bước có rà soát thay đổi, chạy kiểm thử sẵn có, ghi kết quả và commit cục bộ. Giữ C++17 và Win32 GDI.

## Kiến trúc gốc tại aa9bbe0

- README.md và build.bat dùng src/ từ thư mục gốc. WinMain chuyển tới runDijkstraVisualizer. DijkstraVisualizer_new có mã nguồn và README trùng hoàn toàn. Hai EXE đã có sẵn là bản cũ. Tài liệu Word và sơ đồ PNG là tài liệu tham khảo. Sơ đồ đề cập Python, Streamlit và Yen nhưng các thành phần này không có trong bản dựng.
- graph.h lưu Node theo chỉ số, x/y và vĩ độ, kinh độ. Edge vô hướng gồm u, v, w và traffic. map_data.cpp tạo bốn MapPreset, tên địa điểm và khung nhìn. App chọn đỉnh đầu và cuối, tự căn bản đồ rồi chạy ngay.
- dijkstra.cpp lập danh sách kề từ w, dùng priority_queue với greater, bỏ bản ghi cũ, nới lỏng nghiêm ngặt, lưu d, parent, done và heap theo bước. Có thể dừng khi chốt đích. Chưa kiểm tra chỉ số trước truy cập. App truy vết parent và tìm cạnh theo cặp đỉnh.
- graphics_ui.cpp sao chép các cạnh để thay w bằng số phút trên bản đồ, dùng 24/16/9 km/h cho low/medium/high. Phép tính lặp ở routeTotals. Đồ thị nhập chỉ dùng chi phí thô. Đọc TXT, GEO tùy chọn, CSV có tiêu đề hoặc dấu nháy. TXT chưa chặn cạnh trùng. Ctrl+S ghi data/graph.txt, bỏ traffic khi không có GEO.
- ui_draw.inc vẽ GDI+, đường tối ưu xanh lá dễ lẫn với low, bảng, hàng đợi và nhật ký. Downloader tải nền OSM HOT và hình học OSRM theo từng cạnh, lưu đệm bảy ngày. Khi thiếu dữ liệu vẫn có đoạn thẳng. Hình học ngoài không cấp trọng số. ui_events.inc xử lý kéo thả, phóng to, chọn đỉnh, menu chuột phải trên đường, Step/Auto/Reset và phím tắt. Sửa traffic đã chạy lại Dijkstra.
- Tái sử dụng bộ tính, luồng sự kiện, bộ vẽ và dữ liệu trên. Tách chi phí, truy vết và đọc tệp để kiểm thử độc lập. Mở rộng menu, chú giải và thanh kết quả. Không duy trì thêm một bản ứng dụng trong thư mục lồng.

### 1. Kiểm kê ✓

Xác định src/ là bản chính. Giữ nguyên các tệp gốc trong giai đoạn này.

## Quyết định thiết kế trước khi sửa mã

1. Giữ Edge::w là độ dài gốc. Bổ sung cờ closed độc lập để mở lại đúng mức trước đó. TrafficProfile cấu hình 40, 25, 12, 5 km/h. Suy ra tốc độ, thời gian bình thường, thời gian hiện tại và trọng số từ một hàm, không lưu bộ nhớ đệm có thể lỗi thời. Trọng số là km hoặc 60 × km / vận tốc. Kiểm tra số hữu hạn, không âm, vận tốc dương. Không đưa đường đóng vào danh sách kề.
2. Giữ ý nghĩa tương đối của GEO và mẫu cũ bằng bảng chuyển low → normal, medium → moderate, high → heavy. Thông báo thay đổi tốc độ khi đọc GEO. Tệp mới ghi rõ phiên bản và cờ đóng cho cả bản đồ và đồ thị x/y. TXT/CSV không có mức sẽ bắt đầu bình thường, mặc định tối ưu giá trị gốc, giả định đơn vị km khi mô phỏng. Chặn cạnh trùng vì tra cứu theo cặp đỉnh.
3. Một lần chạy giữ cố định chế độ và dữ liệu. Xóa lịch sử, dừng Auto trước khi kiểm tra và chạy lại. Dùng cùng Dijkstra để tính mốc tất cả đường mở, bình thường, cùng đỉnh, cùng chế độ. Chỉ giữ kết quả cuối của mốc. Không so sánh với kết quả cũ sau khi sửa mạng.
4. Menu chuột phải, chọn theo danh sách nếu các đoạn trùng, khôi phục tất cả, màu tím bao ngoài đường tối ưu. Ưu tiên đoạn thẳng theo đồ thị, cho phép bật hình học OSRM. Chỉ hiển thị so sánh khi đã kết thúc. Nêu rõ độ chênh hai kịch bản và chi phí đi lại tuyến gốc trong cùng điều kiện hiện tại.

### 2. Thiết kế ✓

Quy định đơn vị, chuyển đổi dữ liệu, vòng đời trạng thái và mốc bình thường.

### 3. Lõi C++17 ✓

Tách đọc ghi tệp, thêm XY2/GEO2 và cờ đóng. Tính trọng số khi lập danh sách kề, xác thực đầu vào và truy vết độc lập.

### 4. Hiển thị và tương tác ✓

Thêm Choose road, All normal, bốn màu, đường đóng, viền tím và chế độ hình học OSRM tùy chọn. Đồng bộ trọng số cho đồ thị nhập.

### 5. So sánh ✓

Chạy mốc với mọi đường thông thoáng, bỏ lưu bước của mốc. Hiển thị hai tuyến, chênh lệch, thời gian tuyến cũ khi có ùn tắc và cạnh bị ảnh hưởng.

### 6. Kiểm thử ✓

Sửa nhãn bị cắt khi kiểm tra ảnh, đồng bộ luồng tải lúc thoát và kiểm tra cấp phát. Cập nhật EXE gốc bằng bản dựng chéo.

### 7. Tài liệu và trình bày ✓

Hoàn thành báo cáo sáu chương, kịch bản năm phút, vấn đáp và 11 trang trình chiếu ngoại tuyến có lời dẫn.
