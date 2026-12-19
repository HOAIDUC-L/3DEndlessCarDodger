/**
 * ============================================================================
 * MODULE 3: KHỬ MẶT KHUẤT, TÔ BÓNG & CHIẾU SÁNG TRÊN CPU (ALGO_SHADING_CULLING.CPP)
 * Dự án: 3D Endless Car Dodger (C++ & OpenGL / FreeGLUT)
 * ============================================================================
 */

#include "algo_shading_culling.h"
#include <GL/gl.h>
#include <algorithm>
#include <cmath>
#include <vector>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// ============================================================================
// TRẠNG THÁI PIPELINE TỰ QUẢN LÝ TRÊN CPU
// ============================================================================
struct DirLightCPU {
    Vector3 dirToLight; // Hướng TỪ điểm chiếu ĐẾN nguồn sáng (đã chuẩn hóa)
    float ambR, ambG, ambB;
    float diffR, diffG, diffB;
    float specR, specG, specB;
};

struct SpotLightCPU {
    bool enabled;
    Vector3 pos;
    Vector3 dir;        // Hướng tia sáng phát ra (đã chuẩn hóa)
    float cosCutoff;    // cos(góc mở nón sáng)
    float exponent;
    float c0, c1, c2;   // Hệ số suy giảm theo khoảng cách: 1 / (c0 + c1*d + c2*d^2)
    float diffR, diffG, diffB;
    float specR, specG, specB;
};

struct ClipVertex {
    float r, g, b, a;
    float x, y, z, w;
};

static int gRenderMode = MODE_GOURAUD_FULL;
static MaterialCPU gCurrentMaterial = { 1.0f, 1.0f, 1.0f, 1.0f, 32.0f, 0.4f, 0.0f, 0.0f, 0.0f };

static DirLightCPU gDirLight = {
    normalize(Vector3(25.0f, 50.0f, 35.0f)),
    0.38f, 0.38f, 0.40f,
    0.95f, 0.92f, 0.85f,
    0.70f, 0.70f, 0.70f
};

static SpotLightCPU gSpotLight = {
    false,
    Vector3(0.0f, 0.65f, -1.9f),
    normalize(Vector3(0.0f, -0.12f, -1.0f)),
    std::cos(42.0f * (float)M_PI / 180.0f),
    12.0f,
    1.0f, 0.015f, 0.0006f,
    1.35f, 1.30f, 1.10f,
    1.0f, 1.0f, 1.0f
};

static float gFogStart = 35.0f;
static float gFogEnd = 160.0f;
static float gFogR = 0.52f;
static float gFogG = 0.78f;
static float gFogB = 0.95f;

static std::vector<ClipVertex> gTriBatch;
static std::vector<ClipVertex> gLineBatch;

static inline float clamp01(float v) {
    if (v < 0.0f) return 0.0f;
    if (v > 1.0f) return 1.0f;
    return v;
}

static inline void pushClipVertex(std::vector<ClipVertex>& batch, const ColorRGBA& col, const Vector4& clip) {
    ClipVertex v;
    v.r = col.r; v.g = col.g; v.b = col.b; v.a = col.a;
    v.x = clip.x; v.y = clip.y; v.z = clip.z; v.w = clip.w;
    batch.push_back(v);
}

// ============================================================================
// 1. THUẬT TOÁN KHỬ MẶT KHUẤT VÀ TÔ BÓNG (4 CHẾ ĐỘ DEMO - TÍNH TRÊN CPU)
// ============================================================================
void applyRenderMode(int mode) {
    gRenderMode = mode;

    // Tắt hoàn toàn các thuật toán cố định của OpenGL để chạy bằng thuật toán CPU
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glDisable(GL_CULL_FACE);
    glDisable(GL_LIGHTING);
    glDisable(GL_FOG);

    switch (mode) {
        case MODE_WIREFRAME:
        case MODE_BACKFACE_CULL:
            glDisable(GL_DEPTH_TEST);
            break;

        case MODE_DEPTH_FLAT:
        case MODE_GOURAUD_FULL:
        default:
            glEnable(GL_DEPTH_TEST);
            glDepthFunc(GL_LEQUAL);
            break;
    }
}

