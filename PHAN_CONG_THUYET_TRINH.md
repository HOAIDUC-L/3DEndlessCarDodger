# PHÂN CHIA HỌC VÀ THUYẾT TRÌNH THUẬT TOÁN ĐỒ HỌA (NHÓM 3 NGƯỜI)

Tài liệu này phân chia các thuật toán đồ họa máy tính tiêu biểu trong dự án **3D Endless Supercar Dodger** cho **3 thành viên** học và trình bày trước giảng viên. Toàn bộ các thuật toán 2D & 3D (Ma trận, Matrix Stack, Back-face Culling, Chiếu sáng Phong + Spotlight, Tô bóng Flat/Gouraud và Sương mù tuyến tính) đều **tự cài đặt 100% trên CPU bằng C++**; OpenGL chỉ giữ vai trò xuất hình (`glVertex4f`/`glColor4f` trong `flushRenderBatch()`), Z-Buffer (`GL_DEPTH_TEST`), hòa trộn `GL_BLEND` và giao diện 2D.

---

## 1. BẢNG TỔNG QUAN PHÂN CÔNG

| Thành viên | Chủ đề phụ trách | File code chính | Thuật toán tiêu biểu (tự tính CPU) | Phím tắt demo |
| :---: | :--- | :--- | :--- | :---: |
| **Người 1** | Đồ họa 2D cơ sở & Cắt xén | `algo_2d.h`, `algo_2d.cpp`, `drawHUD()` (`main.cpp`) | Bresenham, Midpoint Circle, Cohen-Sutherland, Chiếu `matOrtho2D` | **`M`** |
| **Người 2** | Mô hình hóa 3D, CPU Matrix Stack & Camera | `algo_3d_geometry.h`, `algo_3d_geometry.cpp`, `main.cpp` | Pháp tuyến CCW (`calcNormal`), Khối 3D, `Matrix4x4` + CPU Matrix Stack (`pushModelMatrix`/`popModelMatrix`/`multModelMatrix`), `matLookAt`/`matPerspective`, AABB & Planar Shadow | **`C`**, **`A/D`**, **`W/S`**, **`Space`** |
| **Người 3** | Khử mặt khuất, Tô bóng, Chiếu sáng & Sương mù trên CPU | `algo_shading_culling.h`, `algo_shading_culling.cpp`, lưới đường (`algo_3d_geometry.cpp`) | `isFrontFacingCPU` (Back-face Culling), `computePhongLightingCPU` (Phong + Spotlight), Flat & Gouraud (`renderTriangleCPU`), `applyLinearFogCPU`, Subdivided Road Grid | **`1`**, **`2`**, **`3`**, **`4`**, **`N`** |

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
4. **Chuyển đổi tọa độ 3D sang 2D HUD (`worldToMinimap` & `matOrtho2D`)**
   - **Vị trí:** `worldToMinimap` tại `algo_2d.cpp` (dòng `202–211`); thiết lập ma trận chiếu trực giao tự cài đặt `matOrtho2D` (nạp qua `loadMatrixGL`) tại `drawHUD` (`main.cpp`, dòng `384–390`, gọi `drawMinimap` ở dòng `451`).

#### 1.2. Câu hỏi cô có thể hỏi (Người 1)
- **Hỏi:** *Tại sao `drawLineBresenham` không gọi hàm `putPixel` ở dòng 16 mà gọi trực tiếp `glVertex2i`?*  
  **Đáp:** `putPixel` mở/đóng `glBegin(GL_POINTS)...glEnd()` cho mỗi điểm ảnh, nên `drawLineBresenham` và `drawCircleMidpoint` đặt vòng lặp vào trong một cặp `glBegin(GL_POINTS)...glEnd()` duy nhất để giảm chi phí gọi hàm OpenGL, còn `putPixel` giữ làm hàm minh họa nguyên thủy.
