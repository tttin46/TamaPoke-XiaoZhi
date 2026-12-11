# TamaPoke for XiaoZhi AI Box

![Version](https://img.shields.io/badge/version-1.2.1-8A2BE2)
![Board](https://img.shields.io/badge/board-XiaoZhi%20AI%20Box%20(ESP32--S3)-E7352C?logo=espressif&logoColor=white)
![ESP-IDF](https://img.shields.io/badge/ESP--IDF-v5.5-blue?logo=espressif&logoColor=white)
![Code](https://img.shields.io/badge/code-MIT-blue)

**English:** [README.md](README.md)

Game nuôi thú ảo phong cách Pokémon (tamagotchi) cho **hộp XiaoZhi AI**: hộp
ESP32-S3 có màn 2.0" 296×240, cảm ứng và loa, vốn chạy trợ lý AI XiaoZhi.
Firmware này thay trợ lý AI bằng một game hoàn chỉnh: nuôi Pokémon, cho tiến
hoá, ấp trứng, lấp đầy Pokédex, đánh bại các Gym và đấu với hộp của bạn bè
qua sóng không dây.

Đây là bản **port phần cứng** của [TamaPoke](https://github.com/DylanPDao/TamaPoke)
(firmware v3.11), vốn viết cho board màn tròn AMOLED 466×466. Phần logic game
giữ gần như nguyên vẹn; repo này bổ sung lớp phần cứng của board, giao diện
cho màn chữ nhật, sprite lưu trong flash và hệ thống build bằng ESP-IDF.

> ### Ghi công
> TamaPoke do **Quique Tortosa** viết ([socquique/TamaPoke](https://github.com/socquique/TamaPoke)),
> được mở rộng trong bản fork [DylanPDao/TamaPoke](https://github.com/DylanPDao/TamaPoke).
> Toàn bộ game, quy trình làm hình và bộ phát nhạc là công sức của họ. Nếu
> thích bản port này, hãy ghé tặng sao cho các repo gốc.
>
> **Dự án cá nhân của người hâm mộ, phi thương mại.** Mã nguồn theo giấy phép
> MIT. Tên và hình Pokémon thuộc © Nintendo / Game Freak / The Pokémon Company;
> hình pixel lấy từ [PMD SpriteCollab](https://github.com/PMDCollab/SpriteCollab)
> (CC BY-NC 4.0). Tiếng kêu các loài thuộc © Nintendo / Game Freak / The Pokémon
> Company, tải từ thư viện Pokémon Showdown lúc build và không lưu trong repo.
> Hiệu ứng âm thanh là CC0 ([sfx/CREDITS.md](sfx/CREDITS.md)). Không bán thiết bị hay firmware làm từ dự án này.

> **Nạp firmware này sẽ xoá firmware trợ lý AI XiaoZhi.** Muốn dùng lại
> XiaoZhi thì nạp lại firmware gốc của XiaoZhi.

## Ảnh màn hình

Chụp bằng emulator trong `tools/emu`, giống từng điểm ảnh với màn thật
(296×240, phóng 2 lần).

| Màn chính | Tiến hoá | Chọn Pokémon khởi đầu |
|---|---|---|
| <img src="docs/screens/home.png" width="260"> | <img src="docs/screens/evolve.png" width="260"> | <img src="docs/screens/starter.png" width="260"> |

| Chiến đấu | Gym | Đấu LAN |
|---|---|---|
| <img src="docs/screens/battle.png" width="260"> | <img src="docs/screens/gyms.png" width="260"> | <img src="docs/screens/lan.png" width="260"> |

## Tính năng

Giữ đầy đủ tính năng của TamaPoke v3.11:

- **Chăm sóc:** 4 chỉ số (FOOD, ENE, JOY, HYG) giảm theo thời gian thật, kể
  cả khi tắt màn; cho ăn, ngủ, tắm, luyện tập.
- **Lớn lên:** mỗi giờ thật lên 1 cấp (tối đa 100), tiến hoá đúng cấp như game
  gốc, Eevee tiến hoá nhiều nhánh, nút EVOLVE! có thể chờ.
- **Trứng:** độ hiếm thường, hiếm, huyền thoại; shiny (1/48, tốt nhất 1/8 nếu
  chăm tốt); 3 kiểu kết thúc (chia tay, thả đi, nghỉ hưu).
- **Chiến đấu:** theo lượt với bảng khắc hệ thật, STAB, hiệu ứng trạng thái,
  IV, TM, chỉ số luyện tập; nhạc và hiệu ứng âm thanh kiểu Game Boy.
- **Gym:** Kanto, Johto, Hoenn, Sinnoh, Unova, mỗi vùng 8 thủ lĩnh, Elite 4 và
  nhà vô địch, có chế độ EASY và HARD.
- **Đội hình và kho:** 6 con trong đội, còn lại vào kho.
- **Đấu LAN:** hai hộp đấu với nhau qua ESP-NOW, không cần router hay cài đặt
  WiFi.
- **Pokédex** có ảnh thu nhỏ, **6 ngôn ngữ giao diện**, đồng hồ và mức pin.
- **Gọi chăm sóc (mới trong bản port):** Pokémon gọi bạn bằng tiếng kêu của
  chính nó và đèn LED khi đói, buồn, mệt hay bẩn; chu kỳ nhắc tính theo tốc độ
  tụt chỉ số của game. Bật/tắt: cài đặt (vuốt xuống) → CALL ON/OFF.
- **Âm thanh thật (v1.2):** mọi trạng thái phát tiếng kêu gốc của loài (lấy từ
  thư viện tiếng kêu của Pokémon Showdown); mọi thao tác, từ bấm nút bất kỳ tới
  cho ăn, tắm, trò luyện tập và chiến đấu, đều có hiệu ứng âm thanh lấy từ hai
  bộ CC0. Nghe thử trong [docs/audio-preview](docs/audio-preview).

Khác biệt so với bản gốc:

| | TamaPoke gốc | Bản port này |
|---|---|---|
| Màn hình | tròn 466×466 AMOLED (QSPI) | 296×240 TFT NV3023 (SPI), góc bo tròn |
| Giao diện | thiết kế cho màn tròn | bố trí lại cho màn chữ nhật; chữ to hơn ở menu |
| Cảm ứng | CST9217 | CST816S, có màn hiệu chỉnh 4 điểm |
| Sprite | thẻ microSD | nén trong flash, chọn lúc build bằng **menuconfig** |
| Nút nguồn | nút PWR của AXP2101 | nút BOOT |
| Âm lượng | trong menu cài đặt | nút VOL+ / VOL- vật lý (và menu) |
| Đồng hồ | chip RTC PCF85063 | đồng hồ phần mềm lưu trong NVS (board không có RTC) |
| Build | Arduino CLI | ESP-IDF v5.5, arduino-esp32 làm component |

## Phần cứng hỗ trợ

Hộp "XiaoZhi AI" bán với tên **OSTB XiaoZhi 3st / D-Solution 2.0"** (bản 2 mic).
Ở Việt Nam, mạch này được bán dưới tên **Loa AI DS-02** (Loa Chatbot AI DS-02):

<img src="docs/images/loa-ai-ds-02.jpg" width="420" alt="Loa AI DS-02">

| | Loa AI DS-02 |
|---|---|
| Kích thước | 48 × 40 × 25 mm |
| Màn hình | cảm ứng 2 inch LCD (firmware này dùng 296×240) |
| Chip | ESP32-S3 N16R8 (16 MB flash, 8 MB PSRAM) |
| Pin | 600 mAh |
| Kết nối | WiFi, cổng USB-C (sạc, nạp firmware) |
| Tính năng gốc | trò chuyện AI XiaoZhi, đồng hồ |
| Màu sắc | đỏ, trắng, xanh, vàng, đen |

Các loa "XiaoZhi" khác trên thị trường có thể trông giống nhưng khác màn hình
hoặc chân cắm. Trước khi nạp, hãy chắc chắn máy của bạn đúng là DS-02 /
OSTB XiaoZhi 3st.

Thông số mạch:

- ESP32-S3 **N16R8** (16 MB flash, 8 MB PSRAM)
- Màn 2.0" 296×240 SPI, chip NV3030B/NV3023
- Cảm ứng CST816S, codec ES8311 + ampli NS4150
- Nút BOOT, VOL+, VOL-, pin có báo sạc

Chân cắm, bảng phân vùng: [docs/HARDWARE.md](docs/HARDWARE.md). Các mẫu hộp
XiaoZhi khác dùng màn và chân khác, cần sửa `main/port/pin_config.h` và
`main/port/xz_display.cpp`.

## Nạp nhanh firmware có sẵn

Tải `tamapoke-xiaozhi-vX.Y-full.bin` ở trang [bản phát hành mới nhất](https://github.com/tttin46/TamaPoke-XiaoZhi/releases/latest).
Bản này có đủ Pokémon từ Kanto tới Alola (790 con, kèm shiny).

**Trên trình duyệt (Chrome hoặc Edge, không cần cài gì):**

1. Cắm hộp vào máy bằng cáp USB-C **có truyền dữ liệu**. Nếu máy không nhận
   cổng, giữ nút **BOOT**, bấm reset (hoặc cắm lại cáp) rồi thả BOOT.
2. Mở <https://espressif.github.io/esptool-js/>, chọn baudrate 460800, bấm
   **Connect** và chọn cổng của hộp.
3. Bấm **Erase Flash** (bắt buộc lần đầu, xoá firmware XiaoZhi).
4. Flash Address `0x0`, chọn file `tamapoke-xiaozhi-vX.Y-full.bin`, bấm **Program**.
5. Bấm reset hoặc cắm lại cáp.

**Bằng dòng lệnh:**

```
pip install esptool
esptool --chip esp32s3 -p COM5 -b 460800 erase-flash
esptool --chip esp32s3 -p COM5 -b 460800 write-flash 0x0 tamapoke-xiaozhi-vX.Y-full.bin
```

Lần đầu bật máy sẽ hiện màn **hiệu chỉnh cảm ứng**: chạm lần lượt vào 4 dấu
`+`. Sau đó chọn vùng và Pokémon khởi đầu là bắt đầu chơi.

Cập nhật bản mới **mà không mất save**: xem
[docs/FLASHING.md](docs/FLASHING.md#update-without-losing-the-save) (chỉ nạp
`tamapoke_xiaozhi.bin` ở `0x20000` và `sprites.bin` ở `0x420000`, không bấm
Erase).

## Điều khiển

| Nút | Tác dụng |
|---|---|
| BOOT, bấm nhanh | tắt / bật màn |
| VOL+ / VOL- | âm lượng 0 tới 10 (hiện trên màn); 0 là tắt tiếng |
| Giữ VOL- khi bật máy | hiệu chỉnh lại cảm ứng |
| Giữ đồng thời VOL+ và VOL- (1,5 giây) | màn **Factory reset**: xoá save, chọn Pokémon mới (giữ hiệu chỉnh cảm ứng và giờ) |

| Cảm ứng | Tác dụng |
|---|---|
| Chạm tên ở trên cùng | thẻ chỉ số, Pokédex, cài đặt, nghỉ hưu |
| Chạm vào Pokémon | vuốt ve (thêm vui và độ gắn bó) |
| Vuốt lên | hồ sơ, chiến đấu, chiêu thức, luyện tập |
| Vuốt xuống | cài đặt: giờ, âm thanh, ngôn ngữ |
| Vuốt sang trái | Gym và đấu LAN |
| Vuốt sang phải | đội hình và kho |
| Giữ Pokémon 3 giây | thả Pokémon (nó vào đội hình chờ) |
| Chạm trứng 3 lần | trứng nở ngay |

Bốn nút ở màn chính: **quả táo** (cho ăn), **mặt trăng** (ngủ), **bong bóng**
(tắm), **quả tạ** (luyện tập).

Hướng dẫn chơi chi tiết 3 trang, in được: [docs/user-guide-vi.pdf](docs/user-guide-vi.pdf).

## Tự build

Tóm tắt (chi tiết, build không cần mạng và emulator ở
[docs/BUILDING.md](docs/BUILDING.md)):

```
# 1. Cài ESP-IDF v5.5 (Windows: ESP-IDF Installer), mở "ESP-IDF 5.5 CMD"
# 2. Sprite: tải https://github.com/DylanPDao/TamaPoke dạng ZIP, giải nén
#    CẠNH thư mục này để có ../TamaPoke-main/web/sprites-*.pak
git clone https://github.com/tttin46/TamaPoke-XiaoZhi
cd TamaPoke-XiaoZhi
python tools/fetch_cries.py   # 3. tuỳ chọn: tải tiếng kêu các loài vào cries/ (cần ffmpeg)
idf.py set-target esp32s3
idf.py menuconfig        # mục "TamaPoke (Xiaozhi 3st)": màn, cảm ứng, chọn Pokémon
idf.py build
idf.py -p COM5 erase-flash flash monitor     # lần đầu
idf.py -p COM5 flash monitor                 # các lần sau, giữ save
```

### Chọn Pokémon nạp vào firmware

`idf.py menuconfig` → **TamaPoke (Xiaozhi 3st)** → **Pokemon nap vao firmware (sprite)**:

- **Thu muc chua sprites-\*.pak:** thư mục `web` của TamaPoke gốc.
- **Kanto / Johto / ... / Alola:** lấy trọn vùng. Bỏ chọn hết nếu chỉ muốn vài con.
- **Them tung Pokemon:** tên, số dex hoặc khoảng, ví dụ `pikachu, 1, 4, 7, 147-149, gengar`.
- **Kem ca dong tien hoa** (nên bật), **Kem doi hinh cac gym**, **Kem ban shiny**.

Pokémon khởi đầu của mỗi vùng có mặt luôn được thêm. Toàn bộ 790 con kèm
shiny chiếm 6.26 MB trong phân vùng 11.9 MB. Chỉ những vùng có đủ Pokémon
khởi đầu mới chọn được để chơi, và trứng chỉ nở ra Pokémon có hình trong
flash. Chi tiết: [docs/SPRITES.md](docs/SPRITES.md).

## Tài liệu

| File | Nội dung |
|---|---|
| [docs/HARDWARE.md](docs/HARDWARE.md) | board, chân cắm, bảng phân vùng, thay thế RTC/PMU/thẻ SD |
| [docs/FLASHING.md](docs/FLASHING.md) | nạp lần đầu, cập nhật giữ save, sao lưu save, quay về XiaoZhi |
| [docs/BUILDING.md](docs/BUILDING.md) | cài ESP-IDF, các tuỳ chọn menuconfig, build không mạng, emulator |
| [docs/SPRITES.md](docs/SPRITES.md) | cách chọn, đóng gói và đọc sprite |
| [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) | cách bản port hoạt động: canvas, bố cục, cảm ứng, âm thanh, đồng hồ |
| [docs/TROUBLESHOOTING.md](docs/TROUBLESHOOTING.md) | xử lý lỗi màn, cảm ứng, âm thanh, đồng hồ; lệnh serial |
| [docs/user-guide-vi.pdf](docs/user-guide-vi.pdf) | hướng dẫn chơi nhanh |
| [CHANGELOG.md](CHANGELOG.md) | lịch sử phiên bản |

Tài liệu kỹ thuật trong `docs/` viết bằng tiếng Anh.

## Hạn chế đã biết

- Đấu LAN: đã sửa lỗi rớt kết nối ở v1.0.1; đang thử trọn một trận giữa hai hộp.
- Board không có chip RTC: giờ vẫn chạy qua sleep và reset (lưu mỗi 10 phút),
  nhưng phải chỉnh lại sau khi pin cạn hẳn.
- Vài nhãn nhỏ (số HP khi đấu, tên trong đội hình) còn hơi nhỏ trên màn 2".
- Chưa dùng micro (ES7210).

## Giấy phép

Mã nguồn theo giấy phép MIT, xem [LICENSE](LICENSE). Giấy phép này chỉ áp dụng
cho mã nguồn, **không** áp dụng cho tên và hình Pokémon (© Nintendo / Game
Freak / The Pokémon Company; hình pixel từ PMD SpriteCollab, CC BY-NC 4.0),
chỉ dùng cho mục đích cá nhân, phi thương mại. Dự án không liên kết hay được
bảo trợ bởi Nintendo, Game Freak, The Pokémon Company hay dự án XiaoZhi.

## Ghi công

- **Quique Tortosa**: tác giả TamaPoke gốc ([socquique/TamaPoke](https://github.com/socquique/TamaPoke))
- Bản fork **DylanPDao/TamaPoke**: các tính năng v3.x, vùng, gym, LAN, trình nạp web
- Cộng đồng **PMD SpriteCollab**: hình pixel Pokémon
- Dự án **XiaoZhi ESP32** và nhà sản xuất board: sơ đồ chân và chuỗi khởi tạo màn
- [arduino-esp32](https://github.com/espressif/arduino-esp32) và [ESP-IDF](https://github.com/espressif/esp-idf) của Espressif
