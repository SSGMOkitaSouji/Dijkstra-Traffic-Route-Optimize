# Kịch bản trình diễn và vấn đáp

## Chuẩn bị

Mở bản EXE tại thư mục gốc. Giữ sẵn data/demo.txt và bài trình chiếu TRINH_CHIEU.html cùng thư mục screenshots. Dùng phím trái, phải để chuyển trang trình chiếu và phím N để xem lời dẫn. Trong ứng dụng, Esc khi không có công cụ đang mở sẽ thoát. Không cần lưu đè graph.txt để trình diễn.

## Trình diễn trong năm phút

**Phút 1. Giới thiệu ứng dụng gốc.** Chọn Trung tâm Q1, Weight → Distance (km), rồi Run Algorithm. Chỉ ra Bến Thành và Bạch Đằng. Quãng đường theo đồ thị là 3,2 km. Nói rõ bốn bản đồ, bảng chi phí, heap và bộ phát lại đã có trong phiên bản gốc. Các đoạn nối và mức giao thông dùng để minh họa. Nếu nền không tải, tiếp tục bằng đồ thị ngoại tuyến.

**Phút 2. Tạo mốc A.** Nhấn Ctrl+O, mở data/demo.txt, chọn Travel time (min), bấm All normal. Hỏi lớp chọn đi qua B hay C. Giải thích hai cạnh qua B mỗi cạnh 1 km, tổng 3 phút ở 40 km/h. Đường qua C dài 3 km mất 4,5 phút. Dùng Step vài lần để chỉ ra heap và cột Prev. Bấm Run Algorithm để xem kết quả cuối.

**Phút 3. Tăng ùn tắc B và C.** Dùng Choose road, chọn A-B rồi Moderate. Tổng qua B tăng lên 3,9 phút nên chưa đổi tuyến. Chọn lại A-B rồi Heavy. Đọc trọng số cạnh là 5 phút. Chỉ vào viền tím qua C và bấm Details. So sánh 6,5 với 4,5 phút trong cùng điều kiện. Đổi Weight sang Distance, tuyến qua B vẫn ngắn hơn. Đổi về Travel time, đặt Severe. Riêng A–B nay mất 12 phút, tuyến qua C vẫn mất 4,5 phút.

**Phút 4. Đóng đường D.** Bấm All normal để tuyến qua B trở lại. Chọn A-B rồi Close road. Chỉ ra đường xám và tuyến thay thế qua C. Đóng cả A-C để xuất hiện No route. Mở A-C bằng Reopen. Nêu lý do không thể gán một số phút rất lớn cho đường cấm.

**Phút 5. Nhiều cạnh E và phục hồi F.** Bấm All normal, đặt A-B Heavy và A-C Moderate. Hai phương án lần lượt mất 6,5 và 5,85 phút. Nhấn Auto, sau đó bấm All normal để chứng minh ứng dụng ngừng phát lịch sử cũ và tính lại 3 phút. Nhấn Reset để xóa lịch sử. Chọn Run Algorithm để kết thúc.

## Câu hỏi giảng viên có thể đặt

1. **Vì sao chọn Dijkstra?** Trọng số đều không âm, có một nguồn và cần giải thích từng lần chốt đỉnh. Bộ ghi bước hiện có giúp đối chiếu với tính tay.
2. **Tính trọng số thế nào?** Khi tối ưu chiều dài, dùng km. Khi tối ưu thời gian, lấy km chia cho km/h rồi nhân 60 để có phút. Cộng các trọng số cùng đơn vị.
3. **Ùn tắc tăng có luôn làm đổi đường?** Không. Mức vừa đưa tổng qua B lên 3,9 phút, vẫn ít hơn 4,5 phút qua C.
4. **Vì sao tuyến đổi ở mức nặng?** A–B mất 5 phút và B–D thêm 1,5 phút. Tổng qua C chỉ là 4,5 phút. Ngưỡng hòa là khi A–B mất 3 phút, tức vận tốc 20 km/h.
5. **Ngắn nhất và nhanh nhất khác nhau thế nào?** Một tiêu chí tối thiểu hóa tổng km, tiêu chí kia tối thiểu hóa tổng phút. Khi tốc độ đồng đều, hai tổng tỉ lệ thuận.
6. **Dijkstra có hỗ trợ trọng số động không?** Mỗi lần chạy giả định trọng số cố định. Chương trình áp dụng thay đổi giữa hai lần tính, dựng lại danh sách kề rồi chạy lại từ đầu.
7. **Đóng đường xử lý ra sao?** Bỏ cạnh khỏi cả hai chiều khi dựng danh sách kề. Nếu đích không thể tới, d ở đích là vô hạn và không có tuyến để vẽ.
8. **Có dữ liệu thời gian thực không?** Không. Người dùng nhập mức giả lập. OSM cung cấp nền và OSRM tùy chọn cung cấp hình học. Hai dịch vụ không cung cấp chi phí mô phỏng.
9. **Độ phức tạp là gì?** Phần Dijkstra trên đồ thị đơn dùng heap tốn O((V + E) log V) thời gian và O(V + E) bộ nhớ. Khi ghi S bước, việc sao chép bảng và heap kích thước tối đa H tốn thêm O(S(V + H)). Bản so sánh chạy lại một lần không lưu lịch sử.
10. **Giới hạn chính là gì?** Mạng nhỏ, chưa có đường một chiều, tốc độ không đổi trong từng lượt và chưa xét đèn đỏ hay giao thông tương lai. Cần xác minh giao diện trên máy Windows dùng để thuyết trình.
11. **“Time change +1,5 min” có mâu thuẫn với tiết kiệm 2 phút không?** Không. Mốc bình thường là 3 phút. Khi có ùn tắc, tuyến mới 4,5 phút chậm hơn mốc 1,5 phút nhưng nhanh hơn giữ đường cũ 6,5 phút đúng 2 phút.
