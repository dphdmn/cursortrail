#ifdef _WIN32

#define GLFW_EXPOSE_NATIVE_WIN32
#include "OsuOverlay.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>

#include <stb/stb_image.h>

#include "Sprite.h"

#ifdef _WIN32
#include <GLFW/glfw3native.h>
#include <windows.h>
#endif

namespace
{
const char* VERTEX_SHADER = R"(#version 330 core
layout(location = 0) in vec2 aCorner;
layout(location = 1) in vec2 aCenter;
layout(location = 2) in vec2 aSize;
layout(location = 3) in float aAlpha;

uniform vec2 uResolution;

out vec2 vUv;
out float vAlpha;

void main()
{
    vec2 pixel = aCorner * aSize + aCenter;
    vec2 ndc = vec2(pixel.x / uResolution.x * 2.0 - 1.0,
                    1.0 - pixel.y / uResolution.y * 2.0);
    gl_Position = vec4(ndc, 0.0, 1.0);
    vUv = aCorner + 0.5;
    vAlpha = aAlpha;
}
)";

const char* FRAGMENT_SHADER = R"(#version 330 core
uniform sampler2D uTexture;
uniform vec4 uTint;
uniform float uRadialRemap;
uniform float uInnerNorm;
uniform float uCoreRatio;

in vec2 vUv;
in float vAlpha;
out vec4 oColour;

void main()
{
    vec2 uv = vUv;

    // The cursor texture is remapped radially so the bright circle stays at
    // cursorSize while the faint shine ends exactly at the configured aura
    // radius. Other sprites use their uv unchanged.
    if (uRadialRemap > 0.5)
    {
        vec2 offset = uv - vec2(0.5);
        float r = length(offset) * 2.0;
        if (r > 1.0)
            discard;

        float texR;
        if (uInnerNorm >= 0.999)
        {
            texR = r * uCoreRatio;
        }
        else if (r <= uInnerNorm)
        {
            texR = (r / uInnerNorm) * uCoreRatio;
        }
        else
        {
            texR = uCoreRatio +
                   ((r - uInnerNorm) / (1.0 - uInnerNorm)) * (1.0 - uCoreRatio);
        }

        vec2 direction = r > 0.0001 ? offset / length(offset) : vec2(0.0);
        uv = direction * min(texR, 1.0) * 0.5 + vec2(0.5);
    }

    vec4 texel = texture(uTexture, uv);

    // The example rings have a 6/255 alpha halo right up to the texture
    // boundary. Remove only those near-transparent texels and keep a soft edge
    // above it, so the aura cannot show a square image boundary.
    if (texel.a < 0.025)
        discard;
    float coverage = texel.a * smoothstep(0.025, 0.12, texel.a);

    float a = coverage * vAlpha * uTint.a;
    // Premultiplied output, so both normal and additive blending are correct.
    oColour = vec4(texel.rgb * uTint.rgb * a, a);
}
)";

}

OsuOverlay::OsuOverlay()
{
    // osu! caps legacy trails at 2048 sprites; the config may raise or lower it.
    const size_t count = (std::max)(1, (std::min)(g_config.maxParticles, 16384));
    m_parts.resize(count);
    m_instances.reserve(m_parts.size() + 2);
}

OsuOverlay::~OsuOverlay()
{
    Cleanup();
}

double OsuOverlay::NowSeconds()
{
    return std::chrono::duration<double>(Clock::now().time_since_epoch()).count();
}

