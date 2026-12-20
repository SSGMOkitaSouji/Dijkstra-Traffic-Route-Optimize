# Nhật ký thay đổi cục bộ

- **1. Kiểm kê**. README.md, build.bat, src/, dữ liệu, thư mục lồng và tài liệu gốc. Xác định src/ là bản chính. Giữ nguyên các tệp gốc trong giai đoạn này.

- **2. Thiết kế**. docs/IMPLEMENTATION_PLAN.md. Quy định đơn vị, chuyển đổi dữ liệu, vòng đời trạng thái và mốc bình thường.

- **3. Lõi C++17**. src/{graph.h, traffic.h, dijkstra.*, map_data.cpp, graph_io.*, graphics_ui.cpp}, build.bat, tests/routing.cpp. Tách đọc ghi tệp, thêm XY2/GEO2 và cờ đóng. Tính trọng số khi lập danh sách kề, xác thực đầu vào và truy vết độc lập.

- **4. Hiển thị và tương tác**. src/{graphics_ui.cpp, ui_draw.inc, ui_events.inc, traffic_view.h}, tests/routing.cpp. Thêm Choose road, All normal, bốn màu, đường đóng, viền tím và chế độ hình học OSRM tùy chọn. Đồng bộ trọng số cho đồ thị nhập.

- **5. So sánh**. src/{dijkstra.*, graphics_ui.cpp, ui_draw.inc}, tests/routing.cpp. Chạy mốc với mọi đường thông thoáng, bỏ lưu bước của mốc. Hiển thị hai tuyến, chênh lệch, thời gian tuyến cũ khi có ùn tắc và cạnh bị ảnh hưởng.

- **6. Kiểm thử**. src/{graphics_ui.cpp, ui_draw.inc}, tests/{routing.cpp, dashboard.cpp}, data/demo.txt, DijkstraVisualizer.exe, docs/screenshots/. Sửa nhãn bị cắt khi kiểm tra ảnh, đồng bộ luồng tải lúc thoát và kiểm tra cấp phát. Cập nhật EXE gốc bằng bản dựng chéo.

- **7. Tài liệu và trình bày**. README.md, docs/{BAO_CAO.md, DEMO.md, TRINH_CHIEU.html}. Hoàn thành báo cáo sáu chương, kịch bản năm phút, vấn đáp và 11 trang trình chiếu ngoại tuyến có lời dẫn.
