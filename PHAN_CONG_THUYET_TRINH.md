# PHÂN CHIA HỌC VÀ THUYẾT TRÌNH THUẬT TOÁN ĐỒ HỌA (NHÓM 3 NGƯỜI)

Tài liệu này phân chia các thuật toán đồ họa máy tính tiêu biểu trong dự án **3D Endless Supercar Dodger** cho **3 thành viên** học và trình bày trước giảng viên, kèm vị trí chính xác trong mã nguồn, phím tắt demo trực tiếp và các câu hỏi vấn đáp trọng tâm.

---

## 1. BẢNG TỔNG QUAN PHÂN CÔNG

| Thành viên | Chủ đề phụ trách | File code chính | Thuật toán tiêu biểu | Phím tắt demo |
| :---: | :--- | :--- | :--- | :---: |
| **Người 1** | Đồ họa 2D cơ sở & Cắt xén | `algo_2d.h`, `algo_2d.cpp`, `drawHUD()` (`main.cpp`) | Bresenham, Midpoint Circle, Cohen-Sutherland, Chiếu `gluOrtho2D` | **`M`** |
| **Người 2** | Mô hình hóa 3D, Biến đổi & Camera | `algo_3d_geometry.h`, `algo_3d_geometry.cpp`, `main.cpp` | Pháp tuyến CCW (`calcNormal`), Khối 3D, Biến đổi phân cấp (`glPushMatrix`), `gluLookAt` / `gluPerspective`, AABB & Planar Shadow | **`C`**, **`A/D`**, **`W/S`**, **`Space`** |
| **Người 3** | Khử mặt khuất, Tô bóng, Chiếu sáng & Sương mù | `algo_shading_culling.h`, `algo_shading_culling.cpp`, lưới đường (`algo_3d_geometry.cpp`) | Wireframe, Back-face Culling, Z-Buffer, Flat & Gouraud Shading, Phong Lighting & Spotlight, Subdivided Road Grid, Linear Fog | **`1`**, **`2`**, **`3`**, **`4`**, **`N`** |

---

## 2. CHI TIẾT PHẦN HỌC CỦA TỪNG THÀNH VIÊN

### NGƯỜI 1: THUẬT TOÁN ĐỒ HỌA 2D CƠ SỞ & CẮT XÉN

#### 1.1. Các thuật toán cần nắm và vị trí trong code
1. **Thuật toán vẽ đoạn thẳng Bresenham (`drawLineBresenham`)**
   - **Vị trí:** `algo_2d.cpp` (dòng `25–48`), khai báo tại `algo_2d.h` (dòng `45`).
   - **Ứng dụng:** Vẽ 4 cạnh khung viền radar và vạch lề đường trong `drawMinimap` (`algo_2d.cpp`, dòng `175–188`), cùng 2 vạch phân làn sau cắt xén (dòng `196`, `199`).
   - **Nguyên lý cốt lõi:** Chỉ dùng phép toán số nguyên (`dx`, `dy`, `sx`, `sy`, biến sai số `err = dx - dy`, `e2 = 2 * err`) để rasterize bằng `GL_POINTS`, tránh phép tính số thực và hàm làm tròn như DDA; xử lý đủ cả 8 góc phần tám.
2. **Thuật toán cắt xén đoạn thẳng Cohen-Sutherland (`cohenSutherlandClip`, `computeOutCode`)**
   - **Vị trí:** `algo_2d.cpp` (dòng `99–155`), khai báo tại `algo_2d.h` (dòng `73`).
   - **Ứng dụng:** Cắt 2 vạch phân làn trên Minimap (`algo_2d.cpp`, dòng `191–200`).
   - **Nguyên lý cốt lõi:**
     - Gán mã vùng 4-bit (`INSIDE = 0`, `LEFT = 1`, `RIGHT = 2`, `BOTTOM = 4`, `TOP = 8`).
     - `(code1 | code2) == 0`: Chấp nhận tức thì (cả 2 đầu mút nằm trong cửa sổ).
     - `(code1 & code2) != 0`: Loại bỏ tức thì (cả 2 đầu mút nằm cùng phía ngoài một cạnh).
     - Trường hợp giao biên: Tính giao điểm với cạnh ngoài và cập nhật lại mã vùng trong vòng lặp.
     - *Điểm nhấn khi trình bày:* Trong `drawMinimap` (dòng `192–193`), 2 vạch phân làn cố tình được khởi tạo vượt quá khung (`miniY - 10` đến `miniY + miniH + 10`) để chứng minh thuật toán cắt gọn về đúng vùng `[roadMinX, roadMinY, roadMaxX, roadMaxY]` trước khi gọi `drawLineBresenham`.