- **Hỏi:** *Làm sao chứng minh Cohen-Sutherland đang thực sự chạy trên Minimap?*  
  **Đáp:** Chỉ vào dòng `192–200` trong `algo_2d.cpp`: đoạn thẳng phân làn cố ý bắt đầu ở `miniY - 10` và kết thúc ở `miniY + miniH + 10` (nằm ngoài khung radar), nhờ `cohenSutherlandClip` cắt về `[roadMinY, roadMaxY]` nên vạch kẻ không bị tràn ra ngoài khung khi bấm **`M`** bật Minimap.

---

### NGƯỜI 2: MÔ HÌNH HÓA 3D, MA TRẬN 4×4 & CPU MATRIX STACK

#### 2.1. Các thuật toán cần nắm và vị trí trong code
1. **Tính Vector Pháp tuyến & Quy ước đỉnh ngược chiều kim đồng hồ (CCW)**
   - **Vị trí:** `Vector4` (`algo_3d_geometry.h`, dòng `35`), `dotProduct`, `crossProduct`, `normalize`, `calcNormal` tại `algo_3d_geometry.cpp`; các khối nguyên thủy nộp trực tiếp qua CPU pipeline `renderTriangleCPU`/`renderQuadCPU`: `drawCuboid` (dòng `253`), `drawPyramid` (dòng `300`), `drawCylinder` (dòng `352`), `drawCone` (dòng `380`).
   - **Nguyên lý cốt lõi:**
     - Công thức pháp tuyến: $\vec{N} = \text{normalize}((v_1 - v_0) \times (v_2 - v_0))$.
     - Quy ước đỉnh **CCW** khi nhìn từ bên ngoài (đã chuẩn hóa đúng cả mặt bên và 2 nắp của `drawCylinder`/`drawCone`) giúp pháp tuyến hướng ra ngoài khối để `isFrontFacingCPU` và chiếu sáng Phong trên CPU tính chính xác.
2. **Thư viện Ma trận 4×4 & CPU Matrix Stack (bỏ hẳn `glPushMatrix`/`glPopMatrix` 3D)**
   - **Cài đặt `Matrix4x4` (column-major):** Khai báo tại `algo_3d_geometry.h` (dòng `49–86`):
     - `identity()`, `operator*`, `transformPoint()`, `transformVec4()` (xuất tọa độ đồng nhất Clip Space `(x, y, z, w)`), `transformDirection()` (nhân 3×3 cho vector pháp tuyến).
     - Ma trận Affine 3D: `matTranslate`, `matScale`, `matRotateX`, `matRotateY`, `matRotateZ`.
     - Ma trận Camera & Phép chiếu: `matLookAt`, `matPerspective`, `matOrtho2D`.
     - Ngăn xếp ma trận tự quản lý trên CPU (`algo_3d_geometry.cpp`, dòng `198–233`): `pushModelMatrix()`, `popModelMatrix()`, `loadModelMatrix()`, `multModelMatrix()`, `setViewMatrix()`, `setProjectionMatrix()`.
   - **Ứng dụng phân cấp:**
     - `drawSportsWheel` (`algo_3d_geometry.cpp`, dòng `446`): `matRotateZ(±90°) * matTranslate(0, -width/2, 0)`, xoay lăn `matRotateY(rollRot)`, 5 chấu `matRotateY(s * 72°) * matTranslate(...)`.
     - `drawSuperCar` (`algo_3d_geometry.cpp`, dòng `504`): `matTranslate(x, 0, z) * matRotateZ(-rollAngle)`, kính chắn gió bán trong suốt `GL_BLEND` (dòng `548`).
     - 4 phương tiện giao thông (`drawSemiTruck` dòng `629`, `drawCityBus` dòng `710`, `drawPickupTruck` dòng `769`, `drawSedanCar` dòng `835`) và cảnh quan (`drawHouse` dòng `894`, `drawTree` dòng `915`, `drawLamppost` dòng `931`, `drawMountains` dòng `959`).
   - **Cập nhật góc quay bánh xe theo vật lý:** Trong `update()` (`main.cpp`, dòng `597`), `wheelRotationAngle += (movedDist / wheelRadius) * (180.0f / M_PI)` với `wheelRadius = 0.36f`.