// ============================================================================
// 2. HỆ THỐNG CHIẾU SÁNG & CHU KỲ NGÀY / ĐÊM (PHONG + SPOTLIGHT TRÊN CPU)
// ============================================================================
void setupLighting(bool isNight, float carX, float carZ) {
    if (!isNight) {
        // [BAN NGÀY]: Bầu trời xanh dịu, Ánh sáng Mặt Trời định hướng
        glClearColor(0.52f, 0.78f, 0.95f, 1.0f);

        gDirLight.dirToLight = normalize(Vector3(25.0f, 50.0f, 35.0f));
        gDirLight.ambR  = 0.38f; gDirLight.ambG  = 0.38f; gDirLight.ambB  = 0.40f;
        gDirLight.diffR = 0.95f; gDirLight.diffG = 0.92f; gDirLight.diffB = 0.85f;
        gDirLight.specR = 0.70f; gDirLight.specG = 0.70f; gDirLight.specB = 0.70f;

        gSpotLight.enabled = false;
    } else {
        // [BAN ĐÊM]: Bầu trời đêm thẫm, Ánh trăng mờ + Đèn pha Spotlight trên CPU
        glClearColor(0.04f, 0.04f, 0.09f, 1.0f);

        gDirLight.dirToLight = normalize(Vector3(20.0f, 40.0f, 20.0f));
        gDirLight.ambR  = 0.08f; gDirLight.ambG  = 0.08f; gDirLight.ambB  = 0.14f;
        gDirLight.diffR = 0.15f; gDirLight.diffG = 0.15f; gDirLight.diffB = 0.25f;
        gDirLight.specR = 0.10f; gDirLight.specG = 0.10f; gDirLight.specB = 0.15f;

        gSpotLight.enabled = true;
        gSpotLight.pos = Vector3(carX, 0.65f, carZ - 1.9f);
        gSpotLight.dir = normalize(Vector3(0.0f, -0.12f, -1.0f));
        gSpotLight.cosCutoff = std::cos(42.0f * (float)M_PI / 180.0f);
        gSpotLight.exponent = 12.0f;
        gSpotLight.c0 = 1.0f;
        gSpotLight.c1 = 0.015f;
        gSpotLight.c2 = 0.0006f;
        gSpotLight.diffR = 1.35f; gSpotLight.diffG = 1.30f; gSpotLight.diffB = 1.10f;
        gSpotLight.specR = 1.0f;  gSpotLight.specG = 1.0f;  gSpotLight.specB = 1.0f;
    }
}

// ============================================================================
// 3. THUẬT TOÁN SƯƠNG MÙ CHIỀU SÂU TUYẾN TÍNH (LINEAR DEPTH FOG TRÊN CPU)
// ============================================================================
/**
 * Phương trình hòa trộn sương mù: C = f * C_object + (1 - f) * C_fog
 * Với mô hình tuyến tính: f = clamp((z_end - z) / (z_end - z_start), 0, 1)
 */
void setupFog(bool isNight) {
    gFogStart = 35.0f;
    gFogEnd = 160.0f;

    if (!isNight) {
        gFogR = 0.52f; gFogG = 0.78f; gFogB = 0.95f;
    } else {
        gFogR = 0.04f; gFogG = 0.04f; gFogB = 0.09f;
    }
}

// ============================================================================
// 4. VẬT LIỆU PHẢN XẠ & PHÁT QUANG LƯU TRÊN CPU
// ============================================================================
void applyMaterial(float r, float g, float b, float shininess, float specVal, float alpha) {
    gCurrentMaterial.r = r;
    gCurrentMaterial.g = g;
    gCurrentMaterial.b = b;
    gCurrentMaterial.a = alpha;
    gCurrentMaterial.shininess = shininess;
    gCurrentMaterial.specVal = specVal;
    gCurrentMaterial.emitR = 0.0f;
    gCurrentMaterial.emitG = 0.0f;
    gCurrentMaterial.emitB = 0.0f;
}