3. **Thuật toán vẽ đường tròn & tô đặc Midpoint (`drawCircleMidpoint`)**
   - **Vị trí:** `algo_2d.cpp` (dòng `53–94`), khai báo tại `algo_2d.h` (dòng `59`).
   - **Ứng dụng:** Vẽ các phương tiện giao thông (`fill = true`, dòng `223–239`) và siêu xe người chơi (`fill = false` cho viền trắng, `fill = true` cho lõi xanh, dòng `248–251`).
   - **Nguyên lý cốt lõi:** Khởi tạo `x = 0, y = r`, biến quyết định `p = 1 - r`. Nếu `p < 0` chọn điểm $E$ (`p += 2*x + 1`); ngược lại giảm `y` chọn điểm $SE$ (`p += 2*(x - y) + 1`). Tận dụng tính đối xứng 8 phần (`plot8`) và quét ngang `[xc - px .. xc + px]`, `[xc - py .. xc + py]` khi tô đặc.
4. **Chuyển đổi tọa độ 3D sang 2D HUD (`worldToMinimap` & `gluOrtho2D`)**
   - **Vị trí:** `worldToMinimap` tại `algo_2d.cpp` (dòng `202–211`); thiết lập chiếu trực giao `gluOrtho2D` tại `drawHUD` (`main.cpp`, dòng `378–386`, gọi `drawMinimap` ở dòng `449`).

#### 1.2. Câu hỏi cô có thể hỏi (Người 1)
- **Hỏi:** *Tại sao `drawLineBresenham` không gọi hàm `putPixel` ở dòng 16 mà gọi trực tiếp `glVertex2i`?*  
  **Đáp:** `putPixel` mở/đóng `glBegin(GL_POINTS)...glEnd()` cho mỗi điểm ảnh, nên `drawLineBresenham` và `drawCircleMidpoint` đặt vòng lặp vào trong một cặp `glBegin(GL_POINTS)...glEnd()` duy nhất để giảm chi phí gọi hàm OpenGL, còn `putPixel` giữ làm hàm minh họa nguyên thủy.
- **Hỏi:** *Làm sao chứng minh Cohen-Sutherland đang thực sự chạy trên Minimap?*  
  **Đáp:** Chỉ vào dòng `192–200` trong `algo_2d.cpp`: đoạn thẳng phân làn cố ý bắt đầu ở `miniY - 10` và kết thúc ở `miniY + miniH + 10` (nằm ngoài khung radar), nhờ `cohenSutherlandClip` cắt về `[roadMinY, roadMaxY]` nên vạch kẻ không bị tràn ra ngoài khung khi bấm **`M`** bật Minimap.

---

### NGƯỜI 2: MÔ HÌNH HÓA 3D, PHÉP BIẾN ĐỔI HÌNH HỌC & CAMERA

#### 2.1. Các thuật toán cần nắm và vị trí trong code
1. **Tính Vector Pháp tuyến & Quy ước đỉnh ngược chiều kim đồng hồ (CCW)**
   - **Vị trí:** `crossProduct`, `normalize`, `calcNormal` tại `algo_3d_geometry.cpp` (dòng `21–41`); các khối nguyên thủy `drawCuboid` (dòng `47–94`), `drawPyramid` (dòng `96–129`), `drawCylinder` (dòng `163–197`), `drawCone` (dòng `199–232`).
   - **Nguyên lý cốt lõi:**
     - Công thức: $\vec{N} = \text{normalize}((v_1 - v_0) \times (v_2 - v_0))$.
     - Quy ước đỉnh **CCW** khi nhìn từ bên ngoài giúp vector pháp tuyến hướng ra ngoài khối, đảm bảo cả tính toán ánh sáng lẫn **Back-face Culling** (`GL_CCW`) hoạt động chính xác.
     - Hình trụ (`drawCylinder`) và hình nón (`drawCone`) xấp xỉ mặt cong bằng đa giác (`slices`) với góc chia `2 * M_PI / slices`.