bool OsuOverlay::CreateContext()
{
    glfwInit();

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_DECORATED, GLFW_FALSE);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
    glfwWindowHint(GLFW_FLOATING, GLFW_TRUE);
    glfwWindowHint(GLFW_FOCUS_ON_SHOW, GLFW_FALSE);
    glfwWindowHint(GLFW_AUTO_ICONIFY, GLFW_FALSE);
    glfwWindowHint(GLFW_MOUSE_PASSTHROUGH, GLFW_TRUE);
    glfwWindowHint(GLFW_TRANSPARENT_FRAMEBUFFER, GLFW_TRUE);
    glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);

    m_window = glfwCreateWindow(m_screenWidth, m_screenHeight, "CursorTrail", nullptr, nullptr);
    if (!m_window)
    {
        std::cerr << "Failed to create OpenGL overlay window" << std::endl;
        glfwTerminate();
        return false;
    }

    glfwSetWindowPos(m_window, m_screenX, m_screenY);
    glfwSetWindowUserPointer(m_window, this);
    glfwMakeContextCurrent(m_window);
    glfwSwapInterval(0);
    glfwSetWindowAttrib(m_window, GLFW_MOUSE_PASSTHROUGH, GLFW_TRUE);

    // This GLFW build ignores the passthrough hint on Windows. WS_EX_TRANSPARENT
    // alone does not affect hit testing, but layering the window makes it apply.
    // LWA_ALPHA=255 leaves OpenGL's per-pixel alpha intact while allowing the
    // layered window to receive normal frame updates.
    HWND hwnd = glfwGetWin32Window(m_window);
    if (hwnd)
    {
        // WS_EX_TOOLWINDOW keeps the overlay out of the taskbar and Alt+Tab;
        // WS_EX_NOACTIVATE stops it from ever taking focus from the tray UI.
        const LONG_PTR exStyle = GetWindowLongPtr(hwnd, GWL_EXSTYLE);
        SetWindowLongPtr(hwnd, GWL_EXSTYLE,
                         exStyle | WS_EX_LAYERED | WS_EX_TRANSPARENT |
                         WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE);
        SetLayeredWindowAttributes(hwnd, 0, 255, LWA_ALPHA);
    }

    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress)))
    {
        std::cerr << "Failed to load OpenGL functions" << std::endl;
        return false;
    }

    glfwGetFramebufferSize(m_window, &m_framebufferWidth, &m_framebufferHeight);
    m_framebufferWidth = std::max(1, m_framebufferWidth);
    m_framebufferHeight = std::max(1, m_framebufferHeight);

    glfwSetFramebufferSizeCallback(m_window, FramebufferSizeCallback);

    glfwShowWindow(m_window);

    HWND visibleHwnd = glfwGetWin32Window(m_window);
    if (visibleHwnd)
    {
        SetWindowPos(visibleHwnd, HWND_TOPMOST, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
    }
    return true;
}

GLuint OsuOverlay::CompileShader(GLenum type, const char* source)
{
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint status = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &status);
    if (status != GL_TRUE)
    {
        char log[2048] = {};
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        std::cerr << "Shader compile error: " << log << std::endl;
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

bool OsuOverlay::CreateResources()
{
    GLuint vertex = CompileShader(GL_VERTEX_SHADER, VERTEX_SHADER);
    GLuint fragment = CompileShader(GL_FRAGMENT_SHADER, FRAGMENT_SHADER);
    if (!vertex || !fragment)
        return false;

    m_program = glCreateProgram();
    glAttachShader(m_program, vertex);
    glAttachShader(m_program, fragment);
    glLinkProgram(m_program);

    glDeleteShader(vertex);
    glDeleteShader(fragment);

    GLint status = GL_FALSE;
    glGetProgramiv(m_program, GL_LINK_STATUS, &status);
    if (status != GL_TRUE)
    {
        char log[2048] = {};
        glGetProgramInfoLog(m_program, sizeof(log), nullptr, log);
        std::cerr << "Shader link error: " << log << std::endl;
        return false;
    }

    m_textureUniform = glGetUniformLocation(m_program, "uTexture");
    m_resolutionUniform = glGetUniformLocation(m_program, "uResolution");
    m_tintUniform = glGetUniformLocation(m_program, "uTint");
    m_radialRemapUniform = glGetUniformLocation(m_program, "uRadialRemap");
    m_innerNormUniform = glGetUniformLocation(m_program, "uInnerNorm");
    m_coreRatioUniform = glGetUniformLocation(m_program, "uCoreRatio");

    static const float corners[] = {
        -0.5f, -0.5f,  0.5f, -0.5f,  0.5f,  0.5f,
        -0.5f, -0.5f,  0.5f,  0.5f, -0.5f,  0.5f,
    };

    glGenVertexArrays(1, &m_vao);
    glBindVertexArray(m_vao);

    glGenBuffers(1, &m_cornerBuffer);
    glBindBuffer(GL_ARRAY_BUFFER, m_cornerBuffer);
    glBufferData(GL_ARRAY_BUFFER, sizeof(corners), corners, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), nullptr);

    glGenBuffers(1, &m_instanceBuffer);
    glBindBuffer(GL_ARRAY_BUFFER, m_instanceBuffer);
    // Allocate once for the largest supported trail. Changing maxParticles at
    // runtime then only resizes the CPU ring buffer, never the GL buffer.
    glBufferData(GL_ARRAY_BUFFER, 16384 * 5 * sizeof(float), nullptr, GL_DYNAMIC_DRAW);

    const GLsizei stride = static_cast<GLsizei>(5 * sizeof(float));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(0));
    glVertexAttribDivisor(1, 1);

    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(2 * sizeof(float)));
    glVertexAttribDivisor(2, 1);

    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(4 * sizeof(float)));
    glVertexAttribDivisor(3, 1);

    glBindVertexArray(0);
    return true;
}

