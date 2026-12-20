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
