# Button Layout Editor (Geometry Dash 2.2091, Geode 6.0.0)

Mod kéo thả để đổi vị trí nút trong game.

> **Lưu ý:** code này CHƯA được biên dịch với Geode thật và CHƯA chạy thử trong game.
> Nếu build lỗi, hãy gửi toàn bộ log lỗi để sửa.

## Tính năng
- Kéo thả nút ở menu, popup, menu tạm dừng, editor, giao diện khi chơi.
- Lưu vị trí, tự áp dụng lại khi mở game.
- Hoàn tác (tối đa 100 bước), reset 1 nút / popup hoặc màn hình đang mở / tất cả.
- Bám lưới và nút mũi tên để chỉnh chính xác.
- Nút trong danh sách (vd: ô level): chỉnh 1 ô thì mọi ô cùng loại đổi theo.
- Không cộng dồn độ lệch khi game có layout hoặc animation.

## Cách dùng
1. Chạm nút nổi **UI** (kéo để dời nó) hoặc bấm **F8**.
2. Chạm một nút (viền vàng) rồi kéo.
3. Bấm **XONG** để lưu.

| Nút | Tác dụng |
|---|---|
| HOAN TAC | Hoàn tác |
| LUOI | Bật/tắt bám lưới (cỡ lưới chỉnh trong Settings) |
| AN LOP TREN | Ẩn popup trên cùng để chỉnh nút phía dưới |
| RESET NUT / RESET MAN | Reset nút đang chọn / các nút đang chỉnh được |
| TRAI PHAI LEN XUONG | Dịch 1 đơn vị (hoặc 1 ô lưới) |
| DOI THANH | Chuyển thanh công cụ lên trên / xuống dưới |
| XOA HET | Reset toàn bộ (bấm 2 lần; vẫn hoàn tác được) |

**Chỉnh nút khi đang chơi (vd nút pause):** tạm dừng → UI → AN LOP TREN → kéo → XONG.
Trên PC, bấm F8 lúc đang chơi thì game tự tạm dừng.
Khi đang chỉnh, đừng bấm ESC hay Space (mod chỉ chặn chuột và cảm ứng).

## Cách build

Trước hết, đổi `yourname` và `YourName` trong `mod.json` thành tên của bạn
(id chỉ dùng chữ thường không dấu).

### Cách 1: GitHub Actions (không cần cài công cụ lập trình)
1. Tạo tài khoản và một repository mới trên GitHub.
2. Giải nén, tải toàn bộ nội dung lên repo, giữ nguyên cấu trúc thư mục.
   `mod.json` phải nằm ở thư mục gốc.
3. Kiểm tra repo có file `.github/workflows/build.yml`. Thư mục bắt đầu bằng dấu chấm
   hay bị ẩn; nếu thiếu: Add file → Create new file → gõ đúng đường dẫn đó → dán nội dung.
4. Vào tab **Actions**, chờ build xong, tải artifact **Build Output** và giải nén lấy file `.geode`.

### Cách 2: Build trên máy tính
Cài Geode CLI và SDK theo https://docs.geode-sdk.org/getting-started/ rồi chạy `geode build`.

## Cài vào game
Cần GD 2.2091, Geode 6.0.0 trở lên và mod Node IDs 1.24.0 trở lên.
Chỉ tải Geode từ trang chính thức geode-sdk.org.
- Windows: `<thư mục Geometry Dash>/geode/mods/`
- Android: `/storage/emulated/0/Android/media/com.geode.launcher/game/geode/mods/`

Sau đó mở lại game. macOS/iOS: bỏ dấu `#` trong `build.yml` (chưa kiểm tra).

## Giới hạn
- Chỉ chỉnh nút dạng `CCMenuItem` (phần lớn nút của GD). Không gồm joystick/nút
  platformer, thanh trượt, ô nhập chữ, hay `geode::Button` của một số mod/Geode.
- Nút không có node ID được nhận diện theo thứ tự. Ở menu đổi nội dung theo trang
  (vd chọn icon, tab editor), độ lệch có thể áp vào nút khác nằm cùng vị trí.
- Nhiều popup dùng chung một lớp (vd hộp thông báo OK) có thể dùng chung vị trí.
- Cập nhật game, Node IDs hoặc mod khác có thể khiến vài nút mất vị trí đã lưu.
- Vị trí lưu theo đơn vị trong game; đổi tỉ lệ màn hình thì nên kiểm tra lại.
- Nếu lỡ đẩy nút ra ngoài màn hình: dùng HOAN TAC hoặc RESET MAN.

## Cấu trúc code
| File | Vai trò |
|---|---|
| `main.cpp` | Hook vòng lặp game, cảm ứng, phím tắt |
| `ButtonTracker` | Tìm nút, tạo khoá nhận diện, áp vị trí |
| `OffsetMath.hpp` | Thuật toán trả về gốc → cộng độ lệch |
| `LayoutStore` | Lưu/tải, hoàn tác, reset |
| `Editor` | Chế độ chỉnh sửa, kéo thả |
| `Hud` | Thanh công cụ, nút nổi, khung viền |