3. **Phép chiếu phối cảnh, Camera (`matLookAt`), Đổ bóng gầm xe & Va chạm AABB**
   - **Phép chiếu phối cảnh (`reshape`):** `main.cpp` (dòng `766–777`), gọi `setProjectionMatrix(matPerspective(60.0f, aspect, 0.5f, 300.0f))` và đặt ma trận OpenGL về đơn vị (pass-through).
   - **3 góc nhìn Camera (`setupCamera`):** `main.cpp` (dòng `338–360`), gọi `setViewMatrix(matLookAt(eye, center, up), eye)` cho 3 góc nhìn (phím **`C`**).
   - **Đổ bóng phẳng (`drawVehicleShadow`):** `algo_3d_geometry.cpp` (dòng `412`), vẽ 16 tam giác quạt bán trong suốt (`GL_BLEND`) tại độ cao `Y = 0.015f` (gọi `flushRenderBatch()` trước/sau để tách trạng thái blend).
   - **Phát hiện va chạm AABB (`struct AABB`):** `main.cpp` (dòng `89`, thông số từng xe tại `setupVehicleSpecs` dòng `161`), kiểm tra giao nhau đồng thời trên 3 trục $X, Y, Z$.

#### 2.2. Câu hỏi cô có thể hỏi (Người 2)
- **Hỏi:** *Bài đã bỏ các hàm ma trận của OpenGL chưa?*  
  **Đáp:** Rồi. Không chỉ bỏ `glTranslatef`/`glRotatef`/`glScalef`/`gluLookAt`/`gluPerspective`/`gluOrtho2D`, toàn bộ phép nhân Model → View → Projection cho 3D và ngăn xếp `pushModelMatrix()`/`popModelMatrix()` đều chạy bằng C++ trên CPU; OpenGL chỉ nhận tọa độ đồng nhất Clip Space 4D qua `glVertex4f` với ma trận OpenGL là đơn vị (`glLoadIdentity()`).
- **Hỏi:** *Vì sao `Matrix4x4` lưu theo chỉ số `m[col * 4 + row]` và nhân `matTranslate * matRotateZ`?*  
  **Đáp:** Để khớp chuẩn column-major của OpenGL (truyền thẳng vào `glLoadMatrixf` cho HUD 2D); khi nhân `M * T * R * p`, ma trận bên phải tác động lên điểm trước nên vật xoay quanh tâm cục bộ rồi mới tịnh tiến tới `(x, 0, z)`.
- **Hỏi:** *Khi dùng `matScale` trong `drawHouse`/`drawTree`, pháp tuyến xử lý thế nào khi đã tắt `GL_NORMALIZE`?*  
  **Đáp:** Trong `renderTriangleCPU` (`algo_shading_culling.cpp`), sau khi nhân `M.transformDirection(n)` ta gọi trực tiếp hàm `normalize(...)` tự viết trên CPU trước khi tính chiếu sáng Phong.
- **Hỏi:** *Tại sao đổ bóng gầm xe ở `Y = 0.015f` chứ không phải `Y = 0.0f`?*  
  **Đáp:** Để tránh xung đột độ sâu (**Z-fighting**) với mặt đường nhựa nằm ở `Y = 0.0f`.

---

### NGƯỜI 3: KHỬ MẶT KHUẤT, TÔ BÓNG, CHIẾU SÁNG PHONG & SƯƠNG MÙ TRÊN CPU

#### 3.1. Các thuật toán cần nắm và vị trí trong code
Toàn bộ Module 3 đã **tắt `GL_LIGHTING`, `GL_CULL_FACE`, `GL_FOG` và `glShadeModel`** của OpenGL (`applyRenderMode`, `algo_shading_culling.cpp`, dòng `90–111`) để tự tính toán bằng C++:

