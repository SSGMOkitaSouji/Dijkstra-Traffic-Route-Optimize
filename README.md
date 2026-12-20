# Dijkstra và mô phỏng ùn tắc giao thông

Ứng dụng C++17 cho Windows 10/11, dùng Win32 GDI và GDI+. Người dùng chọn đường, đặt mức ùn tắc hoặc đóng đường và quan sát Dijkstra tính lại tuyến. Ở ví dụ dưới đây, tuyến 2 km qua B mất 6,5 phút. Tuyến 3 km qua C chỉ mất 4,5 phút trong **cùng điều kiện giao thông**.

![Đường A–B ùn tắc nặng và tuyến A–C–D có viền tím](docs/screenshots/heavy.png)

Ảnh do bộ kiểm thử Win32 vẽ dưới Wine. Dữ liệu hoàn toàn mô phỏng. Đồ thị chỉ gồm các cạnh đã khai báo. Không dùng để chỉ đường thực tế.

## Chạy thử trong một phút

1. Dùng **DijkstraVisualizer.exe ở thư mục gốc** cùng thư mục data. Thư mục DijkstraVisualizer_new là bản lưu cũ của dự án gốc.
2. Nhấn Ctrl+O, mở [data/demo.txt](data/demo.txt), chọn **Weight → Travel time (min)**. Tuyến A–B–D dài 2 km mất 3 phút.
3. Chọn **Choose road → A-B → Heavy** hoặc bấm chuột phải lên đoạn A–B. Xem trọng số 5 phút và tuyến mới A–C–D. Bấm thanh so sánh để xem chi tiết.
4. Đổi sang **Distance (km)** để thấy A–B–D vẫn ngắn nhất. Chọn **Close road** để loại A–B. **All normal** mở lại mọi đường và xóa mọi mức ùn tắc.
5. [Kịch bản trình diễn và vấn đáp](docs/DEMO.md) có đủ sáu tình huống. Mở [bài trình chiếu tiếng Việt](docs/TRINH_CHIEU.html) bằng trình duyệt từ bản sao cục bộ, giữ thư mục screenshots cạnh tệp HTML.

## Dựng ứng dụng trên Windows

Cài MSYS2 và mở **MSYS2 UCRT64**. Cập nhật bằng `pacman -Syu`, khởi động lại shell nếu được yêu cầu, rồi chạy `pacman -S --needed mingw-w64-ucrt-x86_64-gcc`. Thư viện Windows dùng khi liên kết đã có trong bộ công cụ MinGW-w64. Không cần WinBGIm.

Trong VS Code chọn **File → Open Folder** và mở thư mục chứa build.bat. Có thể cài tiện ích C/C++ và chọn trình biên dịch `C:\msys64\ucrt64\bin\g++.exe`. Trong terminal PowerShell tại thư mục gốc chạy lần lượt hai lệnh sau. Chỉ chạy EXE sau khi thấy thông báo dựng thành công.

```powershell
.\build.bat
.\DijkstraVisualizer.exe
```

Nếu dùng shell UCRT64 tại thư mục gốc, có thể dùng lệnh tương đương.

```sh
g++ -std=c++17 -O2 -static -mwindows src/main.cpp src/graphics_ui.cpp src/dijkstra.cpp src/map_data.cpp src/graph_io.cpp -o DijkstraVisualizer.exe -lgdi32 -lcomdlg32 -luuid -loleaut32 -lole32 -luser32 -lkernel32 -lwininet -lgdiplus
./DijkstraVisualizer.exe
```

Bản EXE trong nhánh này được biên dịch chéo bằng LLVM-MinGW UCRT x64 trên macOS và thử khởi động với Wine. Xem [phạm vi đã kiểm thử](docs/TEST_RESULTS.md) trước khi trình diễn. Cần xác nhận lại trên Windows thật với MSYS2.

| Hiện tượng | Cách xử lý |
|---|---|
| Không tìm thấy g++ | Chọn đúng shell UCRT64, kiểm tra `g++ --version` và thêm thư mục ucrt64/bin vào PATH nếu MSYS2 nằm ở vị trí khác. |
| Lỗi liên kết readGraph hoặc GDI+ | Dùng lệnh đầy đủ có graph_io.cpp và các thư viện ở cuối. Không biên dịch riêng tệp .inc. |
| Permission denied khi ghi EXE | Đóng phiên đang chạy, dùng thư mục có quyền ghi và dựng lại. |
| Không tải được bản đồ | Vẫn tính được tuyến trên nền trống. Dùng demo.txt để minh họa ngoại tuyến. |
| Không còn đường đi | Kiểm tra các đường đóng, chọn All normal và kiểm tra kết nối của đồ thị. |

## Điều khiển