2. **Phép biến đổi hình học 3D phân cấp (Matrix Stack)**
   - **Vị trí:**
     - `drawSportsWheel` (`algo_3d_geometry.cpp`, dòng `268–329`): Xoay ±90° quanh trục $Z$ theo `isLeft`, tịnh tiến `-width * 0.5f` để căn giữa bánh xe, xoay lăn quanh trục bánh (`rollRot`), và xoay lặp 5 lần góc `72.0f` vẽ 5 chấu mâm.
     - `drawSuperCar` (`algo_3d_geometry.cpp`, dòng `334–454`): Tịnh tiến xe đến `(x, 0, z)`, nghiêng thân xe `glRotatef(-rollAngle, 0, 0, 1)` khi chuyển làn, lắp ghép cản, cabin, kính chắn gió bán trong suốt (`GL_BLEND`, dòng `379–401`), gương, cánh gió, 4 ống xả và 4 bánh xe.
     - 4 phương tiện giao thông (`drawSemiTruck`, `drawCityBus`, `drawPickupTruck`, `drawSedanCar`, dòng `464–727`) và cảnh quan (`drawHouse`, `drawTree`, `drawLamppost`, `drawMountains`, dòng `732–820`).
   - **Cập nhật góc quay bánh xe theo vật lý:** Trong `update()` (`main.cpp`, dòng `592–594`), góc quay tăng theo quãng đường di chuyển: `wheelRotationAngle += (movedDist / wheelRadius) * (180.0f / M_PI)` với `wheelRadius = 0.36f`.
3. **Phép chiếu phối cảnh, Camera (`gluLookAt`), Đổ bóng gầm xe & Va chạm AABB**
   - **Phép chiếu phối cảnh (`reshape`):** `main.cpp` (dòng `762–773`), gọi `gluPerspective(60.0, aspect, 0.5, 300.0)`.
   - **3 góc nhìn Camera (`setupCamera`):** `main.cpp` (dòng `335–358`), dùng `gluLookAt` cho góc nhìn sau xe (`CAM_THIRD_PERSON`), toàn cảnh trên cao (`CAM_TOP_DOWN`) và mui xe (`CAM_FIRST_PERSON`), chuyển đổi bằng phím **`C`**.
   - **Đổ bóng phẳng (`drawVehicleShadow`):** `algo_3d_geometry.cpp` (dòng `237–258`), vẽ hình elip 16 cạnh bán trong suốt (`GL_BLEND`) đặt tại độ cao `Y = 0.015f`.
   - **Phát hiện va chạm AABB (`struct AABB`):** `main.cpp` (dòng `89–120` và vòng kiểm tra trong `update()` dòng `600–618`), kiểm tra giao nhau đồng thời trên cả 3 trục $X, Y, Z$ theo kích thước riêng của từng loại xe (`setupVehicleSpecs`, dòng `161–202`).

#### 2.2. Câu hỏi cô có thể hỏi (Người 2)
- **Hỏi:** *Vì sao cần `glPushMatrix()` và `glPopMatrix()` khi vẽ xe và bánh xe?*  
  **Đáp:** Để cô lập phép biến đổi cục bộ của từng bộ phận (như quay bánh xe hay đặt vị trí gương, ống xả) trên ngăn xếp ma trận `GL_MODELVIEW`, tránh làm biến đổi của bộ phận này ảnh hưởng cộng dồn sang các bộ phận khác.
- **Hỏi:** *Tại sao đổ bóng gầm xe ở `Y = 0.015f` chứ không phải `Y = 0.0f`?*  
  **Đáp:** Mặt đường nhựa nằm ở `Y = 0.0f`. Nếu vẽ bóng ở đúng `0.0f` sẽ xảy ra xung đột độ sâu (**Z-fighting**) gây nhấp nháy; nâng nhẹ lên `0.015f` giúp bóng luôn nằm ngay trên mặt đường.
