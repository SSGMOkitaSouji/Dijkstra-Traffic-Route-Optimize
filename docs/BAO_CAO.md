# Ứng dụng thuật toán Dijkstra tìm đường đi ngắn nhất khi xảy ra ùn tắc giao thông

## Chương 1. Mở đầu

Một sinh viên có hai đường đến trường. Đường qua B chỉ dài 2 km, đường qua C dài 3 km. Nếu cả hai thông thoáng và xe chạy cùng vận tốc, đường qua B nhanh hơn. Khi đoạn đầu qua B ùn tắc, sinh viên cần biết đi vòng có tiết kiệm thời gian hay không. Đây là câu hỏi mà mô hình trả lời bằng hai lần tính trên cùng mạng đường.

Mục tiêu của đề tài là cho phép người học tự đặt tình trạng đường, quan sát chi phí của từng cạnh, kiểm tra các bước nới lỏng và giải thích vì sao thuật toán chọn tuyến khác. Có hai tiêu chí độc lập là tổng chiều dài nhỏ nhất và tổng thời gian ước tính nhỏ nhất. Tình trạng giao thông do người thao tác cung cấp. Chương trình chưa tự phát hiện ùn tắc từ cảm biến và không dự báo giao thông trong lúc xe đang đi.

Phạm vi gồm đồ thị vô hướng nhỏ, bốn mạng minh họa tại TP.HCM và dữ liệu tự nhập. Mỗi cặp đỉnh có tối đa một đường. Đường có thể bị đóng cả hai chiều. Các tọa độ và khoảng cách trên bản đồ mẫu là ước lượng phục vụ học tập.

## Chương 2. Cơ sở lý thuyết

### 2.1. Đồ thị có trọng số

Gọi G = (V, E), trong đó V là tập giao điểm hoặc địa điểm và E là tập đường nối. Với cạnh e, đặt L(e) là chiều dài theo km, v(e) là vận tốc theo km/h. Chi phí của đường đi là tổng trọng số của các cạnh trên đường đó. Khi chọn km, trọng số bằng L(e). Khi chọn phút, trọng số bằng 60L(e)/v(e). Tất cả các cạnh tham gia đều có chiều dài không âm và vận tốc dương. Đường đóng nằm ngoài tập cạnh khả dụng.

### 2.2. Dijkstra và hàng đợi ưu tiên

Khởi tạo d[s] = 0 ở nguồn s và d[v] = ∞ ở các đỉnh khác. Hàng đợi ưu tiên lấy cặp (chi phí, ID) nhỏ nhất ra trước. Khi chốt u, thuật toán thử qua mỗi cạnh mở (u,v). Nếu d[u] + w(u,v) < d[v], thuật toán thay d[v], ghi parent[v] = u và đưa cặp mới vào hàng đợi. Bản ghi cũ có thể còn trong heap. Thuật toán bỏ qua nó khi lấy ra nếu đỉnh đã chốt hoặc chi phí lớn hơn giá trị hiện tại.

Vì mọi trọng số đều không âm, một đường vòng qua đỉnh chưa chốt có chi phí tạm thời thấp nhất cũng không thể cải thiện giá trị của đỉnh đang được chốt. Có thể dừng ngay khi chốt đích. Dừng khi vừa nhìn thấy đích lần đầu có thể cho kết quả sai. Nếu hàng đợi cạn và đích vẫn có chi phí vô hạn, không có đường đi. Nếu nguồn trùng đích, tuyến chỉ gồm một đỉnh và tổng chi phí bằng 0.

Với danh sách kề và heap nhị phân trên đồ thị đơn, phần tìm đường tốn O((|V| + |E|) log |V|) thời gian và O(|V| + |E|) bộ nhớ. Bản minh họa còn sao chép bảng và heap mỗi khi ghi bước. Với S trạng thái và kích thước heap lớn nhất H, phần này có thể tốn thêm O(S(|V| + H)) thời gian và bộ nhớ. Tổng hợp tuyến dài k cạnh bằng cách tra từng cạnh trong danh sách tốn O(k|E|). Vì vậy không thể suy ra hiệu năng giao diện chỉ từ độ phức tạp của Dijkstra.

## Chương 3. Thiết kế hệ thống

### 3.1. Dữ liệu và công thức

Graph chứa hai dãy nodes và edges. Node có mã, vị trí x/y và tọa độ địa lý. Edge lưu hai đầu u, v, độ dài w, mức traffic và cờ closed. RoadCost trả về tốc độ, số phút bình thường, số phút hiện tại và trọng số theo chế độ. Việc suy ra các giá trị này khi cần ngăn sai lệch giữa bảng, nét vẽ và kết quả tính.