void applyEmissiveMaterial(float r, float g, float b, float glow) {
    gCurrentMaterial.r = r;
    gCurrentMaterial.g = g;
    gCurrentMaterial.b = b;
    gCurrentMaterial.a = 1.0f;
    gCurrentMaterial.shininess = 10.0f;
    gCurrentMaterial.specVal = 0.2f;
    gCurrentMaterial.emitR = r * glow;
    gCurrentMaterial.emitG = g * glow;
    gCurrentMaterial.emitB = b * glow;
}

// ============================================================================
// 5. CÁC THUẬT TOÁN ĐỒ HỌA 3D TỰ CÀI ĐẶT 100% TRÊN CPU
// ============================================================================
bool isFrontFacingCPU(const Vector3& w0, const Vector3& w1, const Vector3& w2, const Vector3& camPos) {
    // Pháp tuyến mặt theo quy tắc bàn tay phải (CCW)
    Vector3 faceN = crossProduct(w1 - w0, w2 - w0);
    // Vector từ bề mặt hướng về Camera
    Vector3 toCam = camPos - w0;
    // Mặt hướng về Camera khi tích vô hướng > 0
    return dotProduct(faceN, toCam) > 0.0f;
}

ColorRGBA computePhongLightingCPU(const Vector3& worldPos, const Vector3& worldNormal,
                                  const Vector3& camPos, const MaterialCPU& mat) {
    Vector3 N = normalize(worldNormal);
    Vector3 V = normalize(camPos - worldPos);

    // Thành phần phát xạ + ánh sáng môi trường toàn cục tương đương mặc định OpenGL (0.2)
    float outR = mat.emitR + 0.20f * mat.r;
    float outG = mat.emitG + 0.20f * mat.g;
    float outB = mat.emitB + 0.20f * mat.b;

    // A. Nguồn sáng định hướng (Mặt trời ban ngày / Ánh trăng ban đêm)
    outR += gDirLight.ambR * mat.r;
    outG += gDirLight.ambG * mat.g;
    outB += gDirLight.ambB * mat.b;

    Vector3 L = gDirLight.dirToLight;
    float diff = std::max(dotProduct(N, L), 0.0f);
    if (diff > 0.0f) {
        outR += gDirLight.diffR * mat.r * diff;
        outG += gDirLight.diffG * mat.g * diff;
        outB += gDirLight.diffB * mat.b * diff;

        // Phản xạ gương Phong: R = 2(N·L)N - L
        Vector3 R = normalize(N * (2.0f * diff) - L);
        float specDot = dotProduct(R, V);
        if (specDot > 0.0f && mat.specVal > 0.0f) {
            float spec = std::pow(specDot, mat.shininess);
            outR += gDirLight.specR * mat.specVal * spec;
            outG += gDirLight.specG * mat.specVal * spec;
            outB += gDirLight.specB * mat.specVal * spec;
        }
    }

    // B. Đèn pha ô tô dạng nón Spotlight (chỉ bật ban đêm)
    if (gSpotLight.enabled) {
        Vector3 toLight = gSpotLight.pos - worldPos;
        float distSq = dotProduct(toLight, toLight);
        float dist = std::sqrt(distSq);
        if (dist > 1e-4f) {
            Vector3 Ls = toLight * (1.0f / dist);
            // Cosine góc giữa tia từ nguồn sáng tới điểm (-Ls) và trục nón sáng
            float spotCos = dotProduct(Ls * -1.0f, gSpotLight.dir);
            if (spotCos >= gSpotLight.cosCutoff) {
                float spotFactor = std::pow(spotCos, gSpotLight.exponent);
                float attenuation = 1.0f / (gSpotLight.c0 + gSpotLight.c1 * dist + gSpotLight.c2 * distSq);
                float scale = spotFactor * attenuation;

                float diffS = std::max(dotProduct(N, Ls), 0.0f);
                if (diffS > 0.0f) {
                    outR += gSpotLight.diffR * mat.r * diffS * scale;
                    outG += gSpotLight.diffG * mat.g * diffS * scale;
                    outB += gSpotLight.diffB * mat.b * diffS * scale;

                    Vector3 Rs = normalize(N * (2.0f * diffS) - Ls);
                    float specDotS = dotProduct(Rs, V);
                    if (specDotS > 0.0f && mat.specVal > 0.0f) {
                        float specS = std::pow(specDotS, mat.shininess);
                        outR += gSpotLight.specR * mat.specVal * specS * scale;
                        outG += gSpotLight.specG * mat.specVal * specS * scale;
                        outB += gSpotLight.specB * mat.specVal * specS * scale;
                    }
                }
            }
        }
    }

    return ColorRGBA(clamp01(outR), clamp01(outG), clamp01(outB), mat.a);
}

