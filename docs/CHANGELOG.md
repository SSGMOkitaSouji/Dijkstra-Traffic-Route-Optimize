# Nhật ký thay đổi cục bộ

- **1. Kiểm kê**. README.md, build.bat, src/, dữ liệu, thư mục lồng và tài liệu gốc. Xác định src/ là bản chính. Giữ nguyên các tệp gốc trong giai đoạn này.

- **2. Thiết kế**. docs/IMPLEMENTATION_PLAN.md. Quy định đơn vị, chuyển đổi dữ liệu, vòng đời trạng thái và mốc bình thường.

- **3. Lõi C++17**. src/{graph.h, traffic.h, dijkstra.*, map_data.cpp, graph_io.*, graphics_ui.cpp}, build.bat, tests/routing.cpp. Tách đọc ghi tệp, thêm XY2/GEO2 và cờ đóng. Tính trọng số khi lập danh sách kề, xác thực đầu vào và truy vết độc lập.
