/**
 * ============================================================================
 * MODULE 3: KHỬ MẶT KHUẤT, TÔ BÓNG & CHIẾU SÁNG TRÊN CPU (ALGO_SHADING_CULLING.H)
 * Dự án: 3D Endless Car Dodger (C++ & OpenGL / FreeGLUT)
 *
 * Mô tả module:
 *  - Tự cài đặt 100% trên CPU bằng C++ (không dùng GL_LIGHTING, GL_CULL_FACE,
 *    GL_FOG hay glShadeModel của OpenGL):
 *    1. Khử mặt sau Back-face Culling (tích có hướng & tích vô hướng).
 *    2. Mô hình chiếu sáng Phong + Đèn pha nón Spotlight + suy giảm khoảng cách.
 *    3. Tô bóng phẳng (Flat Shading) và Tô bóng mượt (Gouraud Shading).
 *    4. Sương mù chiều sâu tuyến tính (Linear Depth Fog).
 *    5. Chuyển đổi đỉnh Model -> View -> Projection -> Clip Space rồi xuất
 *       mảng tam giác/đoạn thẳng đã tính màu sẵn ra OpenGL Rasterizer.
 *  - OpenGL chỉ giữ vai trò vẽ tam giác (glVertex4f/glColor4f), Z-Buffer và Blend.
 * ============================================================================
 */

#ifndef ALGO_SHADING_CULLING_H
#define ALGO_SHADING_CULLING_H

#include "algo_3d_geometry.h"

// Các chế độ thuật toán hiển thị
enum RenderMode {
    MODE_WIREFRAME = 1,     // [Thuật toán 1]: Khung dây CPU, tắt khử khuất và chiếu sáng
    MODE_BACKFACE_CULL = 2, // [Thuật toán 2]: Khử mặt sau Back-face Culling trên CPU (không Z-buffer)
    MODE_DEPTH_FLAT = 3,    // [Thuật toán 3]: Z-Buffer + Tô bóng phẳng (Flat Shading) trên CPU
    MODE_GOURAUD_FULL = 4   // [Thuật toán 4]: Z-Buffer + Back-face Culling + Gouraud + Phong trên CPU
};

// Cấu trúc màu RGBA chuẩn hóa [0, 1]
struct ColorRGBA {
    float r, g, b, a;
    ColorRGBA() : r(0), g(0), b(0), a(1) {}
    ColorRGBA(float _r, float _g, float _b, float _a = 1.0f) : r(_r), g(_g), b(_b), a(_a) {}
};

// Cấu trúc vật liệu theo mô hình chiếu sáng Phong tính trên CPU
struct MaterialCPU {
    float r, g, b, a;
    float shininess;
    float specVal;
    float emitR, emitG, emitB;
};

/**
 * [THUẬT TOÁN ĐỒ HỌA]: Kích hoạt chế độ khử khuất và tô bóng theo phím bấm 1/2/3/4
 * @param mode: Giá trị từ 1 đến 4 tương ứng với RenderMode
 */
void applyRenderMode(int mode);

/**
 * [THUẬT TOÁN ĐỒ HỌA]: Cấu hình nguồn sáng định hướng (Mặt trời/Trăng) & Spotlight trên CPU
 * @param isNight: true = Ban đêm (bật đèn pha Spotlight), false = Ban ngày (Mặt trời)
 * @param carX, carZ: Tọa độ xe người chơi để định vị đèn pha ô tô
 */
void setupLighting(bool isNight, float carX, float carZ);

/**
 * [THUẬT TOÁN ĐỒ HỌA]: Cấu hình Sương mù chiều sâu tuyến tính trên CPU
 * @param isNight: Ban ngày sương mù xanh trời nhạt, Ban đêm sương mù xanh đen thẫm
 */
void setupFog(bool isNight);

/**
 * Thiết lập vật liệu phản xạ Phong lưu trên CPU (Ambient, Diffuse, Specular, Alpha)
 */
void applyMaterial(float r, float g, float b, float shininess = 32.0f, float specVal = 0.4f, float alpha = 1.0f);

/**
 * Thiết lập vật liệu tự phát quang lưu trên CPU (cho đèn xe và đèn đường ban đêm)
 */
void applyEmissiveMaterial(float r, float g, float b, float glow = 1.0f);

// ============================================================================
// CÁC HÀM THUẬT TOÁN ĐỒ HỌA 3D TỰ TÍNH 100% TRÊN CPU
// ============================================================================

// 1. Khử mặt sau (Back-face Culling) tự tính bằng tích có hướng & tích vô hướng trên CPU
bool isFrontFacingCPU(const Vector3& w0, const Vector3& w1, const Vector3& w2, const Vector3& camPos);

// 2. Chiếu sáng Phong + Đèn pha Spotlight tự tính trên CPU
ColorRGBA computePhongLightingCPU(const Vector3& worldPos, const Vector3& worldNormal,
                                  const Vector3& camPos, const MaterialCPU& mat);

// 3. Sương mù chiều sâu tuyến tính (Linear Depth Fog) tự tính trên CPU
ColorRGBA applyLinearFogCPU(const ColorRGBA& col, float eyeDepth);

// 4. Nộp tam giác / tứ giác qua CPU Pipeline (Transform -> Culling -> Shading -> Fog -> Clip Space)
void renderTriangleCPU(const Vector3& p0, const Vector3& n0,
                       const Vector3& p1, const Vector3& n1,
                       const Vector3& p2, const Vector3& n2,
                       bool lit = true, bool allowCull = true);

void renderQuadCPU(const Vector3& p0, const Vector3& n0,
                   const Vector3& p1, const Vector3& n1,
                   const Vector3& p2, const Vector3& n2,
                   const Vector3& p3, const Vector3& n3,
                   bool lit = true, bool allowCull = true);

// Xuất toàn bộ batch tam giác / đoạn thẳng đã tính màu sẵn ra OpenGL Rasterizer
void flushRenderBatch();

#endif // ALGO_SHADING_CULLING_H