ColorRGBA applyLinearFogCPU(const ColorRGBA& col, float eyeDepth) {
    float z = std::max(0.0f, eyeDepth);
    float f = clamp01((gFogEnd - z) / (gFogEnd - gFogStart));
    return ColorRGBA(
        f * col.r + (1.0f - f) * gFogR,
        f * col.g + (1.0f - f) * gFogG,
        f * col.b + (1.0f - f) * gFogB,
        col.a
    );
}

void renderTriangleCPU(const Vector3& p0, const Vector3& n0,
                       const Vector3& p1, const Vector3& n1,
                       const Vector3& p2, const Vector3& n2,
                       bool lit, bool allowCull) {
    const Matrix4x4& M = getModelMatrix();
    const Matrix4x4& V = getViewMatrix();
    const Matrix4x4& P = getProjectionMatrix();
    const Vector3& camPos = getCameraPos();

    // 1. Biến đổi Model -> World Space trên CPU
    Vector3 w0 = M.transformPoint(p0);
    Vector3 w1 = M.transformPoint(p1);
    Vector3 w2 = M.transformPoint(p2);

    // 2. Khử mặt sau (Back-face Culling) trên CPU
    if (allowCull && (gRenderMode == MODE_BACKFACE_CULL || gRenderMode == MODE_GOURAUD_FULL)) {
        if (!isFrontFacingCPU(w0, w1, w2, camPos)) {
            return;
        }
    }

    // 3. Biến đổi World -> Eye Space -> Homogeneous Clip Space trên CPU
    Vector3 e0 = V.transformPoint(w0);
    Vector3 e1 = V.transformPoint(w1);
    Vector3 e2 = V.transformPoint(w2);

    Vector4 c0 = P.transformVec4(e0);
    Vector4 c1 = P.transformVec4(e1);
    Vector4 c2 = P.transformVec4(e2);

    // 4. Tô bóng & Sương mù trên CPU tùy theo chế độ 1 / 2 / 3 / 4
    if (gRenderMode == MODE_WIREFRAME) {
        ColorRGBA wireCol(gCurrentMaterial.r, gCurrentMaterial.g, gCurrentMaterial.b, gCurrentMaterial.a);
        pushClipVertex(gLineBatch, wireCol, c0);
        pushClipVertex(gLineBatch, wireCol, c1);
        pushClipVertex(gLineBatch, wireCol, c1);
        pushClipVertex(gLineBatch, wireCol, c2);
        pushClipVertex(gLineBatch, wireCol, c2);
        pushClipVertex(gLineBatch, wireCol, c0);
        return;
    }

    if (gRenderMode == MODE_BACKFACE_CULL || !lit) {
        ColorRGBA base(gCurrentMaterial.r, gCurrentMaterial.g, gCurrentMaterial.b, gCurrentMaterial.a);
        ColorRGBA col0 = applyLinearFogCPU(base, -e0.z);
        ColorRGBA col1 = applyLinearFogCPU(base, -e1.z);
        ColorRGBA col2 = applyLinearFogCPU(base, -e2.z);
        pushClipVertex(gTriBatch, col0, c0);
        pushClipVertex(gTriBatch, col1, c1);
        pushClipVertex(gTriBatch, col2, c2);
        return;
    }

    if (gRenderMode == MODE_DEPTH_FLAT) {
        // Flat Shading: tính chiếu sáng Phong & sương mù MỘT LẦN cho cả tam giác
        Vector3 faceN = calcNormal(w0, w1, w2);
        Vector3 wMid = (w0 + w1 + w2) * (1.0f / 3.0f);
        float eMidZ = -(e0.z + e1.z + e2.z) * (1.0f / 3.0f);
        ColorRGBA litCol = computePhongLightingCPU(wMid, faceN, camPos, gCurrentMaterial);
        ColorRGBA colFlat = applyLinearFogCPU(litCol, eMidZ);
        pushClipVertex(gTriBatch, colFlat, c0);
        pushClipVertex(gTriBatch, colFlat, c1);
        pushClipVertex(gTriBatch, colFlat, c2);
        return;
    }

    // MODE_GOURAUD_FULL: tính chiếu sáng Phong & sương mù TẠI TỪNG ĐỈNH
    // để rasterizer nội suy màu mượt bên trong tam giác (Gouraud Shading)
    Vector3 wn0 = normalize(M.transformDirection(n0));
    Vector3 wn1 = normalize(M.transformDirection(n1));
    Vector3 wn2 = normalize(M.transformDirection(n2));

    ColorRGBA col0 = applyLinearFogCPU(computePhongLightingCPU(w0, wn0, camPos, gCurrentMaterial), -e0.z);
    ColorRGBA col1 = applyLinearFogCPU(computePhongLightingCPU(w1, wn1, camPos, gCurrentMaterial), -e1.z);
    ColorRGBA col2 = applyLinearFogCPU(computePhongLightingCPU(w2, wn2, camPos, gCurrentMaterial), -e2.z);

    pushClipVertex(gTriBatch, col0, c0);
    pushClipVertex(gTriBatch, col1, c1);
    pushClipVertex(gTriBatch, col2, c2);
}