GLuint OsuOverlay::LoadTexture(const std::string& path, float* width, float* height)
{
    const std::string resolved = Sprite::ResolvePath(path);
    int w = 0;
    int h = 0;
    int channels = 0;
    unsigned char* data = stbi_load(resolved.c_str(), &w, &h, &channels, 4);

    GLuint texture = 0;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);

    if (data)
    {
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
        stbi_image_free(data);
    }
    else
    {
        const unsigned char white[] = { 255, 255, 255, 255 };
        w = 1;
        h = 1;
        std::cerr << "Failed to load texture, using white fallback: " << resolved << std::endl;
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, white);
    }

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    if (width) *width = static_cast<float>(w);
    if (height) *height = static_cast<float>(h);
    return texture;
}

bool OsuOverlay::Initialize()
{
    m_screenX = GetSystemMetrics(SM_XVIRTUALSCREEN);
    m_screenY = GetSystemMetrics(SM_YVIRTUALSCREEN);
    m_screenWidth = GetSystemMetrics(SM_CXVIRTUALSCREEN);
    m_screenHeight = GetSystemMetrics(SM_CYVIRTUALSCREEN);
    if (m_screenWidth <= 0 || m_screenHeight <= 0)
    {
        m_screenX = 0;
        m_screenY = 0;
        m_screenWidth = GetSystemMetrics(SM_CXSCREEN);
        m_screenHeight = GetSystemMetrics(SM_CYSCREEN);
    }

    if (!CreateContext() || !CreateResources())
    {
        Cleanup();
        return false;
    }

    m_trailPath = g_config.texturePath;
    m_cursorPath = g_config.cursorTexture;
    m_middlePath = g_config.middleTexture;
    m_trailTexture = LoadTexture(m_trailPath, &m_trailPixels, &m_trailPixelHeight);
    m_cursorTexture = LoadTexture(m_cursorPath, nullptr, nullptr);
    m_middleTexture = LoadTexture(m_middlePath, nullptr, nullptr);
    ApplyConfig();

    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_ONE, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);

    std::cout << "OpenGL overlay ready: " << m_screenWidth << "x" << m_screenHeight
              << " at " << m_screenX << "," << m_screenY
              << ", transparent=" << glfwGetWindowAttrib(m_window, GLFW_TRANSPARENT_FRAMEBUFFER)
              << std::endl;
    return true;
}

namespace
{
void ReadTint(const std::string& hex, float opacity, float out[4])
{
    float rgb[3] = { 1.0f, 1.0f, 1.0f };
    ParseHexColor(hex, rgb);
    out[0] = rgb[0];
    out[1] = rgb[1];
    out[2] = rgb[2];
    out[3] = (std::max)(0.0f, (std::min)(1.0f, opacity));
}
}

