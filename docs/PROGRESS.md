# Tiến độ theo giai đoạn

## 1. Kiểm kê

Đã rà soát README.md, build.bat, src/, dữ liệu, thư mục lồng và tài liệu gốc và bốn nhật ký trong docs/. Xác định src/ là bản chính. Giữ nguyên các tệp gốc trong giai đoạn này.

Không có bộ kiểm thử gốc. PASS trên Apple Clang 21 với chương trình kiểm tra tạm thời, đỉnh 0 đến 6 trên bốn mẫu lần lượt 3.2, 8.4, 20.2 và 15 km. Win32 chưa chạy.

## 2. Thiết kế

Đã rà soát docs/IMPLEMENTATION_PLAN.md và bốn nhật ký trong docs/. Quy định đơn vị, chuyển đổi dữ liệu, vòng đời trạng thái và mốc bình thường.

PASS khi chạy lại bốn mẫu và biên dịch chéo bản gốc bằng LLVM-MinGW UCRT x64, Clang 23.1.8. Chưa thử MSYS2 và giao diện Windows.

## 3. Lõi C++17

Đã rà soát src/{graph.h, traffic.h, dijkstra.*, map_data.cpp, graph_io.*, graphics_ui.cpp}, build.bat, tests/routing.cpp và bốn nhật ký trong docs/. Tách đọc ghi tệp, thêm XY2/GEO2 và cờ đóng. Tính trọng số khi lập danh sách kề, xác thực đầu vào và truy vết độc lập.

PASS tests/routing.cpp trên macOS và biên dịch chéo Win64. Các điều khiển mới và bảng so sánh thuộc bước tiếp theo.

## 4. Hiển thị và tương tác

Đã rà soát src/{graphics_ui.cpp, ui_draw.inc, ui_events.inc, traffic_view.h}, tests/routing.cpp và bốn nhật ký trong docs/. Thêm Choose road, All normal, bốn màu, đường đóng, viền tím và chế độ hình học OSRM tùy chọn. Đồng bộ trọng số cho đồ thị nhập.

PASS kiểm thử dữ liệu màu và trọng số cùng bộ lõi, biên dịch chéo Win64 thành công. Chưa kiểm tra điểm ảnh, menu và sự kiện trên Windows.
