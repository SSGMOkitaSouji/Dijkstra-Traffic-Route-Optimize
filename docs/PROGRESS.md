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

## 5. So sánh

Đã rà soát src/{dijkstra.*, graphics_ui.cpp, ui_draw.inc}, tests/routing.cpp và bốn nhật ký trong docs/. Chạy mốc với mọi đường thông thoáng, bỏ lưu bước của mốc. Hiển thị hai tuyến, chênh lệch, thời gian tuyến cũ khi có ùn tắc và cạnh bị ảnh hưởng.

PASS ví dụ 3 phút ban đầu, 6.5 phút nếu giữ tuyến cũ, 4.5 phút khi đổi tuyến, gồm kiểm tra đóng đường, mất kết nối và biên dịch chéo. Cần thử trực quan hộp thoại và bố cục.

## 6. Kiểm thử

Đã rà soát src/{graphics_ui.cpp, ui_draw.inc}, tests/{routing.cpp, dashboard.cpp}, data/demo.txt, DijkstraVisualizer.exe, docs/screenshots/ và bốn nhật ký trong docs/. Sửa nhãn bị cắt khi kiểm tra ảnh, đồng bộ luồng tải lúc thoát và kiểm tra cấp phát. Cập nhật EXE gốc bằng bản dựng chéo.

PASS cả 10 nhóm trong phạm vi bảng, kể cả sanitizer cho lõi. Dưới Wine cửa sổ EXE hiện, phản hồi WM_NULL và thoát mã 0 sau WM_CLOSE. Đã xem lại năm ảnh kết xuất. NOT TESTED trên Windows thật và GCC MSYS2.

## 7. Tài liệu và trình bày

Đã rà soát README.md, docs/{BAO_CAO.md, DEMO.md, TRINH_CHIEU.html} và bốn nhật ký trong docs/. Hoàn thành báo cáo sáu chương, kịch bản năm phút, vấn đáp và 11 trang trình chiếu ngoại tuyến có lời dẫn.

PASS khi chạy lại bộ C++ thường và sanitizer, biên dịch chéo, thử cửa sổ EXE và bộ GDI+ dưới Wine. Đã kiểm tra liên kết nội bộ và mở cả 11 trang bằng Chrome, xác nhận ảnh, phím chuyển trang và lời dẫn. Còn các mục Windows và dịch vụ bản đồ nêu trong ma trận.
