/**
 * ============================================================================
 * MODULE 2: MÔ HÌNH HÓA ĐỐI TƯỢNG 3D & VECTOR PHÁP TUYẾN (ALGO_3D_GEOMETRY.CPP)
 * Dự án: 3D Endless Car Dodger (C++ & OpenGL / FreeGLUT)
 * ============================================================================
 */

#include "algo_3d_geometry.h"
#include "algo_shading_culling.h"
#include <GL/gl.h>
#include <cmath>
#include <algorithm>
#include <vector>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// ============================================================================
// 1. CÁC PHÉP TOÁN VECTOR & TÍNH TOÁN VECTOR PHÁP TUYẾN
// ============================================================================
float dotProduct(const Vector3& a, const Vector3& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vector3 crossProduct(const Vector3& a, const Vector3& b) {
    return Vector3(
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    );
}

Vector3 normalize(const Vector3& v) {
    float len = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
    if (len > 0.00001f) {
        return Vector3(v.x / len, v.y / len, v.z / len);
    }
    return Vector3(0.0f, 1.0f, 0.0f);
}

Vector3 calcNormal(const Vector3& v0, const Vector3& v1, const Vector3& v2) {
    Vector3 edge1 = v1 - v0;
    Vector3 edge2 = v2 - v0;
    return normalize(crossProduct(edge1, edge2));
}

// ============================================================================
// 1b. CÀI ĐẶT MA TRẬN BIẾN ĐỔI 4x4 TỰ CÀI ĐẶT (COLUMN-MAJOR CHO OPENGL)
// ============================================================================
Matrix4x4::Matrix4x4() {
    for (int i = 0; i < 16; ++i) {
        m[i] = 0.0f;
    }
}

Matrix4x4 Matrix4x4::identity() {
    Matrix4x4 res;
    res.at(0, 0) = 1.0f;
    res.at(1, 1) = 1.0f;
    res.at(2, 2) = 1.0f;
    res.at(3, 3) = 1.0f;
    return res;
}

Matrix4x4 Matrix4x4::operator*(const Matrix4x4& rhs) const {
    Matrix4x4 res;
    for (int row = 0; row < 4; ++row) {
        for (int col = 0; col < 4; ++col) {
            float sum = 0.0f;
            for (int k = 0; k < 4; ++k) {
                sum += at(row, k) * rhs.at(k, col);
            }
            res.at(row, col) = sum;
        }
    }
    return res;
}

Vector3 Matrix4x4::transformPoint(const Vector3& p) const {
    Vector4 v = transformVec4(p);
    if (std::fabs(v.w) > 1e-6f) {
        return Vector3(v.x / v.w, v.y / v.w, v.z / v.w);
    }
    return Vector3(v.x, v.y, v.z);
}

Vector4 Matrix4x4::transformVec4(const Vector3& p) const {
    return Vector4(
        at(0, 0) * p.x + at(0, 1) * p.y + at(0, 2) * p.z + at(0, 3),
        at(1, 0) * p.x + at(1, 1) * p.y + at(1, 2) * p.z + at(1, 3),
        at(2, 0) * p.x + at(2, 1) * p.y + at(2, 2) * p.z + at(2, 3),
        at(3, 0) * p.x + at(3, 1) * p.y + at(3, 2) * p.z + at(3, 3)
    );
}

Vector3 Matrix4x4::transformDirection(const Vector3& d) const {
    return Vector3(
        at(0, 0) * d.x + at(0, 1) * d.y + at(0, 2) * d.z,
        at(1, 0) * d.x + at(1, 1) * d.y + at(1, 2) * d.z,
        at(2, 0) * d.x + at(2, 1) * d.y + at(2, 2) * d.z
    );
}

Matrix4x4 matTranslate(float tx, float ty, float tz) {
    Matrix4x4 res = Matrix4x4::identity();
    res.at(0, 3) = tx;
    res.at(1, 3) = ty;
    res.at(2, 3) = tz;
    return res;
}

Matrix4x4 matScale(float sx, float sy, float sz) {
    Matrix4x4 res = Matrix4x4::identity();
    res.at(0, 0) = sx;
    res.at(1, 1) = sy;
    res.at(2, 2) = sz;
    return res;
}

Matrix4x4 matRotateX(float angleDeg) {
    float rad = angleDeg * (float)M_PI / 180.0f;
    float c = std::cos(rad);
    float s = std::sin(rad);
    Matrix4x4 res = Matrix4x4::identity();
    res.at(1, 1) = c;
    res.at(1, 2) = -s;
    res.at(2, 1) = s;
    res.at(2, 2) = c;
    return res;
}

Matrix4x4 matRotateY(float angleDeg) {
    float rad = angleDeg * (float)M_PI / 180.0f;
    float c = std::cos(rad);
    float s = std::sin(rad);
    Matrix4x4 res = Matrix4x4::identity();
    res.at(0, 0) = c;
    res.at(0, 2) = s;
    res.at(2, 0) = -s;
    res.at(2, 2) = c;
    return res;
}

Matrix4x4 matRotateZ(float angleDeg) {
    float rad = angleDeg * (float)M_PI / 180.0f;
    float c = std::cos(rad);
    float s = std::sin(rad);
    Matrix4x4 res = Matrix4x4::identity();
    res.at(0, 0) = c;
    res.at(0, 1) = -s;
    res.at(1, 0) = s;
    res.at(1, 1) = c;
    return res;
}

Matrix4x4 matLookAt(const Vector3& eye, const Vector3& center, const Vector3& up) {
    Vector3 f = normalize(center - eye);
    Vector3 s = normalize(crossProduct(f, normalize(up)));
    Vector3 u = crossProduct(s, f);

    Matrix4x4 res = Matrix4x4::identity();
    res.at(0, 0) = s.x;  res.at(0, 1) = s.y;  res.at(0, 2) = s.z;  res.at(0, 3) = -dotProduct(s, eye);
    res.at(1, 0) = u.x;  res.at(1, 1) = u.y;  res.at(1, 2) = u.z;  res.at(1, 3) = -dotProduct(u, eye);
    res.at(2, 0) = -f.x; res.at(2, 1) = -f.y; res.at(2, 2) = -f.z; res.at(2, 3) = dotProduct(f, eye);
    return res;
}

Matrix4x4 matPerspective(float fovyDeg, float aspect, float zNear, float zFar) {
    float f = 1.0f / std::tan((fovyDeg * (float)M_PI / 180.0f) * 0.5f);
    Matrix4x4 res;
    res.at(0, 0) = f / aspect;
    res.at(1, 1) = f;
    res.at(2, 2) = (zFar + zNear) / (zNear - zFar);
    res.at(2, 3) = (2.0f * zFar * zNear) / (zNear - zFar);
    res.at(3, 2) = -1.0f;
    return res;
}

Matrix4x4 matOrtho2D(float left, float right, float bottom, float top) {
    Matrix4x4 res = Matrix4x4::identity();
    res.at(0, 0) = 2.0f / (right - left);
    res.at(1, 1) = 2.0f / (top - bottom);
    res.at(2, 2) = -1.0f;
    res.at(0, 3) = -(right + left) / (right - left);
    res.at(1, 3) = -(top + bottom) / (top - bottom);
    return res;
}

// ============================================================================
// 1c. NGĂN XẾP MA TRẬN MODEL / VIEW / PROJECTION TỰ QUẢN LÝ TRÊN CPU
// ============================================================================
static std::vector<Matrix4x4> gModelStack(1, Matrix4x4::identity());
static Matrix4x4 gViewMatrix = Matrix4x4::identity();
static Vector3 gCameraPos(0.0f, 4.2f, 7.5f);
static Matrix4x4 gProjMatrix = Matrix4x4::identity();

void pushModelMatrix() {
    gModelStack.push_back(gModelStack.back());
}

void popModelMatrix() {
    if (gModelStack.size() > 1) {
        gModelStack.pop_back();
    }
}

void loadModelMatrix(const Matrix4x4& mat) {
    gModelStack.back() = mat;
}

void multModelMatrix(const Matrix4x4& mat) {
    gModelStack.back() = gModelStack.back() * mat;
}

const Matrix4x4& getModelMatrix() {
    return gModelStack.back();
}

void setViewMatrix(const Matrix4x4& view, const Vector3& cameraPos) {
    gViewMatrix = view;
    gCameraPos = cameraPos;
}

const Matrix4x4& getViewMatrix() {
    return gViewMatrix;
}

const Vector3& getCameraPos() {
    return gCameraPos;
}

void setProjectionMatrix(const Matrix4x4& proj) {
    gProjMatrix = proj;
}

const Matrix4x4& getProjectionMatrix() {
    return gProjMatrix;
}

void loadMatrixGL(const Matrix4x4& mat) {
    glLoadMatrixf(mat.m);
}

void multMatrixGL(const Matrix4x4& mat) {
    glMultMatrixf(mat.m);
}

// ============================================================================
// 2. CÁC HÀM DỰNG HÌNH KHỐI 3D NGUYÊN THỦY (PRIMITIVES)
// [QUY ƯỚC ĐỈNH NGƯỢC CHIỀU KIM ĐỒNG HỒ - CCW, XỬ LÝ HOÀN TOÀN TRÊN CPU]
// ============================================================================
void drawCuboid(float width, float height, float length) {
    float w2 = width * 0.5f;
    float l2 = length * 0.5f;

    // 1. Mặt Trước (+Z)
    Vector3 nF(0.0f, 0.0f, 1.0f);
    renderQuadCPU(Vector3(-w2, 0.0f, l2), nF,
                  Vector3( w2, 0.0f, l2), nF,
                  Vector3( w2, height, l2), nF,
                  Vector3(-w2, height, l2), nF);

    // 2. Mặt Sau (-Z)
    Vector3 nB(0.0f, 0.0f, -1.0f);
    renderQuadCPU(Vector3( w2, 0.0f, -l2), nB,
                  Vector3(-w2, 0.0f, -l2), nB,
                  Vector3(-w2, height, -l2), nB,
                  Vector3( w2, height, -l2), nB);

    // 3. Mặt Trên (+Y)
    Vector3 nT(0.0f, 1.0f, 0.0f);
    renderQuadCPU(Vector3(-w2, height,  l2), nT,
                  Vector3( w2, height,  l2), nT,
                  Vector3( w2, height, -l2), nT,
                  Vector3(-w2, height, -l2), nT);

    // 4. Mặt Dưới (-Y)
    Vector3 nD(0.0f, -1.0f, 0.0f);
    renderQuadCPU(Vector3(-w2, 0.0f, -l2), nD,
                  Vector3( w2, 0.0f, -l2), nD,
                  Vector3( w2, 0.0f,  l2), nD,
                  Vector3(-w2, 0.0f,  l2), nD);

    // 5. Mặt Phải (+X)
    Vector3 nR(1.0f, 0.0f, 0.0f);
    renderQuadCPU(Vector3(w2, 0.0f,  l2), nR,
                  Vector3(w2, 0.0f, -l2), nR,
                  Vector3(w2, height, -l2), nR,
                  Vector3(w2, height,  l2), nR);

    // 6. Mặt Trái (-X)
    Vector3 nL(-1.0f, 0.0f, 0.0f);
    renderQuadCPU(Vector3(-w2, 0.0f, -l2), nL,
                  Vector3(-w2, 0.0f,  l2), nL,
                  Vector3(-w2, height,  l2), nL,
                  Vector3(-w2, height, -l2), nL);
}

void drawPyramid(float baseW, float baseL, float height) {
    float w2 = baseW * 0.5f;
    float l2 = baseL * 0.5f;
    Vector3 apex(0.0f, height, 0.0f);

    Vector3 vA(-w2, 0.0f,  l2);
    Vector3 vB( w2, 0.0f,  l2);
    Vector3 vC( w2, 0.0f, -l2);
    Vector3 vD(-w2, 0.0f, -l2);

    Vector3 nFront = calcNormal(vA, vB, apex);
    renderTriangleCPU(vA, nFront, vB, nFront, apex, nFront);

    Vector3 nRight = calcNormal(vB, vC, apex);
    renderTriangleCPU(vB, nRight, vC, nRight, apex, nRight);

    Vector3 nBack = calcNormal(vC, vD, apex);
    renderTriangleCPU(vC, nBack, vD, nBack, apex, nBack);

    Vector3 nLeft = calcNormal(vD, vA, apex);
    renderTriangleCPU(vD, nLeft, vA, nLeft, apex, nLeft);

    Vector3 nDown(0.0f, -1.0f, 0.0f);
    renderQuadCPU(vA, nDown, vD, nDown, vC, nDown, vB, nDown);
}

void drawFrustum(float bW, float bL, float tW, float tL, float height) {
    float bw2 = bW * 0.5f, bl2 = bL * 0.5f;
    float tw2 = tW * 0.5f, tl2 = tL * 0.5f;

    Vector3 b1(-bw2, 0.0f,  bl2), b2( bw2, 0.0f,  bl2), b3( bw2, 0.0f, -bl2), b4(-bw2, 0.0f, -bl2);
    Vector3 t1(-tw2, height, tl2), t2( tw2, height, tl2), t3( tw2, height, -tl2), t4(-tw2, height, -tl2);

    Vector3 nF = calcNormal(b1, b2, t2);
    renderQuadCPU(b1, nF, b2, nF, t2, nF, t1, nF);

    Vector3 nR = calcNormal(b2, b3, t3);
    renderQuadCPU(b2, nR, b3, nR, t3, nR, t2, nR);

    Vector3 nB = calcNormal(b3, b4, t4);
    renderQuadCPU(b3, nB, b4, nB, t4, nB, t3, nB);

    Vector3 nL = calcNormal(b4, b1, t1);
    renderQuadCPU(b4, nL, b1, nL, t1, nL, t4, nL);

    Vector3 nUp(0.0f, 1.0f, 0.0f);
    renderQuadCPU(t1, nUp, t2, nUp, t3, nUp, t4, nUp);

    Vector3 nDown(0.0f, -1.0f, 0.0f);
    renderQuadCPU(b1, nDown, b4, nDown, b3, nDown, b2, nDown);
}

void drawCylinder(float radius, float height, int slices) {
    float angleStep = 2.0f * (float)M_PI / (float)slices;
    Vector3 centerTop(0.0f, height, 0.0f);
    Vector3 centerBot(0.0f, 0.0f, 0.0f);
    Vector3 nUp(0.0f, 1.0f, 0.0f);
    Vector3 nDown(0.0f, -1.0f, 0.0f);

    for (int i = 0; i < slices; ++i) {
        float a1 = i * angleStep;
        float a2 = (i + 1) * angleStep;

        Vector3 n1(std::cos(a1), 0.0f, std::sin(a1));
        Vector3 n2(std::cos(a2), 0.0f, std::sin(a2));

        Vector3 p1b(radius * n1.x, 0.0f,   radius * n1.z);
        Vector3 p1t(radius * n1.x, height, radius * n1.z);
        Vector3 p2b(radius * n2.x, 0.0f,   radius * n2.z);
        Vector3 p2t(radius * n2.x, height, radius * n2.z);

        // Mặt bên hướng ra ngoài (CCW)
        renderQuadCPU(p1b, n1, p1t, n1, p2t, n2, p2b, n2);
        // Nắp trên hướng +Y (CCW)
        renderTriangleCPU(centerTop, nUp, p2t, nUp, p1t, nUp);
        // Nắp dưới hướng -Y (CCW)
        renderTriangleCPU(centerBot, nDown, p1b, nDown, p2b, nDown);
    }
}

void drawCone(float radius, float height, int slices) {
    float angleStep = 2.0f * (float)M_PI / (float)slices;
    float slopeLen = std::sqrt(radius * radius + height * height);
    float ny = radius / slopeLen;
    float nFac = height / slopeLen;

    Vector3 apex(0.0f, height, 0.0f);
    Vector3 centerBot(0.0f, 0.0f, 0.0f);
    Vector3 nDown(0.0f, -1.0f, 0.0f);

    for (int i = 0; i < slices; ++i) {
        float a1 = i * angleStep;
        float a2 = (i + 1) * angleStep;
        float aMid = (a1 + a2) * 0.5f;

        Vector3 p1b(radius * std::cos(a1), 0.0f, radius * std::sin(a1));
        Vector3 p2b(radius * std::cos(a2), 0.0f, radius * std::sin(a2));

        Vector3 n1(std::cos(a1) * nFac, ny, std::sin(a1) * nFac);
        Vector3 n2(std::cos(a2) * nFac, ny, std::sin(a2) * nFac);
        Vector3 nMid(std::cos(aMid) * nFac, ny, std::sin(aMid) * nFac);

        // Mặt nón hướng ra ngoài (CCW)
        renderTriangleCPU(p2b, n2, p1b, n1, apex, nMid);
        // Mặt đáy hướng -Y (CCW)
        renderTriangleCPU(centerBot, nDown, p1b, nDown, p2b, nDown);
    }
}

// ============================================================================
// 3. ĐỔ BÓNG GẦM XE (PLANAR SHADOW) & BÁNH XE THỂ THAO CAO CẤP
// ============================================================================
void drawVehicleShadow(float x, float z, float width, float length) {
    flushRenderBatch();
    glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    applyMaterial(0.01f, 0.01f, 0.01f, 1.0f, 0.0f, 0.44f);

    float rx = width * 0.54f;
    float rz = length * 0.52f;
    int segments = 16;

    Vector3 center(x, 0.015f, z);
    Vector3 nUp(0.0f, 1.0f, 0.0f);
    for (int i = 0; i < segments; ++i) {
        float a1 = i * 2.0f * (float)M_PI / (float)segments;
        float a2 = (i + 1) * 2.0f * (float)M_PI / (float)segments;
        Vector3 p1(x + rx * std::cos(a1), 0.015f, z + rz * std::sin(a1));
        Vector3 p2(x + rx * std::cos(a2), 0.015f, z + rz * std::sin(a2));
        renderTriangleCPU(center, nUp, p2, nUp, p1, nUp, false, false);
    }

    flushRenderBatch();
    glPopAttrib();
}

/**
 * [BÁNH XE THỂ THAO CAO CẤP - ĐỐI XỨNG HOÀN HẢO 2 BÊN]
 * Khắc phục triệt để lỗi lệch tâm:
 *  - isLeft = true: Quay +90 độ quanh Z để trục +Y hướng sang -X (hướng ra ngoài bên trái xe).
 *  - isLeft = false: Quay -90 độ quanh Z để trục +Y hướng sang +X (hướng ra ngoài bên phải xe).
 *  - Căn giữa hình trụ bánh xe đối xứng qua tâm mount (-width/2 dọc trục Y).
 *  - Cả 2 bên xe hoàn toàn cân xứng đối xứng gương, mặt mâm đúc hướng ra ngoài.
 */
void drawSportsWheel(float radius, float width, float rotationAngle, bool isLeft) {
    pushModelMatrix();

    // 1. Định hướng trục bánh xe theo trục X của thế giới & 2. Căn giữa hình trụ bánh xe
    // Nhân gộp ma trận quay quanh trục Z (±90 độ) với ma trận tịnh tiến -width/2 dọc trục Y
    Matrix4x4 wheelAlign = matRotateZ(isLeft ? 90.0f : -90.0f) * matTranslate(0.0f, -width * 0.5f, 0.0f);
    multModelMatrix(wheelAlign);

    // 3. Đĩa phanh kim loại & Cùm phanh đĩa (Brake Caliper) màu đỏ
    // Nằm ở phía trong mâm xe, không quay theo bánh xe
    applyMaterial(0.72f, 0.74f, 0.78f, 64.0f, 0.6f);
    pushModelMatrix();
    multModelMatrix(matTranslate(0.0f, 0.02f, 0.0f));
    drawCylinder(radius * 0.70f, 0.02f, 14);
    popModelMatrix();

    applyMaterial(0.95f, 0.08f, 0.08f, 32.0f);
    pushModelMatrix();
    multModelMatrix(matTranslate(radius * 0.52f, 0.01f, 0.0f));
    drawCuboid(radius * 0.35f, 0.05f, radius * 0.35f);
    popModelMatrix();

    // 4. [BIẾN ĐỔI HÌNH HỌC]: Bánh xe và mâm xoay quanh trục theo tốc độ lăn
    float rollRot = isLeft ? -rotationAngle : rotationAngle;
    multModelMatrix(matRotateY(rollRot));

    // 5. Lốp cao su thể thao đen (trải đều từ Y = 0 đến Y = width)
    applyMaterial(0.10f, 0.10f, 0.12f, 16.0f, 0.15f);
    drawCylinder(radius, width, 18);

    // 6. Mâm đúc hợp kim sáng bóng ở mặt ngoài xe (Y = width)
    applyMaterial(0.88f, 0.90f, 0.94f, 96.0f, 0.85f);
    pushModelMatrix();
    multModelMatrix(matTranslate(0.0f, width + 0.005f, 0.0f));
    drawCylinder(radius * 0.72f, 0.01f, 14);
    popModelMatrix();

    // Mâm trong (Y = -0.01f)
    pushModelMatrix();
    multModelMatrix(matTranslate(0.0f, -0.01f, 0.0f));
    drawCylinder(radius * 0.72f, 0.01f, 14);
    popModelMatrix();

    // 7. Năm chấu thể thao hình ngôi sao ở mặt ngoài xe
    applyMaterial(0.25f, 0.28f, 0.32f, 48.0f);
    for (int s = 0; s < 5; ++s) {
        pushModelMatrix();
        multModelMatrix(matRotateY(s * 72.0f) * matTranslate(0.0f, width + 0.01f, 0.0f));
        drawCuboid(radius * 1.15f, 0.01f, radius * 0.14f);
        popModelMatrix();
    }

    popModelMatrix();
}

// ============================================================================
// 4. SIÊU XE THỂ THAO CỦA NGƯỜI CHƠI (SUPERCAR)
// ============================================================================
void drawSuperCar(float x, float z, float rollAngle, float wheelAngle, bool isNight) {
    // Đổ bóng gầm xe thể thao
    drawVehicleShadow(x, z, 2.3f, 4.6f);

    pushModelMatrix();
    Matrix4x4 carTransform = matTranslate(x, 0.0f, z) * matRotateZ(-rollAngle);
    multModelMatrix(carTransform);

    // 1. Gầm và Thân xe chính: Màu đỏ thể thao Italian Racing Red rực rỡ
    applyMaterial(0.95f, 0.08f, 0.10f, 80.0f, 0.8f);
    pushModelMatrix();
    multModelMatrix(matTranslate(0.0f, 0.22f, 0.0f));
    drawCuboid(1.85f, 0.40f, 4.1f);
    popModelMatrix();

    // 2. Cản trước khí động học với Lip carbon đen bóng
    applyMaterial(0.06f, 0.06f, 0.08f, 32.0f);
    pushModelMatrix();
    multModelMatrix(matTranslate(0.0f, 0.12f, -2.15f));
    drawCuboid(1.95f, 0.12f, 0.45f);
    popModelMatrix();

    // Mũi xe vuốt thấp thể thao
    applyMaterial(0.90f, 0.06f, 0.08f, 80.0f, 0.8f);
    pushModelMatrix();
    multModelMatrix(matTranslate(0.0f, 0.22f, -1.85f));
    drawCuboid(1.72f, 0.26f, 0.85f);
    popModelMatrix();

    // Hốc gió làm mát trên nắp capo
    applyMaterial(0.12f, 0.12f, 0.14f, 48.0f);
    pushModelMatrix();
    multModelMatrix(matTranslate(0.0f, 0.38f, -1.45f));
    drawCuboid(0.85f, 0.04f, 0.55f);
    popModelMatrix();

    // 3. Cabin & Kính chắn gió buồng lái Panoramic bán trong suốt
    // Nẹp trụ A và trụ C màu đen bóng
    applyMaterial(0.12f, 0.12f, 0.15f, 96.0f, 0.9f);
    pushModelMatrix();
    multModelMatrix(matTranslate(0.0f, 0.62f, 0.15f));
    drawCuboid(1.38f, 0.48f, 2.1f);
    popModelMatrix();

    // Kính chắn gió trước vát nghiêng trong suốt (GL_BLEND)
    flushRenderBatch();
    glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    applyMaterial(0.20f, 0.50f, 0.85f, 128.0f, 0.95f, 0.52f);

    pushModelMatrix();
    multModelMatrix(matTranslate(0.0f, 0.62f, -0.95f) * matRotateX(28.0f));
    drawCuboid(1.34f, 0.46f, 0.08f);
    popModelMatrix();

    // Kính chắn gió sau vuốt thoải
    pushModelMatrix();
    multModelMatrix(matTranslate(0.0f, 0.62f, 1.25f) * matRotateX(-28.0f));
    drawCuboid(1.34f, 0.46f, 0.08f);
    popModelMatrix();
    flushRenderBatch();
    glPopAttrib();

    // 4. Gương chiếu hậu 2 bên (Side Mirrors)
    applyMaterial(0.88f, 0.05f, 0.08f, 64.0f);
    pushModelMatrix(); multModelMatrix(matTranslate(-1.02f, 0.62f, -0.65f)); drawCuboid(0.26f, 0.12f, 0.16f); popModelMatrix();
    pushModelMatrix(); multModelMatrix(matTranslate( 1.02f, 0.62f, -0.65f)); drawCuboid(0.26f, 0.12f, 0.16f); popModelMatrix();
    // Mặt kính gương phản quang
    applyMaterial(0.95f, 0.95f, 0.98f, 128.0f, 1.0f);
    pushModelMatrix(); multModelMatrix(matTranslate(-1.02f, 0.62f, -0.56f)); drawCuboid(0.24f, 0.10f, 0.02f); popModelMatrix();
    pushModelMatrix(); multModelMatrix(matTranslate( 1.02f, 0.62f, -0.56f)); drawCuboid(0.24f, 0.10f, 0.02f); popModelMatrix();

    // 5. Cánh gió thể thao GT kép phía sau (Dual Wing Spoiler)
    applyMaterial(0.08f, 0.08f, 0.10f, 48.0f);
    pushModelMatrix(); multModelMatrix(matTranslate(-0.65f, 0.62f, 1.85f)); drawCuboid(0.08f, 0.42f, 0.12f); popModelMatrix();
    pushModelMatrix(); multModelMatrix(matTranslate( 0.65f, 0.62f, 1.85f)); drawCuboid(0.08f, 0.42f, 0.12f); popModelMatrix();
    applyMaterial(0.95f, 0.08f, 0.10f, 80.0f, 0.8f);
    pushModelMatrix(); multModelMatrix(matTranslate(0.0f, 1.04f, 1.85f)); drawCuboid(2.05f, 0.08f, 0.45f); popModelMatrix();
    // Cánh lướt gió phụ bên dưới
    applyMaterial(0.08f, 0.08f, 0.10f, 32.0f);
    pushModelMatrix(); multModelMatrix(matTranslate(0.0f, 0.85f, 1.85f)); drawCuboid(1.65f, 0.05f, 0.30f); popModelMatrix();

    // 6. Cụm 4 ống xả thể thao mạ Chrome phía sau (Quad Exhausts)
    applyMaterial(0.85f, 0.88f, 0.92f, 96.0f, 0.9f);
    float exY = 0.20f, exZ = 2.06f;
    pushModelMatrix(); multModelMatrix(matTranslate(-0.62f, exY, exZ)); drawCylinder(0.07f, 0.18f, 10); popModelMatrix();
    pushModelMatrix(); multModelMatrix(matTranslate(-0.46f, exY, exZ)); drawCylinder(0.07f, 0.18f, 10); popModelMatrix();
    pushModelMatrix(); multModelMatrix(matTranslate( 0.46f, exY, exZ)); drawCylinder(0.07f, 0.18f, 10); popModelMatrix();
    pushModelMatrix(); multModelMatrix(matTranslate( 0.62f, exY, exZ)); drawCylinder(0.07f, 0.18f, 10); popModelMatrix();

    // 7. Cụm đèn pha trước công nghệ LED Daylight
    if (isNight) {
        applyEmissiveMaterial(1.0f, 0.98f, 0.75f, 1.0f);
    } else {
        applyMaterial(0.95f, 0.95f, 0.85f, 64.0f, 0.8f);
    }
    pushModelMatrix(); multModelMatrix(matTranslate(-0.68f, 0.32f, -2.06f)); drawCuboid(0.38f, 0.14f, 0.10f); popModelMatrix();
    pushModelMatrix(); multModelMatrix(matTranslate( 0.68f, 0.32f, -2.06f)); drawCuboid(0.38f, 0.14f, 0.10f); popModelMatrix();

    // Dải đèn hậu LED Neon đỏ rực suốt chiều ngang đuôi xe
    applyEmissiveMaterial(0.98f, 0.05f, 0.05f, isNight ? 1.0f : 0.45f);
    pushModelMatrix();
    multModelMatrix(matTranslate(0.0f, 0.42f, 2.06f));
    drawCuboid(1.76f, 0.12f, 0.08f);
    popModelMatrix();

    // 8. Bốn bánh xe thể thao hợp kim cao cấp
    float wR = 0.36f, wW = 0.28f, wY = 0.36f;
    pushModelMatrix(); multModelMatrix(matTranslate(-0.95f, wY, -1.25f)); drawSportsWheel(wR, wW, wheelAngle, true); popModelMatrix();
    pushModelMatrix(); multModelMatrix(matTranslate( 0.95f, wY, -1.25f)); drawSportsWheel(wR, wW, wheelAngle, false); popModelMatrix();
    pushModelMatrix(); multModelMatrix(matTranslate(-0.95f, wY,  1.25f)); drawSportsWheel(wR, wW, wheelAngle, true); popModelMatrix();
    pushModelMatrix(); multModelMatrix(matTranslate( 0.95f, wY,  1.25f)); drawSportsWheel(wR, wW, wheelAngle, false); popModelMatrix();

    popModelMatrix();
}

// ============================================================================
// 5. CÁC PHƯƠNG TIỆN GIAO THÔNG CẢN ĐƯỜNG (TRAFFIC VEHICLES)
// ============================================================================

/**
 * [PHƯƠNG TIỆN 1]: XE TẢI CONTAINER CỠ LỚN (SEMI-TRAILER TRUCK)
 * Kích thước đồ sộ: Rộng 2.3m x Cao 2.9m x Dài 8.2m
 */
void drawSemiTruck(float x, float y, float z, float r, float g, float b, float wheelAngle) {
    drawVehicleShadow(x, z, 2.6f, 8.6f);

    pushModelMatrix();
    multModelMatrix(matTranslate(x, y, z));

    // 1. Thùng Container phía sau (Màu riêng biệt hoặc xám bạc)
    applyMaterial(r, g, b, 24.0f, 0.2f);
    pushModelMatrix();
    multModelMatrix(matTranslate(0.0f, 0.45f, 0.8f));
    drawCuboid(2.25f, 2.35f, 5.6f);
    popModelMatrix();

    // Gân dập nổi của thùng Container
    applyMaterial(r * 0.85f, g * 0.85f, b * 0.85f, 32.0f);
    for (float cz = -1.6f; cz <= 3.2f; cz += 0.8f) {
        pushModelMatrix();
        multModelMatrix(matTranslate(0.0f, 0.45f, cz));
        drawCuboid(2.28f, 2.36f, 0.12f);
        popModelMatrix();
    }

    // Cửa sau Container với thanh khóa mạ kẽm
    applyMaterial(0.2f, 0.2f, 0.2f, 16.0f);
    pushModelMatrix();
    multModelMatrix(matTranslate(0.0f, 0.45f, 3.61f));
    drawCuboid(2.15f, 2.25f, 0.05f);
    popModelMatrix();

    // 2. Đầu kéo xe tải phía trước (Tractor Cab)
    applyMaterial(0.15f, 0.35f, 0.75f, 64.0f, 0.6f); // Xanh dương hoặc đỏ
    pushModelMatrix();
    multModelMatrix(matTranslate(0.0f, 0.40f, -2.8f));
    drawCuboid(2.2f, 2.0f, 2.4f);
    popModelMatrix();

    // Lưới tản nhiệt mạ Chrome khổng lồ ở đầu xe
    applyMaterial(0.85f, 0.88f, 0.92f, 96.0f, 0.9f);
    pushModelMatrix();
    multModelMatrix(matTranslate(0.0f, 0.35f, -4.01f));
    drawCuboid(1.7f, 1.1f, 0.12f);
    popModelMatrix();

    // Kính chắn gió đầu kéo
    applyMaterial(0.18f, 0.35f, 0.55f, 96.0f, 0.9f);
    pushModelMatrix();
    multModelMatrix(matTranslate(0.0f, 1.45f, -3.4f));
    drawCuboid(1.95f, 0.75f, 0.85f);
    popModelMatrix();

    // 2 Ống xả đứng mạ Chrome cao vút 2 bên đầu kéo
    applyMaterial(0.85f, 0.88f, 0.92f, 96.0f, 0.9f);
    pushModelMatrix(); multModelMatrix(matTranslate(-1.15f, 1.2f, -1.8f)); drawCylinder(0.08f, 1.9f, 10); popModelMatrix();
    pushModelMatrix(); multModelMatrix(matTranslate( 1.15f, 1.2f, -1.8f)); drawCylinder(0.08f, 1.9f, 10); popModelMatrix();

    // Đèn hậu đỏ cảnh báo xe tải
    applyEmissiveMaterial(0.95f, 0.1f, 0.1f, 0.9f);
    pushModelMatrix(); multModelMatrix(matTranslate(-0.85f, 0.6f, 3.62f)); drawCuboid(0.35f, 0.25f, 0.08f); popModelMatrix();
    pushModelMatrix(); multModelMatrix(matTranslate( 0.85f, 0.6f, 3.62f)); drawCuboid(0.35f, 0.25f, 0.08f); popModelMatrix();

    // 3. Hệ thống 8 bánh xe tải hạng nặng
    float twR = 0.42f, twW = 0.35f, twY = 0.42f;
    // Bánh đầu kéo
    pushModelMatrix(); multModelMatrix(matTranslate(-1.15f, twY, -3.2f)); drawSportsWheel(twR, twW, wheelAngle, true); popModelMatrix();
    pushModelMatrix(); multModelMatrix(matTranslate( 1.15f, twY, -3.2f)); drawSportsWheel(twR, twW, wheelAngle, false); popModelMatrix();
    // Bánh đôi trục sau đầu kéo
    pushModelMatrix(); multModelMatrix(matTranslate(-1.15f, twY, -1.8f)); drawSportsWheel(twR, twW, wheelAngle, true); popModelMatrix();
    pushModelMatrix(); multModelMatrix(matTranslate( 1.15f, twY, -1.8f)); drawSportsWheel(twR, twW, wheelAngle, false); popModelMatrix();
    // Bánh đôi trục sau Container (2 cầu đôi)
    pushModelMatrix(); multModelMatrix(matTranslate(-1.15f, twY,  2.2f)); drawSportsWheel(twR, twW, wheelAngle, true); popModelMatrix();
    pushModelMatrix(); multModelMatrix(matTranslate( 1.15f, twY,  2.2f)); drawSportsWheel(twR, twW, wheelAngle, false); popModelMatrix();
    pushModelMatrix(); multModelMatrix(matTranslate(-1.15f, twY,  3.2f)); drawSportsWheel(twR, twW, wheelAngle, true); popModelMatrix();
    pushModelMatrix(); multModelMatrix(matTranslate( 1.15f, twY,  3.2f)); drawSportsWheel(twR, twW, wheelAngle, false); popModelMatrix();

    popModelMatrix();
}

/**
 * [PHƯƠNG TIỆN 2]: XE BUÝT THÀNH PHỐ (CITY TRANSIT BUS)
 * Kích thước: Rộng 2.2m x Cao 2.5m x Dài 6.8m
 */
void drawCityBus(float x, float y, float z, float r, float g, float b, float wheelAngle) {
    drawVehicleShadow(x, z, 2.5f, 7.2f);

    pushModelMatrix();
    multModelMatrix(matTranslate(x, y, z));

    // 1. Thân xe buýt chính
    applyMaterial(r, g, b, 48.0f, 0.5f);
    pushModelMatrix();
    multModelMatrix(matTranslate(0.0f, 0.35f, 0.0f));
    drawCuboid(2.15f, 2.05f, 6.6f);
    popModelMatrix();

    // 2. Dải cửa sổ kính hành khách chạy suốt 2 bên sườn xe
    applyMaterial(0.18f, 0.32f, 0.45f, 96.0f, 0.9f);
    pushModelMatrix();
    multModelMatrix(matTranslate(0.0f, 1.25f, 0.0f));
    drawCuboid(2.18f, 0.85f, 5.8f);
    popModelMatrix();

    // Kính chắn gió rộng phía trước
    pushModelMatrix();
    multModelMatrix(matTranslate(0.0f, 1.15f, -3.31f));
    drawCuboid(1.95f, 1.05f, 0.08f);
    popModelMatrix();

    // Bảng hiệu số tuyến xe buýt phát sáng phía trên kính lái
    applyEmissiveMaterial(0.1f, 0.9f, 0.2f, 0.85f);
    pushModelMatrix();
    multModelMatrix(matTranslate(0.0f, 2.05f, -3.31f));
    drawCuboid(1.4f, 0.25f, 0.08f);
    popModelMatrix();

    // Cửa lên xuống hành khách bên phải
    applyMaterial(0.15f, 0.15f, 0.18f, 24.0f);
    pushModelMatrix();
    multModelMatrix(matTranslate(1.09f, 0.35f, -1.8f));
    drawCuboid(0.05f, 1.75f, 0.95f);
    popModelMatrix();

    // Cụm đèn hậu xe buýt
    applyEmissiveMaterial(0.95f, 0.08f, 0.08f, 0.9f);
    pushModelMatrix(); multModelMatrix(matTranslate(-0.75f, 0.75f, 3.31f)); drawCuboid(0.3f, 0.55f, 0.08f); popModelMatrix();
    pushModelMatrix(); multModelMatrix(matTranslate( 0.75f, 0.75f, 3.31f)); drawCuboid(0.3f, 0.55f, 0.08f); popModelMatrix();

    // 3. Bốn bánh xe buýt
    float bwR = 0.38f, bwW = 0.32f, bwY = 0.38f;
    pushModelMatrix(); multModelMatrix(matTranslate(-1.10f, bwY, -2.1f)); drawSportsWheel(bwR, bwW, wheelAngle, true); popModelMatrix();
    pushModelMatrix(); multModelMatrix(matTranslate( 1.10f, bwY, -2.1f)); drawSportsWheel(bwR, bwW, wheelAngle, false); popModelMatrix();
    pushModelMatrix(); multModelMatrix(matTranslate(-1.10f, bwY,  2.0f)); drawSportsWheel(bwR, bwW, wheelAngle, true); popModelMatrix();
    pushModelMatrix(); multModelMatrix(matTranslate( 1.10f, bwY,  2.0f)); drawSportsWheel(bwR, bwW, wheelAngle, false); popModelMatrix();

    popModelMatrix();
}

/**
 * [PHƯƠNG TIỆN 3]: XE BÁN TẢI ĐỊA HÌNH (OFF-ROAD PICKUP TRUCK / SUV)
 * Kích thước: Rộng 1.9m x Cao 1.6m x Dài 4.4m
 */
void drawPickupTruck(float x, float y, float z, float r, float g, float b, float wheelAngle) {
    drawVehicleShadow(x, z, 2.2f, 4.8f);

    pushModelMatrix();
    multModelMatrix(matTranslate(x, y, z));

    // 1. Thùng xe bán tải phía sau
    applyMaterial(r, g, b, 48.0f, 0.5f);
    pushModelMatrix();
    multModelMatrix(matTranslate(0.0f, 0.40f, 0.85f));
    drawCuboid(1.85f, 0.70f, 2.1f);
    popModelMatrix();

    // Khung chống lật thể thao (Roll Bar) trên thùng xe
    applyMaterial(0.12f, 0.12f, 0.14f, 32.0f);
    pushModelMatrix(); multModelMatrix(matTranslate(-0.75f, 1.10f, 0.05f)); drawCuboid(0.1f, 0.55f, 0.1f); popModelMatrix();
    pushModelMatrix(); multModelMatrix(matTranslate( 0.75f, 1.10f, 0.05f)); drawCuboid(0.1f, 0.55f, 0.1f); popModelMatrix();
    pushModelMatrix(); multModelMatrix(matTranslate( 0.0f,  1.60f, 0.05f)); drawCuboid(1.6f, 0.08f, 0.1f); popModelMatrix();

    // 2. Cabin xe bán tải (Gầm cao)
    applyMaterial(r, g, b, 48.0f, 0.5f);
    pushModelMatrix();
    multModelMatrix(matTranslate(0.0f, 0.40f, -0.65f));
    drawCuboid(1.85f, 1.05f, 1.8f);
    popModelMatrix();

    // Kính chắn gió cabin
    applyMaterial(0.20f, 0.35f, 0.55f, 96.0f, 0.85f);
    pushModelMatrix();
    multModelMatrix(matTranslate(0.0f, 0.95f, -1.56f) * matRotateX(20.0f));
    drawCuboid(1.65f, 0.55f, 0.1f);
    popModelMatrix();

    // Nắp capo mũi xe
    applyMaterial(r, g, b, 48.0f, 0.5f);
    pushModelMatrix();
    multModelMatrix(matTranslate(0.0f, 0.40f, -1.85f));
    drawCuboid(1.80f, 0.55f, 1.0f);
    popModelMatrix();

    // Cản va bảo vệ trước (Bull Bar) địa hình
    applyMaterial(0.15f, 0.15f, 0.18f, 48.0f);
    pushModelMatrix();
    multModelMatrix(matTranslate(0.0f, 0.35f, -2.40f));
    drawCuboid(1.90f, 0.45f, 0.20f);
    popModelMatrix();

    // Đèn hậu đỏ phía sau thùng
    applyEmissiveMaterial(0.95f, 0.05f, 0.05f, 0.9f);
    pushModelMatrix(); multModelMatrix(matTranslate(-0.75f, 0.65f, 1.91f)); drawCuboid(0.25f, 0.35f, 0.06f); popModelMatrix();
    pushModelMatrix(); multModelMatrix(matTranslate( 0.75f, 0.65f, 1.91f)); drawCuboid(0.25f, 0.35f, 0.06f); popModelMatrix();

    // 3. Bánh xe địa hình gầm cao (Lốp to khỏe)
    float pwR = 0.40f, pwW = 0.32f, pwY = 0.40f;
    pushModelMatrix(); multModelMatrix(matTranslate(-0.95f, pwY, -1.35f)); drawSportsWheel(pwR, pwW, wheelAngle, true); popModelMatrix();
    pushModelMatrix(); multModelMatrix(matTranslate( 0.95f, pwY, -1.35f)); drawSportsWheel(pwR, pwW, wheelAngle, false); popModelMatrix();
    pushModelMatrix(); multModelMatrix(matTranslate(-0.95f, pwY,  1.15f)); drawSportsWheel(pwR, pwW, wheelAngle, true); popModelMatrix();
    pushModelMatrix(); multModelMatrix(matTranslate( 0.95f, pwY,  1.15f)); drawSportsWheel(pwR, pwW, wheelAngle, false); popModelMatrix();

    popModelMatrix();
}

/**
 * [PHƯƠNG TIỆN 4]: XE SEDAN / TAXI ĐÔ THỊ (CITY SEDAN / TAXI)
 * Kích thước: Rộng 1.8m x Cao 1.3m x Dài 4.0m
 */
void drawSedanCar(float x, float y, float z, float r, float g, float b, float wheelAngle) {
    drawVehicleShadow(x, z, 2.1f, 4.4f);

    pushModelMatrix();
    multModelMatrix(matTranslate(x, y, z));

    // Thân xe
    applyMaterial(r, g, b, 64.0f, 0.6f);
    pushModelMatrix();
    multModelMatrix(matTranslate(0.0f, 0.22f, 0.0f));
    drawCuboid(1.78f, 0.45f, 3.9f);
    popModelMatrix();

    // Mui cabin
    applyMaterial(r * 0.95f, g * 0.95f, b * 0.95f, 64.0f, 0.6f);
    pushModelMatrix();
    multModelMatrix(matTranslate(0.0f, 0.65f, 0.1f));
    drawCuboid(1.42f, 0.50f, 2.1f);
    popModelMatrix();

    // Kính chắn gió trước và sau
    applyMaterial(0.18f, 0.35f, 0.55f, 96.0f, 0.9f);
    pushModelMatrix();
    multModelMatrix(matTranslate(0.0f, 0.65f, -0.96f) * matRotateX(25.0f));
    drawCuboid(1.36f, 0.45f, 0.1f);
    popModelMatrix();

    pushModelMatrix();
    multModelMatrix(matTranslate(0.0f, 0.65f, 1.16f) * matRotateX(-25.0f));
    drawCuboid(1.36f, 0.45f, 0.1f);
    popModelMatrix();

    // Biển hiệu Taxi trên nóc xe (nếu xe màu vàng tươi)
    if (r > 0.8f && g > 0.7f && b < 0.3f) {
        applyEmissiveMaterial(1.0f, 0.9f, 0.1f, 0.9f);
        pushModelMatrix();
        multModelMatrix(matTranslate(0.0f, 1.18f, 0.1f));
        drawCuboid(0.6f, 0.15f, 0.25f);
        popModelMatrix();
    }

    // Đèn hậu đỏ
    applyEmissiveMaterial(0.95f, 0.08f, 0.08f, 0.85f);
    pushModelMatrix(); multModelMatrix(matTranslate(-0.62f, 0.38f, 1.96f)); drawCuboid(0.32f, 0.15f, 0.08f); popModelMatrix();
    pushModelMatrix(); multModelMatrix(matTranslate( 0.62f, 0.38f, 1.96f)); drawCuboid(0.32f, 0.15f, 0.08f); popModelMatrix();

    // Bánh xe
    float swR = 0.35f, swW = 0.26f, swY = 0.35f;
    pushModelMatrix(); multModelMatrix(matTranslate(-0.90f, swY, -1.15f)); drawSportsWheel(swR, swW, wheelAngle, true); popModelMatrix();
    pushModelMatrix(); multModelMatrix(matTranslate( 0.90f, swY, -1.15f)); drawSportsWheel(swR, swW, wheelAngle, false); popModelMatrix();
    pushModelMatrix(); multModelMatrix(matTranslate(-0.90f, swY,  1.15f)); drawSportsWheel(swR, swW, wheelAngle, true); popModelMatrix();
    pushModelMatrix(); multModelMatrix(matTranslate( 0.90f, swY,  1.15f)); drawSportsWheel(swR, swW, wheelAngle, false); popModelMatrix();

    popModelMatrix();
}

// ============================================================================
// 6. CẢNH QUAN HAI BÊN ĐƯỜNG & MẶT ĐƯỜNG CHIA LƯỚI
// ============================================================================
void drawHouse(float x, float y, float z, float scale, float r, float g, float b) {
    pushModelMatrix();
    multModelMatrix(matTranslate(x, y, z) * matScale(scale, scale, scale));

    float houseW = 5.0f, houseH = 4.2f, houseL = 6.0f;
    applyMaterial(r, g, b, 24.0f, 0.2f);
    drawCuboid(houseW, houseH, houseL);

    applyMaterial(0.35f, 0.20f, 0.10f, 16.0f);
    pushModelMatrix(); multModelMatrix(matTranslate(0.0f, 0.0f, houseL * 0.5f + 0.02f)); drawCuboid(1.2f, 2.2f, 0.05f); popModelMatrix();

    applyMaterial(0.6f, 0.8f, 0.95f, 80.0f, 0.8f);
    pushModelMatrix(); multModelMatrix(matTranslate( 1.5f, 2.2f, houseL * 0.5f + 0.02f)); drawCuboid(1.0f, 1.0f, 0.05f); popModelMatrix();
    pushModelMatrix(); multModelMatrix(matTranslate(-1.5f, 2.2f, houseL * 0.5f + 0.02f)); drawCuboid(1.0f, 1.0f, 0.05f); popModelMatrix();

    applyMaterial(0.75f, 0.22f, 0.15f, 32.0f, 0.3f);
    pushModelMatrix(); multModelMatrix(matTranslate(0.0f, houseH, 0.0f)); drawPyramid(houseW + 0.8f, houseL + 0.8f, 2.8f); popModelMatrix();

    popModelMatrix();
}

void drawTree(float x, float y, float z, float scale) {
    pushModelMatrix();
    multModelMatrix(matTranslate(x, y, z) * matScale(scale, scale, scale));

    applyMaterial(0.42f, 0.26f, 0.14f, 12.0f, 0.1f);
    drawCylinder(0.35f, 2.5f, 12);

    applyMaterial(0.12f, 0.55f, 0.18f, 24.0f, 0.2f);
    pushModelMatrix(); multModelMatrix(matTranslate(0.0f, 2.0f, 0.0f)); drawCone(1.8f, 3.0f, 14); popModelMatrix();

    applyMaterial(0.18f, 0.68f, 0.22f, 24.0f, 0.2f);
    pushModelMatrix(); multModelMatrix(matTranslate(0.0f, 3.8f, 0.0f)); drawCone(1.4f, 2.6f, 14); popModelMatrix();

    popModelMatrix();
}

void drawLamppost(float x, float y, float z, bool onLeftSide, bool isNight) {
    pushModelMatrix();
    multModelMatrix(matTranslate(x, y, z));

    applyMaterial(0.6f, 0.62f, 0.65f, 64.0f, 0.5f);
    drawCylinder(0.18f, 7.0f, 10);

    float armLen = 2.4f;
    float dir = onLeftSide ? 1.0f : -1.0f;
    pushModelMatrix(); multModelMatrix(matTranslate(dir * armLen * 0.5f, 6.8f, 0.0f)); drawCuboid(armLen, 0.16f, 0.16f); popModelMatrix();

    pushModelMatrix();
    multModelMatrix(matTranslate(dir * armLen, 6.6f, 0.0f));
    applyMaterial(0.4f, 0.4f, 0.4f, 32.0f);
    drawCuboid(0.5f, 0.2f, 0.3f);

    if (isNight) {
        applyEmissiveMaterial(1.0f, 0.95f, 0.6f, 1.0f);
    } else {
        applyMaterial(0.9f, 0.9f, 0.85f, 32.0f);
    }
    multModelMatrix(matTranslate(0.0f, -0.1f, 0.0f));
    drawCuboid(0.35f, 0.08f, 0.22f);
    popModelMatrix();

    popModelMatrix();
}

void drawMountains(float roadLength) {
    float startZ = -roadLength - 30.0f;
    float mountainData[][5] = {
        { -90.0f,  0.0f, startZ - 20.0f, 80.0f, 42.0f },
        { -45.0f,  0.0f, startZ - 40.0f, 95.0f, 52.0f },
        {   0.0f,  0.0f, startZ - 50.0f, 110.0f, 60.0f },
        {  50.0f,  0.0f, startZ - 35.0f, 90.0f, 48.0f },
        { 100.0f,  0.0f, startZ - 25.0f, 85.0f, 40.0f }
    };

    applyMaterial(0.28f, 0.35f, 0.45f, 16.0f, 0.05f);
    for (int i = 0; i < 5; ++i) {
        pushModelMatrix();
        multModelMatrix(matTranslate(mountainData[i][0], mountainData[i][1], mountainData[i][2]));
        drawPyramid(mountainData[i][3], mountainData[i][3], mountainData[i][4]);

        applyMaterial(0.90f, 0.92f, 0.98f, 32.0f, 0.2f);
        multModelMatrix(matTranslate(0.0f, mountainData[i][4] * 0.72f, 0.0f));
        drawPyramid(mountainData[i][3] * 0.32f, mountainData[i][3] * 0.32f, mountainData[i][4] * 0.28f);
        popModelMatrix();
    }
}

void drawRoadAndEnvironment(float totalDistance, float roadWidth, float roadLength) {
    // 1. Dãy núi xa chân trời
    drawMountains(roadLength);

    Vector3 nUp(0.0f, 1.0f, 0.0f);

    // 2. Dải cỏ xanh rộng lớn
    applyMaterial(0.22f, 0.65f, 0.25f, 8.0f, 0.05f);
    renderQuadCPU(Vector3(-120.0f, -0.05f,  30.0f), nUp,
                  Vector3(-roadWidth * 0.5f - 1.2f, -0.05f,  30.0f), nUp,
                  Vector3(-roadWidth * 0.5f - 1.2f, -0.05f, -roadLength), nUp,
                  Vector3(-120.0f, -0.05f, -roadLength), nUp);

    renderQuadCPU(Vector3( roadWidth * 0.5f + 1.2f, -0.05f,  30.0f), nUp,
                  Vector3( 120.0f, -0.05f,  30.0f), nUp,
                  Vector3( 120.0f, -0.05f, -roadLength), nUp,
                  Vector3( roadWidth * 0.5f + 1.2f, -0.05f, -roadLength), nUp);

    // 3. Vỉa hè / Lề đường lát đá xám
    applyMaterial(0.72f, 0.72f, 0.74f, 16.0f);
    pushModelMatrix();
    multModelMatrix(matTranslate(-roadWidth * 0.5f - 0.6f, 0.05f, -roadLength * 0.5f + 15.0f));
    drawCuboid(1.2f, 0.1f, roadLength + 40.0f);
    popModelMatrix();

    pushModelMatrix();
    multModelMatrix(matTranslate( roadWidth * 0.5f + 0.6f, 0.05f, -roadLength * 0.5f + 15.0f));
    drawCuboid(1.2f, 0.1f, roadLength + 40.0f);
    popModelMatrix();

    // 4. [CHIA LƯỚI ĐA GIÁC (SUBDIVIDED ROAD GRID)]: Mặt đường nhựa đón đèn pha Spotlight
    applyMaterial(0.18f, 0.18f, 0.20f, 24.0f, 0.15f);

    int nx = 12;
    float dx = roadWidth / (float)nx;
    float dz = 1.8f;

    for (float z = 30.0f; z > -roadLength; z -= dz) {
        float zNext = std::max(z - dz, -roadLength);
        for (int i = 0; i < nx; ++i) {
            float x1 = -roadWidth * 0.5f + i * dx;
            float x2 = x1 + dx;
            renderQuadCPU(Vector3(x1, 0.0f, z), nUp,
                          Vector3(x2, 0.0f, z), nUp,
                          Vector3(x2, 0.0f, zNext), nUp,
                          Vector3(x1, 0.0f, zNext), nUp);
        }
    }

    // 5. Vạch kẻ đường phân làn đứt đoạn
    applyMaterial(0.95f, 0.95f, 0.95f, 64.0f, 0.6f);
    float dashLength = 3.5f;
    float gapLength = 3.5f;
    float cycle = dashLength + gapLength;
    float offsetZ = std::fmod(totalDistance, cycle);

    for (float z = -roadLength; z <= 30.0f; z += cycle) {
        float curZ = z + offsetZ;
        renderQuadCPU(Vector3(-1.85f, 0.02f, curZ), nUp,
                      Vector3(-1.65f, 0.02f, curZ), nUp,
                      Vector3(-1.65f, 0.02f, curZ - dashLength), nUp,
                      Vector3(-1.85f, 0.02f, curZ - dashLength), nUp);

        renderQuadCPU(Vector3( 1.65f, 0.02f, curZ), nUp,
                      Vector3( 1.85f, 0.02f, curZ), nUp,
                      Vector3( 1.85f, 0.02f, curZ - dashLength), nUp,
                      Vector3( 1.65f, 0.02f, curZ - dashLength), nUp);
    }

    // Vạch viền vàng mép đường
    applyMaterial(0.95f, 0.80f, 0.10f, 32.0f);
    renderQuadCPU(Vector3(-roadWidth * 0.5f + 0.15f, 0.02f,  30.0f), nUp,
                  Vector3(-roadWidth * 0.5f + 0.35f, 0.02f,  30.0f), nUp,
                  Vector3(-roadWidth * 0.5f + 0.35f, 0.02f, -roadLength), nUp,
                  Vector3(-roadWidth * 0.5f + 0.15f, 0.02f, -roadLength), nUp);

    renderQuadCPU(Vector3( roadWidth * 0.5f - 0.35f, 0.02f,  30.0f), nUp,
                  Vector3( roadWidth * 0.5f - 0.15f, 0.02f,  30.0f), nUp,
                  Vector3( roadWidth * 0.5f - 0.15f, 0.02f, -roadLength), nUp,
                  Vector3( roadWidth * 0.5f - 0.35f, 0.02f, -roadLength), nUp);

    // 6. Hộ lan kim loại bảo vệ 2 bên mép đường
    applyMaterial(0.75f, 0.78f, 0.82f, 64.0f, 0.6f);
    pushModelMatrix();
    multModelMatrix(matTranslate(-roadWidth * 0.5f - 0.1f, 0.45f, -roadLength * 0.5f + 15.0f));
    drawCuboid(0.12f, 0.25f, roadLength + 30.0f);
    popModelMatrix();

    pushModelMatrix();
    multModelMatrix(matTranslate( roadWidth * 0.5f + 0.1f, 0.45f, -roadLength * 0.5f + 15.0f));
    drawCuboid(0.12f, 0.25f, roadLength + 30.0f);
    popModelMatrix();
}