void OsuOverlay::ApplyConfig()
{
    if (!m_window || !m_program)
        return;

    ReadTint(g_config.trailTint, g_config.trailOpacity, m_trailTint);
    ReadTint(g_config.cursorTint, g_config.cursorOpacity, m_cursorTint);
    ReadTint(g_config.middleTint, g_config.middleOpacity, m_middleTint);

    if (m_trailPath != g_config.texturePath)
    {
        float pixelWidth = m_trailPixels;
        float pixelHeight = m_trailPixelHeight;
        const GLuint replacement = LoadTexture(g_config.texturePath, &pixelWidth, &pixelHeight);
        glDeleteTextures(1, &m_trailTexture);
        m_trailTexture = replacement;
        m_trailPath = g_config.texturePath;
        m_trailPixels = pixelWidth;
        m_trailPixelHeight = pixelHeight;
    }

    if (m_cursorPath != g_config.cursorTexture)
    {
        const GLuint replacement = LoadTexture(g_config.cursorTexture, nullptr, nullptr);
        glDeleteTextures(1, &m_cursorTexture);
        m_cursorTexture = replacement;
        m_cursorPath = g_config.cursorTexture;
    }

    if (m_middlePath != g_config.middleTexture)
    {
        const GLuint replacement = LoadTexture(g_config.middleTexture, nullptr, nullptr);
        glDeleteTextures(1, &m_middleTexture);
        m_middleTexture = replacement;
        m_middlePath = g_config.middleTexture;
    }

    // Stable uses texture pixels / 1.6 as the display width for legacy skins.
    m_trailWidth = g_config.spriteSize > 0.0f
                       ? g_config.spriteSize
                       : m_trailPixels / 1.6f;
    m_trailHeight = m_trailWidth * m_trailPixelHeight / std::max(1.0f, m_trailPixels);
    m_spacing.store(g_config.spacing, std::memory_order_relaxed);
    m_trailWidthShared.store(m_trailWidth, std::memory_order_relaxed);

    const size_t wanted = (std::max)(1, (std::min)(g_config.maxParticles, 16384));
    if (wanted != m_parts.size())
    {
        std::lock_guard<std::mutex> lock(m_partsMutex);
        m_parts.resize(wanted);
        m_partHead = 0;
        m_partCount = (std::min)(m_partCount, wanted);
        m_hasLast = false;
        m_instances.reserve(wanted + 2);
    }
}

void OsuOverlay::FramebufferSizeCallback(GLFWwindow* window, int width, int height)
{
    if (width <= 0 || height <= 0)
        return;
    OsuOverlay* self = static_cast<OsuOverlay*>(glfwGetWindowUserPointer(window));
    if (!self)
        return;
    self->m_framebufferWidth = width;
    self->m_framebufferHeight = height;
}

void OsuOverlay::PushPart(float x, float y, double time)
{
    std::lock_guard<std::mutex> lock(m_partsMutex);
    if (m_partCount < m_parts.size())
    {
        const std::size_t index = (m_partHead + m_partCount) % m_parts.size();
        m_parts[index] = { time, x, y };
        ++m_partCount;
    }
    else
    {
        m_parts[m_partHead] = { time, x, y };
        m_partHead = (m_partHead + 1) % m_parts.size();
    }
}

void OsuOverlay::AddMousePoint(int screenX, int screenY)
{
    if (!m_window)
        return;

    const float scaleX = static_cast<float>(m_framebufferWidth) / std::max(1, m_screenWidth);
    const float scaleY = static_cast<float>(m_framebufferHeight) / std::max(1, m_screenHeight);
    const float x = static_cast<float>(screenX - m_screenX) * scaleX;
    const float y = static_cast<float>(screenY - m_screenY) * scaleY;

    m_cursorX = x;
    m_cursorY = y;

    if (!m_hasLast)
    {
        m_hasLast = true;
        m_lastX = x;
        m_lastY = y;
        return;
    }

    const float dx = x - m_lastX;
    const float dy = y - m_lastY;
    const float distance = std::sqrt(dx * dx + dy * dy);
    if (distance < 0.5f)
        return;

    const float spacing = m_spacing.load(std::memory_order_relaxed);
    const float trailWidth = m_trailWidthShared.load(std::memory_order_relaxed);
    const float interval = std::max(1.0f, spacing > 0.0f
                                               ? spacing * scaleX
                                               : trailWidth / 2.5f);
    const double now = NowSeconds();

    // Spawn a part every interval walked from the last spawn point. The
    // remainder is kept for the next event, so even normal small mouse deltas
    // produce a continuous trail instead of being discarded. The trail is drawn
    // under the cursor and aura without a hotspot clip.
    float travelled = 0.0f;
    while (travelled + interval <= distance)
    {
        travelled += interval;
        const float t = travelled / distance;
        PushPart(m_lastX + dx * t, m_lastY + dy * t, now);
    }

    if (travelled > 0.0f)
    {
        const float t = travelled / distance;
        m_lastX += dx * t;
        m_lastY += dy * t;
    }
}