- **Hỏi:** *Khi dùng `glScalef` (như trong `drawHouse`, `drawTree`), vector pháp tuyến có bị sai lệch không?*  
  **Đáp:** Có nếu tỉ lệ scale làm thay đổi độ dài vector pháp tuyến; chương trình đã bật `glEnable(GL_NORMALIZE)` trong `main()` (`main.cpp`, dòng `812`) để OpenGL tự chuẩn hóa lại pháp tuyến về độ dài đơn vị.

---

### NGƯỜI 3: KHỬ MẶT KHUẤT, TÔ BÓNG, CHIẾU SÁNG PHONG & SƯƠNG MÙ

#### 3.1. Các thuật toán cần nắm và vị trí trong code
1. **4 Chế độ Khử mặt khuất & Tô bóng (`applyRenderMode`)**
   - **Vị trí:** `algo_shading_culling.cpp` (dòng `14–57`), enum `RenderMode` tại `algo_shading_culling.h` (dòng `23–28`), xử lý phím toggle **`1`–`4`** tại `main.cpp` (dòng `650–664`).
   - **Phân tích đối chiếu 4 chế độ khi demo:**
     - **Phím `1` (`MODE_WIREFRAME`, dòng `16–22`):** `glPolygonMode(GL_FRONT_AND_BACK, GL_LINE)`, tắt Z-Buffer, tắt Back-face Culling, tắt Lighting và Fog để quan sát toàn bộ lưới đa giác thô.
     - **Phím `2` (`MODE_BACKFACE_CULL`, dòng `24–32`):** Bật `GL_CULL_FACE` (`GL_BACK`, `GL_CCW`) để loại các mặt quay lưng về camera, **cố ý tắt `GL_DEPTH_TEST`** → chứng minh nhược điểm: Back-face Culling chỉ khử được mặt sau của từng khối đơn lẻ chứ không xử lý được thứ tự che khuất giữa nhiều vật thể trước/sau.
     - **Phím `3` (`MODE_DEPTH_FLAT`, dòng `34–42`):** Bật **Z-Buffer** (`GL_DEPTH_TEST`, `GL_LEQUAL`) kết hợp **Tô bóng phẳng Flat Shading** (`glShadeModel(GL_FLAT)`) → khử mặt khuất chính xác theo pixel, mỗi đa giác được tô một màu đồng nhất nên thấy rõ các cạnh gãy/facet.
     - **Phím `4` (`MODE_GOURAUD_FULL`, dòng `44–56`):** Kết hợp **Z-Buffer** + **Back-face Culling** + **Tô bóng mượt Gouraud Shading** (`glShadeModel(GL_SMOOTH)`) + **Chiếu sáng đầy đủ** → tính màu tại từng đỉnh và nội suy tuyến tính mượt mà bên trong đa giác.
2. **Mô hình chiếu sáng Phong, Spotlight & Chia lưới mặt đường**
   - **Thiết lập nguồn sáng (`setupLighting`):** `algo_shading_culling.cpp` (dòng `62–115`), bật/tắt Ngày/Đêm bằng phím **`N`** (`main.cpp`, dòng `666–670`):
     - **Ban ngày:** Nguồn sáng định hướng vô cực `GL_LIGHT0` (`W = 0.0f` tại `{25.0f, 50.0f, 35.0f, 0.0f}`), tắt `GL_LIGHT1`.
     - **Ban đêm:** `GL_LIGHT0` ánh trăng mờ + **Đèn pha Spotlight** `GL_LIGHT1` gắn ở đầu xe (`spotPos = {carX, 0.65f, carZ - 1.9f, 1.0f}` với `W = 1.0f`), hướng chiếu `{0.0f, -0.12f, -1.0f}`, góc mở `GL_SPOT_CUTOFF = 42.0f`, độ tập trung `GL_SPOT_EXPONENT = 12.0f`, và suy giảm khoảng cách bậc 2 (`1.0f`, `0.015f`, `0.0006f`).
   - **Vật liệu phản xạ & phát xạ (`applyMaterial`, `applyEmissiveMaterial`):** `algo_shading_culling.cpp` (dòng `147–170`), thiết lập thành phần `GL_AMBIENT_AND_DIFFUSE`, `GL_SPECULAR`, `GL_SHININESS` và `GL_EMISSION` (cho đèn hậu, đèn pha, biển Taxi, đèn đường ban đêm).
   - **Kỹ thuật chia lưới mặt đường (`Subdivided Road Grid`):** `algo_3d_geometry.cpp` (dòng `853–873`), chia mặt nhựa đường thành lưới nhỏ (`nx = 12` cột ngang, bước dọc `dz = 1.8f`) bằng `GL_QUADS`.