void renderQuadCPU(const Vector3& p0, const Vector3& n0,
                   const Vector3& p1, const Vector3& n1,
                   const Vector3& p2, const Vector3& n2,
                   const Vector3& p3, const Vector3& n3,
                   bool lit, bool allowCull) {
    if (gRenderMode == MODE_WIREFRAME) {
        // Vẽ 4 cạnh bao của tứ giác (không vẽ đường chéo thừa để khung dây gọn rõ)
        const Matrix4x4& M = getModelMatrix();
        const Matrix4x4& V = getViewMatrix();
        const Matrix4x4& P = getProjectionMatrix();

        Vector4 c0 = P.transformVec4(V.transformPoint(M.transformPoint(p0)));
        Vector4 c1 = P.transformVec4(V.transformPoint(M.transformPoint(p1)));
        Vector4 c2 = P.transformVec4(V.transformPoint(M.transformPoint(p2)));
        Vector4 c3 = P.transformVec4(V.transformPoint(M.transformPoint(p3)));

        ColorRGBA wireCol(gCurrentMaterial.r, gCurrentMaterial.g, gCurrentMaterial.b, gCurrentMaterial.a);
        pushClipVertex(gLineBatch, wireCol, c0);
        pushClipVertex(gLineBatch, wireCol, c1);
        pushClipVertex(gLineBatch, wireCol, c1);
        pushClipVertex(gLineBatch, wireCol, c2);
        pushClipVertex(gLineBatch, wireCol, c2);
        pushClipVertex(gLineBatch, wireCol, c3);
        pushClipVertex(gLineBatch, wireCol, c3);
        pushClipVertex(gLineBatch, wireCol, c0);
        return;
    }

    renderTriangleCPU(p0, n0, p1, n1, p2, n2, lit, allowCull);
    renderTriangleCPU(p0, n0, p2, n2, p3, n3, lit, allowCull);
}

void flushRenderBatch() {
    if (!gTriBatch.empty()) {
        glBegin(GL_TRIANGLES);
        for (size_t i = 0; i < gTriBatch.size(); ++i) {
            const ClipVertex& v = gTriBatch[i];
            glColor4f(v.r, v.g, v.b, v.a);
            glVertex4f(v.x, v.y, v.z, v.w);
        }
        glEnd();
        gTriBatch.clear();
    }

    if (!gLineBatch.empty()) {
        glBegin(GL_LINES);
        for (size_t i = 0; i < gLineBatch.size(); ++i) {
            const ClipVertex& v = gLineBatch[i];
            glColor4f(v.r, v.g, v.b, v.a);
            glVertex4f(v.x, v.y, v.z, v.w);
        }
        glEnd();
        gLineBatch.clear();
    }
}