void OsuOverlay::SetPressed(bool pressed)
{
    m_pressed.store(pressed, std::memory_order_relaxed);
}

void OsuOverlay::RequestClose()
{
    m_closeRequested.store(true, std::memory_order_relaxed);
}

void OsuOverlay::Update(float dt)
{
    if (!m_window)
        return;

    glfwPollEvents();

    POINT point = {};
    if (GetCursorPos(&point))
    {
        const float scaleX = static_cast<float>(m_framebufferWidth) / std::max(1, m_screenWidth);
        const float scaleY = static_cast<float>(m_framebufferHeight) / std::max(1, m_screenHeight);
        m_cursorX = static_cast<float>(point.x - m_screenX) * scaleX;
        m_cursorY = static_cast<float>(point.y - m_screenY) * scaleY;
    }

    const bool pressed = m_pressed.load(std::memory_order_relaxed);
    const float target = pressed ? 1.3f : 1.0f;
    // osu! legacy uses Easing.Out over 100 ms for both expand and contract.
    const float t = (std::min)(1.0f, std::max(0.001f, dt) / 0.1f);
    const float eased = 1.0f - std::pow(1.0f - t, 3.0f);
    m_pulse += (target - m_pulse) * eased;
    if (std::abs(m_pulse - target) < 0.001f)
        m_pulse = target;
}

void OsuOverlay::DrawInstances(const std::vector<Instance>& instances, GLuint texture,
                               bool additive, const float tint[4], bool radialRemap,
                               float innerNorm, float coreRatio)
{
    if (instances.empty())
        return;

    glUniform4f(m_tintUniform, tint[0], tint[1], tint[2], tint[3]);
    glUniform1f(m_radialRemapUniform, radialRemap ? 1.0f : 0.0f);
    glUniform1f(m_innerNormUniform, innerNorm);
    glUniform1f(m_coreRatioUniform, coreRatio);
    glBindTexture(GL_TEXTURE_2D, texture);
    glBindBuffer(GL_ARRAY_BUFFER, m_instanceBuffer);
    glBufferSubData(GL_ARRAY_BUFFER, 0,
                    static_cast<GLsizeiptr>(instances.size() * sizeof(Instance)),
                    instances.data());

    if (additive)
        glBlendFunc(GL_ONE, GL_ONE);
    else
        glBlendFuncSeparate(GL_ONE, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);

    glDrawArraysInstanced(GL_TRIANGLES, 0, 6, static_cast<GLsizei>(instances.size()));
}