1. **Khử mặt sau (`isFrontFacingCPU`) & 4 chế độ hiển thị (`renderTriangleCPU`, `renderQuadCPU`)**
   - **Vị trí:** `isFrontFacingCPU` (`algo_shading_culling.cpp`, dòng `198`), `renderTriangleCPU` (dòng `287`), `renderQuadCPU` (dòng `368`), `flushRenderBatch` (dòng `400`), phím toggle **`1`–`4`** (`main.cpp`, dòng `654`).
   - **Công thức Back-face Culling tự tính:**
     - Pháp tuyến mặt: $\vec{N}_{\text{face}} = (w_1 - w_0) \times (w_2 - w_0)$.
     - Vector hướng camera: $\vec{V}_{\text{cam}} = \text{camPos} - w_0$.
     - Giữ lại mặt khi $\vec{N}_{\text{face}} \cdot \vec{V}_{\text{cam}} > 0$, ngược lại loại bỏ trước khi chiếu.
   - **Phân tích đối chiếu 4 chế độ khi demo:**
     - **Phím `1` (`MODE_WIREFRAME`):** CPU đưa 4 cạnh bao của mỗi tứ giác (`renderQuadCPU`) / 3 cạnh tam giác vào `gLineBatch` (`GL_LINES`), không cần `glPolygonMode(GL_LINE)`.
     - **Phím `2` (`MODE_BACKFACE_CULL`):** Chỉ bật `isFrontFacingCPU` trên CPU, **cố ý tắt `GL_DEPTH_TEST`** → chứng minh Back-face Culling không đủ khử khuất khi nhiều vật chồng lấp.
     - **Phím `3` (`MODE_DEPTH_FLAT`):** Bật Z-Buffer (`GL_DEPTH_TEST`) + **Flat Shading trên CPU**: tính pháp tuyến mặt `calcNormal(w0, w1, w2)`, gọi `computePhongLightingCPU` và `applyLinearFogCPU` **1 lần tại tâm tam giác** rồi gán cùng màu cho cả 3 đỉnh.
     - **Phím `4` (`MODE_GOURAUD_FULL`):** Bật Z-Buffer + `isFrontFacingCPU` + **Gouraud Shading trên CPU**: biến đổi pháp tuyến từng đỉnh `normalize(M.transformDirection(n))`, gọi `computePhongLightingCPU` và `applyLinearFogCPU` **tại từng đỉnh** để nội suy màu mượt bên trong tam giác.
2. **Mô hình chiếu sáng Phong & Đèn pha Spotlight trên CPU (`computePhongLightingCPU`)**
   - **Vị trí:** `setupLighting` (`algo_shading_culling.cpp`, dòng `117`), `applyMaterial` (dòng `171`), `applyEmissiveMaterial` (dòng `183`), `computePhongLightingCPU` (dòng `207`), phím **`N`** (`main.cpp`, dòng `670`).
   - **Công thức tự tính:**
     - Ánh sáng môi trường toàn cục (`0.20 * mat.rgb`) + phát xạ (`mat.emit`) + nguồn sáng định hướng (Mặt trời/Trăng).
     - Khuếch tán Lambert: $\max(\vec{N} \cdot \vec{L}, 0)$.
     - Phản xạ gương Phong: $\vec{R} = \text{normalize}(2(\vec{N} \cdot \vec{L})\vec{N} - \vec{L})$, độ bóng $\max(\vec{R} \cdot \vec{V}, 0)^{\text{shininess}}$.
     - Ban đêm bật **Spotlight** hình nón: kiểm tra $\cos\theta = (-\vec{L}_s) \cdot \vec{d}_{\text{spot}} \ge \cos(42^\circ)$, hệ số tập trung $\cos^{12}\theta$ và suy giảm khoảng cách $\frac{1}{1 + 0.015d + 0.0006d^2}$.
   - **Kỹ thuật chia lưới mặt đường (`Subdivided Road Grid`):** `drawRoadAndEnvironment` (`algo_3d_geometry.cpp`, dòng `982`, lưới tại dòng `1012`), chia mặt nhựa đường thành các ô `nx = 12, dz = 1.8f` bằng `renderQuadCPU` để Gouraud CPU tạo vệt sáng Spotlight mịn trên mặt đường.
