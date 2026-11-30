#ifndef OSU_OVERLAY_H
#define OSU_OVERLAY_H

#ifdef _WIN32

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <atomic>
#include <chrono>
#include <cstddef>
#include <mutex>
#include <string>
#include <vector>

#include "Config.h"

// GPU-rendered osu!-style cursor overlay. Mouse positions arrive from a
// low-level hook so the trail tracks real input instead of one frame tick.
class OsuOverlay
{
public:
    OsuOverlay();
    ~OsuOverlay();

    bool Initialize();
    void Update(float dt);
    void Render();
    void Cleanup();

    // Re-reads g_config and updates live settings. Safe to call from the render
    // thread while the mouse hook is running; texture recreation happens here.
    void ApplyConfig();

    void AddMousePoint(int screenX, int screenY);
    void SetPressed(bool pressed);
    void RequestClose();

    bool ShouldClose() const { return m_closeRequested.load(std::memory_order_relaxed); }
    bool IsActive() const { return m_window != nullptr; }

private:
    struct TrailPart
    {
        double time = 0.0;
        float x = 0.0f;
        float y = 0.0f;
    };

    struct Instance
    {
        float x;
        float y;
        float width;
        float height;
        float alpha;
    };

    using Clock = std::chrono::steady_clock;

    static double NowSeconds();

    bool CreateContext();
    bool CreateResources();
    GLuint CompileShader(GLenum type, const char* source);
    GLuint LoadTexture(const std::string& path, float* width, float* height);

    void PushPart(float x, float y, double time);
    void DrawInstances(const std::vector<Instance>& instances, GLuint texture,
                       bool additive, const float tint[4],
                       bool radialRemap = false, float innerNorm = 1.0f,
                       float coreRatio = 1.0f);

    static void FramebufferSizeCallback(GLFWwindow* window, int width, int height);

    GLFWwindow* m_window = nullptr;

    GLuint m_program = 0;
    GLuint m_vao = 0;
    GLuint m_cornerBuffer = 0;
    GLuint m_instanceBuffer = 0;
    GLuint m_trailTexture = 0;
    GLuint m_cursorTexture = 0;
    GLuint m_middleTexture = 0;

    GLint m_textureUniform = -1;
    GLint m_resolutionUniform = -1;
    GLint m_tintUniform = -1;
    GLint m_radialRemapUniform = -1;
    GLint m_innerNormUniform = -1;
    GLint m_coreRatioUniform = -1;

    int m_screenX = 0;
    int m_screenY = 0;
    int m_screenWidth = 0;
    int m_screenHeight = 0;
    int m_framebufferWidth = 1;
    int m_framebufferHeight = 1;

    float m_trailWidth = 1.0f;
    float m_trailHeight = 1.0f;
    float m_trailPixels = 1.0f;
    float m_trailPixelHeight = 1.0f;
    std::atomic<float> m_spacing{ 0.0f };
    std::atomic<float> m_trailWidthShared{ 1.0f };

    std::string m_trailPath;
    std::string m_cursorPath;
    std::string m_middlePath;

    float m_trailTint[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
    float m_cursorTint[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
    float m_middleTint[4] = { 1.0f, 1.0f, 1.0f, 1.0f };

    std::vector<TrailPart> m_parts;
    std::size_t m_partHead = 0;
    std::size_t m_partCount = 0;
    std::mutex m_partsMutex;

    bool m_hasLast = false;
    float m_lastX = 0.0f;
    float m_lastY = 0.0f;

    float m_cursorX = 0.0f;
    float m_cursorY = 0.0f;

    std::atomic<bool> m_pressed{ false };
    float m_pulse = 1.0f;

    std::vector<Instance> m_instances;
    std::atomic<bool> m_closeRequested{ false };
};

#endif // _WIN32

#endif // OSU_OVERLAY_H