void OsuOverlay::Render()
{
    if (!m_window || !m_program)
        return;

    glViewport(0, 0, m_framebufferWidth, m_framebufferHeight);
    glClear(GL_COLOR_BUFFER_BIT);

    glUseProgram(m_program);
    glUniform1i(m_textureUniform, 0);
    glUniform2f(m_resolutionUniform,
                static_cast<float>(m_framebufferWidth),
                static_cast<float>(m_framebufferHeight));
    glBindVertexArray(m_vao);

    const double now = NowSeconds();
    const float scaleX = static_cast<float>(m_framebufferWidth) / std::max(1, m_screenWidth);
    const float scaleY = static_cast<float>(m_framebufferHeight) / std::max(1, m_screenHeight);
    const float width = m_trailWidth * scaleX;
    const float height = m_trailHeight * scaleY;
    const float fadeTime = std::max(0.01f, g_config.fadeTime);
    const float taper = (std::max)(0.0f, (std::min)(1.0f, g_config.trailTaper));

    if (g_config.trailEnabled)
    {
        m_instances.clear();
        {
            std::lock_guard<std::mutex> lock(m_partsMutex);
            const double cutoff = now - fadeTime;
            while (m_partCount > 0 && m_parts[m_partHead].time < cutoff)
            {
                m_partHead = (m_partHead + 1) % m_parts.size();
                --m_partCount;
            }

            for (std::size_t i = 0; i < m_partCount; ++i)
            {
                const TrailPart& part = m_parts[(m_partHead + i) % m_parts.size()];
                const float age = static_cast<float>(now - part.time);
                const float life = 1.0f - age / fadeTime;
                if (life <= 0.0f)
                    continue;
                const float alpha = std::pow(life, std::max(0.01f, g_config.fadeExponent));
                if (alpha <= 0.001f)
                    continue;

                // Optional taper: fresh parts near the cursor are slightly fatter,
                // old parts at the tail shrink. taper=0 keeps legacy uniform size.
                float partWidth = width;
                float partHeight = height;
                if (taper > 0.0f)
                {
                    float partScale = 1.0f + taper * (0.25f * life - 0.85f * (1.0f - life));
                    partScale = (std::max)(0.2f, partScale);
                    partWidth = width * partScale;
                    partHeight = height * partScale;
                }

                m_instances.push_back({ part.x, part.y, partWidth, partHeight, alpha });
            }
        }
        DrawInstances(m_instances, m_trailTexture, g_config.additiveTrail, m_trailTint);
    }

    const float coreRadius = std::max(0.5f, g_config.cursorSize * m_pulse * 0.5f);
    const float auraRadius = std::max(coreRadius, g_config.auraRadius * m_pulse);
    const float coreRatio = (std::max)(0.05f, (std::min)(1.0f, g_config.cursorCoreRatio));
    const float innerNorm = (std::min)(1.0f, coreRadius / auraRadius);

    m_instances.clear();
    m_instances.push_back({ m_cursorX, m_cursorY,
                            auraRadius * 2.0f * scaleX,
                            auraRadius * 2.0f * scaleY,
                            1.0f });
    DrawInstances(m_instances, m_cursorTexture, false, m_cursorTint,
                  true, innerNorm, coreRatio);

    if (g_config.middleEnabled)
    {
        m_instances.clear();
        m_instances.push_back({ m_cursorX, m_cursorY,
                                g_config.middleSize * scaleX,
                                g_config.middleSize * scaleY,
                                1.0f });
        DrawInstances(m_instances, m_middleTexture, false, m_middleTint);
    }

    glBindVertexArray(0);
    glfwSwapBuffers(m_window);
}

void OsuOverlay::Cleanup()
{
    if (m_window)
    {
        glfwMakeContextCurrent(m_window);
        glfwSetFramebufferSizeCallback(m_window, nullptr);
    }

    if (m_cursorTexture) glDeleteTextures(1, &m_cursorTexture);
    if (m_middleTexture) glDeleteTextures(1, &m_middleTexture);
    if (m_trailTexture) glDeleteTextures(1, &m_trailTexture);
    m_cursorTexture = 0;
    m_middleTexture = 0;
    m_trailTexture = 0;

    if (m_instanceBuffer) glDeleteBuffers(1, &m_instanceBuffer);
    if (m_cornerBuffer) glDeleteBuffers(1, &m_cornerBuffer);
    if (m_vao) glDeleteVertexArrays(1, &m_vao);
    if (m_program) glDeleteProgram(m_program);
    m_instanceBuffer = 0;
    m_cornerBuffer = 0;
    m_vao = 0;
    m_program = 0;

    if (m_window)
    {
        glfwDestroyWindow(m_window);
        m_window = nullptr;
    }
    glfwTerminate();

    m_parts.clear();
    m_instances.clear();
    m_partHead = 0;
    m_partCount = 0;
    m_hasLast = false;
    m_closeRequested.store(false, std::memory_order_relaxed);
}

#endif // _WIN32