| Trạng thái | Màu | Vận tốc mô phỏng | Phút cho 1 km |
|---|---|---:|---:|
| 0. Bình thường | Xanh lá | 40 km/h | 1,5 |
| 1. Vừa | Vàng | 25 km/h | 2,4 |
| 2. Nặng | Cam | 12 km/h | 5 |
| 3. Nghiêm trọng | Đỏ | 5 km/h | 12 |
| Đóng | Xám đậm | Không áp dụng | Loại khỏi đồ thị tính toán |

Trọng số ban đầu theo thời gian bằng 60L/40. Đặt mức 2 cho cạnh 1 km làm nó tăng từ 1,5 lên 5 phút. Trọng số theo khoảng cách vẫn là 1 km. Đường đóng lưu lại mức cũ để có thể mở lại. Hàm tính trả về vô hạn cho trạng thái này và bước lập danh sách kề bỏ qua cạnh đó.

### 3.2. Luồng thuật toán

```mermaid
flowchart TD
    A[Chọn hai đỉnh, tiêu chí hoặc sửa giao thông] --> B[Xóa lịch sử và dừng Auto]
    B --> C{Đầu vào hợp lệ?}
    C -->|Không| X[Thông báo và chờ sửa]
    C -->|Có| D[Lập danh sách kề theo km hoặc phút, bỏ đường đóng]
    D --> E[Đưa nguồn với chi phí 0 vào heap]
    E --> F{Heap còn phần tử?}
    F -->|Có| G[Lấy cặp nhỏ nhất]
    G --> H{Bản ghi cũ hoặc đỉnh đã chốt?}
    H -->|Có| F
    H -->|Không| I[Chốt đỉnh và ghi trạng thái]
    I --> J{Đã chốt đích và bật dừng sớm?}
    J -->|Không| K[Nới lỏng cạnh và đưa chi phí tốt hơn vào heap]
    K --> F
    F -->|Không| L[Truy vết hoặc báo không có đường]
    J -->|Có| L
    L --> M[Tính lại mốc bình thường bằng cùng Dijkstra, bỏ ghi bước]
    M --> N[Vẽ tuyến và so sánh khi đến trạng thái cuối]
```

### 3.3. Giao diện và so sánh

Khung trái chọn điểm đi, điểm đến, tiêu chí và điều khiển quá trình phát lại. Khung giữa vẽ đồ thị và so sánh. Khung phải chứa điều khiển giao thông, bảng chi phí, ba mục ưu tiên đầu sau khi lọc bản ghi cũ, nhật ký và kết quả. Viền tím biểu thị tuyến tối ưu. Màu bên trong vẫn cho biết tình trạng từng đoạn. Khi hình học trùng nhau, danh sách Choose road cho phép chọn đúng cặp đỉnh.

Mốc trước ùn tắc luôn mở tất cả các đường và đặt mức 0 cho cùng mạng, cùng đầu mút và cùng tiêu chí. Mốc này có thể khác lần chạy liền trước. Khi sửa mạng, mốc cũng thay đổi. Giao diện tách chênh lệch giữa hai kịch bản khỏi thời gian đi tuyến gốc trong tình trạng hiện tại. Nếu tuyến gốc có đường đóng, giao diện báo bị chặn.

## Chương 4. Cài đặt