3. **Sương mù chiều sâu tuyến tính (`setupFog`)**
   - **Vị trí:** `algo_shading_culling.cpp` (dòng `127–142`).
   - **Nguyên lý cốt lõi:** Dùng `GL_FOG_MODE = GL_LINEAR` với `GL_FOG_START = 35.0f`, `GL_FOG_END = 160.0f`. Công thức hòa trộn $C = f \cdot C_{\text{object}} + (1 - f) \cdot C_{\text{fog}}$, trong đó $f = \frac{z_{\text{end}} - z}{z_{\text{end}} - z_{\text{start}}}$. Màu sương mù đồng bộ với `glClearColor` (xanh da trời ban ngày / xanh đen ban đêm) để làm mờ chân trời và che vết cắt đột ngột tại `zFar`.

#### 3.2. Câu hỏi cô có thể hỏi (Người 3)
- **Hỏi:** *Tại sao mặt đường không vẽ bằng 1 hình chữ nhật lớn mà phải chia thành nhiều ô lưới nhỏ (`nx = 12, dz = 1.8f`)?*  
  **Đáp:** OpenGL cố định tính chiếu sáng Gouraud tại các **đỉnh**. Nếu mặt đường chỉ có 4 đỉnh ở rất xa đầu xe thì đèn pha Spotlight ban đêm sẽ không tạo được vệt sáng loang tròn trên mặt đường. Chia lưới nhỏ giúp có nhiều đỉnh nằm trong vùng nón sáng để Gouraud nội suy vệt sáng mịn. *(Có thể demo ngay bằng cách bấm `N` rồi chuyển `1` → `3` → `4`.)*
- **Hỏi:** *Khác biệt giữa chế độ phím `2` và phím `3`/`4` là gì?*  
  **Đáp:** Phím `2` chỉ bật Back-face Culling (`GL_CULL_FACE`) và tắt `GL_DEPTH_TEST`, nên vật ở xa vẽ sau vẫn có thể đè lên vật ở gần. Phím `3` và `4` bật `GL_DEPTH_TEST` (Z-Buffer) mới khử mặt khuất chính xác cho toàn cảnh 3D.

---

## 3. KỊCH BẢN TRÌNH BÀY NHANH (5–7 PHÚT)

1. **Chạy chương trình:**
   ```bash
   make clean && make && ./game
   ```
2. **Người 2 trình bày trước (khoảng 2 phút):**
   - Giới thiệu cấu trúc xe & cảnh quan 3D, cách tính pháp tuyến CCW (`calcNormal`), phép biến đổi phân cấp bánh xe/thân xe.
   - Bấm **`A/D`** (nghiêng xe), **`W/S`** (tốc độ quay bánh), **`C`** (đổi 3 góc nhìn Camera), cho va chạm xe để minh họa hộp bao **AABB** rồi bấm **`Space`** chơi lại.
3. **Người 3 trình bày tiếp (khoảng 2 phút):**
   - Bấm lần lượt **`1` → `2` → `3` → `4`** để cô thấy rõ sự thay đổi từ Wireframe → Back-face Culling (lỗi đè hình khi thiếu Z-Buffer) → Z-Buffer + Flat → Gouraud + Phong.
   - Bấm **`N`** chuyển sang Ban đêm, chỉ vào vệt sáng đèn pha Spotlight trên mặt đường chia lưới và hiệu ứng sương mù tuyến tính phía xa.
4. **Người 1 chốt phần 2D (khoảng 1.5–2 phút):**
   - Chỉ vào góc trên bên phải (bấm **`M`** bật/tắt Minimap) và giải thích luồng phối hợp `gluOrtho2D` + `drawLineBresenham` + `cohenSutherlandClip` + `drawCircleMidpoint` để đồng bộ vị trí xe 3D lên radar 2D.
