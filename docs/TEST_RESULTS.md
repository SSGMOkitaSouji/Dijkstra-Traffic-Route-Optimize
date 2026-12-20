# Bằng chứng kiểm thử

- **Giai đoạn 1**. Không có bộ kiểm thử gốc. PASS trên Apple Clang 21 với chương trình kiểm tra tạm thời, đỉnh 0 đến 6 trên bốn mẫu lần lượt 3.2, 8.4, 20.2 và 15 km. Win32 chưa chạy.

- **Giai đoạn 2**. PASS khi chạy lại bốn mẫu và biên dịch chéo bản gốc bằng LLVM-MinGW UCRT x64, Clang 23.1.8. Chưa thử MSYS2 và giao diện Windows.

- **Giai đoạn 3**. PASS tests/routing.cpp trên macOS và biên dịch chéo Win64. Các điều khiển mới và bảng so sánh thuộc bước tiếp theo.

- **Giai đoạn 4**. PASS kiểm thử dữ liệu màu và trọng số cùng bộ lõi, biên dịch chéo Win64 thành công. Chưa kiểm tra điểm ảnh, menu và sự kiện trên Windows.