Nền tảng là [kho mã của SSGMOkitaSouji](https://github.com/SSGMOkitaSouji/Dijkstra-Traffic-Route-Optimize/tree/aa9bbe0). Bản gốc đã có WinMain, lớp App, thuật toán Dijkstra dùng heap, ghi trạng thái, Step/Auto/Reset, sửa đồ thị, nhập TXT/CSV, bốn bản đồ và ba mức giao thông. Bản gốc cũng đã tính phút trên bản đồ. Nhóm mở rộng các phần đó ở thư mục src gốc.

| Thành phần | Phần mở rộng trong nhánh |
|---|---|
| graph.h, traffic.h, traffic_view.h | Tách cờ đóng, cấu hình vận tốc, roadCost và describeRoad dùng chung cho tính toán và hiển thị. |
| map_data.cpp, graph_io.cpp và graph_io.h | Chuyển mức low, medium, high thành bình thường, vừa, nặng. Thay bộ tốc độ 24/16/9 bằng 40/25/12 km/h. Đọc GEO cũ, lưu GEO2 hoặc XY2. |
| dijkstra.cpp và dijkstra.h | Kiểm tra chỉ số và trọng số, lọc cạnh đóng, reconstructPath và compareRoutes. Lần tính mốc chỉ giữ trạng thái cuối. |
| graphics_ui.cpp, ui_events.inc, ui_draw.inc | Chọn cạnh gần con trỏ, sửa mức, khôi phục, xóa lịch sử cũ, hiển thị đơn vị, chú giải, bảng so sánh và danh sách đường bị ảnh hưởng. |
| build.bat, tests/ | Liên kết mô-đun đọc tệp, kiểm thử lõi và vẽ bảng điều khiển Win32. |

Mỗi lần giao thông thay đổi, chương trình chạy lại Dijkstra từ đầu trên một bộ trọng số cố định. Các bước phát lại thuộc lần chạy mới. Phần nền OpenStreetMap HOT không quyết định chi phí. Tùy chọn OSRM lấy hình dạng từng cạnh. Dijkstra vẫn xét đúng các cạnh của Graph, không xét toàn bộ mạng đường thực tế mà OSRM biết. Khi mất mạng, ứng dụng có thể vẽ đường thẳng trên nền trống. Dữ liệu XY chạy hoàn toàn ngoại tuyến.

## Chương 5. Kiểm thử và kết quả

### 5.1. Kiểm tra bằng tay

Trong [đồ thị demo](../data/demo.txt), A–B và B–D mỗi cạnh dài 1 km. A–C và C–D mỗi cạnh dài 1,5 km. Khi xe chạy 40 km/h, tuyến qua B mất 3 phút và tuyến qua C mất 4,5 phút.

![Tuyến qua B khi mọi đường bình thường](screenshots/normal.png)

Khi A–B ùn tắc nặng, bước đầu từ A cho d[B] = 5 và d[C] = 2,25 phút. Thuật toán chốt C trước, đặt d[D] = 2,25 + 2,25 = 4,5 và parent[D] = C. Đỉnh D có chi phí nhỏ hơn B nên được chốt tiếp theo. Truy ngược D, C, A và đảo thứ tự cho tuyến A–C–D.

![Chuyển qua C khi A–B ùn tắc nặng](screenshots/heavy.png)

Đi qua B lúc này mất 5 + 1,5 = 6,5 phút. Đi qua C tiết kiệm 2 phút **trong cùng điều kiện**. So với 3 phút khi tất cả đường thông thoáng, thời gian tối ưu tăng 1,5 phút. Nếu đổi tiêu chí sang km, thuật toán vẫn chọn tuyến qua B vì 2 < 3.

### 5.2. Sáu tình huống chạy tự động

| Tình huống | Điều kiện, các cạnh khác bình thường | Tuyến nhanh nhất | Phút |
|---|---|---|---:|
| A | Tất cả bình thường | A–B–D | 3 |
| B | A–B vừa | A–B–D | 3,9 |
| C | A–B nghiêm trọng | A–C–D | 4,5 |
| D | A–B đóng | A–C–D | 4,5 |
| E | A–B nặng và A–C vừa | A–C–D | 5,85 |
| F | Khôi phục | A–B–D | 3 |

![Cạnh đóng không tham gia định tuyến](screenshots/closed.png)

Ảnh do tests/dashboard.cpp gọi hàm vẽ GDI+ của App dưới Wine trên macOS. Các kiểm tra độc lập gồm phép tính bằng tay, so khớp giá trị mong đợi trong C++ và đọc màu điểm ảnh. [Bảng kiểm thử](TEST_RESULTS.md) ghi phạm vi của từng kết quả. Chưa xác nhận trình biên dịch MSYS2 và toàn bộ thao tác trực tiếp trên Windows 10/11.

## Chương 6. Kết luận

Mô hình cho thấy mức vừa trên A–B chưa đủ để đổi tuyến. Khi tốc độ giảm còn 12 km/h, phương án đi xa hơn 1 km giúp đến sớm hơn 2 phút trong cùng kịch bản. Đóng cả hai đường ra khỏi A làm đích không thể tới được. Khôi phục trả về tuyến ban đầu.

Các giới hạn hiện tại gồm vận tốc cố định theo mức, đường hai chiều đối xứng, không tính thời gian chờ tại nút giao và chi phí lưu nhiều trạng thái. Có thể mở rộng bằng cạnh có hướng, dữ liệu tốc độ đã kiểm chứng theo khung giờ và cơ chế chỉ lưu phần thay đổi giữa hai bước. Trước khi dùng dữ liệu thật cần kiểm tra đơn vị, đồng bộ tọa độ với đoạn đường và đánh giá sai số trên hành trình độc lập.