3. **Sương mù chiều sâu tuyến tính trên CPU (`applyLinearFogCPU`)**
   - **Vị trí:** `setupFog` (`algo_shading_culling.cpp`, dòng `157`), `applyLinearFogCPU` (dòng `276`).
   - **Công thức:** $f = \text{clamp}\left(\frac{z_{\text{end}} - z_{\text{eye}}}{z_{\text{end}} - z_{\text{start}}}, 0, 1\right)$ với `z_start = 35.0f`, `z_end = 160.0f`, hòa trộn $C = f \cdot C_{\text{obj}} + (1 - f) \cdot C_{\text{fog}}$.

#### 3.2. Câu hỏi cô có thể hỏi (Người 3)
- **Hỏi:** *OpenGL còn làm gì sau khi bạn chuyển hết thuật toán sang CPU?*  
  **Đáp:** OpenGL chỉ đóng vai trò **Rasterizer**: nhận mảng đỉnh 4D Clip Space kèm màu RGBA đã tính sẵn từ `flushRenderBatch()` (`glVertex4f`/`glColor4f`), thực hiện phép cắt frustum/chia phối cảnh, tô pixel tam giác có nội suy màu Gouraud, so sánh Z-Buffer (`GL_DEPTH_TEST`) và hòa trộn alpha (`GL_BLEND`).
- **Hỏi:** *Tại sao mặt đường phải chia lưới `nx = 12, dz = 1.8f`?*  
  **Đáp:** Vì Gouraud CPU tính chiếu sáng Spotlight tại **các đỉnh** rồi mới nội suy. Nếu mặt đường chỉ là 1 tứ giác lớn với 4 đỉnh ở rất xa đầu xe thì đèn pha sẽ không tạo được vệt sáng loang tròn trên mặt đường. *(Demo ngay bằng phím `N` rồi đổi `1` → `3` → `4`.)*
- **Hỏi:** *Flat Shading và Gouraud Shading khác nhau chỗ nào trong code?*  
  **Đáp:** Trong `renderTriangleCPU` (`algo_shading_culling.cpp`, dòng `287`): chế độ Flat gọi `computePhongLightingCPU` **1 lần** ở tâm tam giác bằng pháp tuyến mặt `calcNormal(w0, w1, w2)`; chế độ Gouraud gọi `computePhongLightingCPU` **3 lần** cho 3 đỉnh với pháp tuyến từng đỉnh riêng biệt.

---

## 3. KỊCH BẢN TRÌNH BÀY NHANH (5–7 PHÚT)

1. **Chạy chương trình:**
   ```bash
   make clean && make && ./game
   ```
2. **Người 2 trình bày trước (khoảng 2 phút):**
   - Giới thiệu cấu trúc xe/cảnh 3D, `Matrix4x4` và CPU Matrix Stack (`pushModelMatrix`/`popModelMatrix`/`multModelMatrix`).
   - Bấm **`A/D`** (nghiêng xe), **`W/S`** (tốc độ quay bánh), **`C`** (đổi 3 góc nhìn Camera), va chạm xe để minh họa hộp bao **AABB** rồi bấm **`Space`** chơi lại.
3. **Người 3 trình bày tiếp (khoảng 2 phút):**
   - Chỉ ra trong `applyRenderMode` đã tắt hết `GL_LIGHTING`/`GL_CULL_FACE`/`GL_FOG`.
   - Bấm lần lượt **`1` → `2` → `3` → `4`** để đối chiếu Wireframe (CPU lines) → Back-face Culling (`isFrontFacingCPU`, lỗi đè hình do thiếu Z-Buffer) → Z-Buffer + Flat CPU → Z-Buffer + Gouraud + Phong CPU.
   - Bấm **`N`** chuyển sang Ban đêm để demo Spotlight CPU trên mặt đường chia lưới và `applyLinearFogCPU`.
4. **Người 1 chốt phần 2D (khoảng 1.5–2 phút):**
   - Bấm **`M`** bật/tắt Minimap 2D, giải thích luồng phối hợp `matOrtho2D` + `drawLineBresenham` + `cohenSutherlandClip` + `drawCircleMidpoint`.