- Chọn một trong bốn bản đồ TP.HCM, đổi giao diện sáng/tối hoặc dùng bánh răng để nhập, lưu, bật chú giải, màu, trọng số, hình học OSRM, tốc độ Auto và tải lại mẫu.
- Chọn From và To hoặc bấm chuột phải lên đỉnh. Nút mũi tên đổi chiều. Method chọn chạy hết hoặc dừng khi chốt đích. Run Algorithm hiển thị kết quả cuối.
- Add Place thêm đỉnh. Add Road nối hai đỉnh và nhập km. Kéo đỉnh đổi vị trí hiển thị, chiều dài đã nhập giữ nguyên. Kéo nền, cuộn để thu phóng, dùng tâm ngắm để căn lại bản đồ. Esc hủy thao tác và thoát nếu không có công cụ đang mở.
- Step, Auto hoặc phím cách, phím trái/phải và danh sách Steps dùng để xem lại trạng thái. Reset xóa lịch sử tính toán và giữ giao thông. All normal thay đổi giao thông. Chỉnh giao thông dừng Auto và chạy lại khi có đủ hai đầu mút.
- Viền tím đánh dấu tuyến tối ưu. Lõi đường xanh lá, vàng, cam, đỏ ứng với bình thường, vừa, nặng, nghiêm trọng. Xám đậm là đường đóng. Reopen giữ mức trước lúc đóng. Chọn một mức cụ thể cũng mở đường.
- Ctrl+S **ghi đè data/graph.txt** cạnh EXE. Sao lưu tệp này nếu muốn giữ phiên trước. Ctrl+O mở TXT hoặc CSV.

## Dữ liệu và tương thích

Đồ thị vô hướng, tối đa 200 đỉnh và 2.000 cạnh, ID bắt đầu từ 0. Cấm khuyên, cạnh trùng hai chiều và độ dài âm hoặc không hữu hạn. TXT và CSV không có giao thông mặc định ở mức bình thường, tối ưu theo số gốc và giả định mỗi đơn vị là một km để mô phỏng thời gian. Hãy quy đổi trước nếu dữ liệu dùng đơn vị khác.

- [TXT mẫu](data/demo.txt) gồm số đỉnh, từng cặp x y, số cạnh, từng bộ u v km, rồi ID nguồn và đích. Giá trị -1 ở đầu mút biểu thị chưa chọn.
- [CSV mẫu](sample.csv) có ba cột from,to,weight, tiêu đề tùy chọn. Đỉnh thiếu ID ở giữa trở thành đỉnh cô lập. Ứng dụng sắp các đỉnh thành vòng tròn, chọn 0 và ID lớn nhất.
- Phần mở rộng GEO cũ chứa tọa độ và tên từng đỉnh, rồi mức 0/1/2 từng đường. Low, medium, high từng dùng 24/16/9 km/h. Dữ liệu cũ và bốn mẫu giữ thứ tự mức, chuyển thành Normal, Moderate, Heavy với 40/25/12 km/h. Vì vậy thời gian ước tính thay đổi. Severe dùng 5 km/h. Sửa simulationSpeeds trong src/traffic.h và dựng lại để đổi cấu hình.
- Bản mới ghi GEO2 cho bản đồ hoặc XY2 cho mặt phẳng. GEO2 chứa mỗi dòng vĩ độ, kinh độ và tên. Cả hai kết thúc bằng một dòng `mức cờ_đóng` mỗi cạnh, mức 0–3 và cờ 0/1. Trình đọc cũ có thể bỏ qua phần mở rộng và mất trạng thái khi lưu lại.

Nền bản đồ do OpenStreetMap contributors và HOT cung cấp qua OpenStreetMap France. Khi bật OSRM, ứng dụng gửi tọa độ hai đầu từng cạnh tới máy chủ minh họa để lấy hình dạng đường. Hình học này chỉ dùng để vẽ. Bộ nhớ đệm data/tiles và data/routes có thời hạn bảy ngày. Dùng đồ thị XY khi cần chạy không có mạng.

## Kiểm thử độc lập trên macOS và Linux

Từ thư mục gốc, dùng Apple Clang hoặc thay clang++ bằng g++ có hỗ trợ C++17. Lệnh này chỉ cần thư viện chuẩn. Tệp EXE không chạy trực tiếp trên macOS.

```sh
clang++ -std=c++17 -Wall -Wextra -Werror -pedantic -Isrc tests/routing.cpp src/dijkstra.cpp src/map_data.cpp src/graph_io.cpp -o /tmp/traffic-tests
/tmp/traffic-tests
```

Xem [kiến trúc và kế hoạch](docs/IMPLEMENTATION_PLAN.md), [báo cáo sáu chương](docs/BAO_CAO.md), [kết quả và lệnh kiểm thử GDI+](docs/TEST_RESULTS.md), [tiến độ](docs/PROGRESS.md) và [nhật ký thay đổi](docs/CHANGELOG.md).

Dự án kế thừa [Dijkstra-Traffic-Route-Optimize của SSGMOkitaSouji](https://github.com/SSGMOkitaSouji/Dijkstra-Traffic-Route-Optimize) tại aa9bbe0. Bản gốc đã có Dijkstra, ghi vết, bản đồ, chỉnh sửa, nhập tệp và ba mức giao thông. Nhánh này mở rộng mô hình chi phí, đóng đường, so sánh và kiểm thử.
