#pragma once

#include "rgk_fwd.hpp"
#include "vector.hpp"

#include <array>
#include <functional>
#include <string>

struct GLFWwindow;
struct GLFWcursor;

namespace rgk
{

enum Cursor : uint8_t
{
    CURSOR_NORMAL,            // regular cursor
    CURSOR_RESIZE_HORIZONTAL, // horizontal resize arrows
    CURSOR_RESIZE_VERTICAL,   // vertical resize arrows
    CURSOR_RESIZE_TLBR,
    CURSOR_RESIZE_BLTR,
    CURSOR_TEXT,      // I-beam text cursor
    CURSOR_CROSSHAIR, // plus-shaped crosshair
    CURSOR_HAND,      // grabby hand
    CURSOR_BUSY,      // loading wheel or sand-timer cursor
    CURSOR_MAX_ENUM   // invalid cursor type used for iterating the enum
};

class Context_t final
{
private:
    GLFWwindow* window = nullptr;
    IVec2 window_size  = { 0, 0 };
    std::array<GLFWcursor*, CURSOR_MAX_ENUM> cursors;
    bool has_transparent_framebuffer = false;
    float refresh_rate_limit = 0.0f;

    bool window_should_close = false;
    bool window_is_minimised = false;
    bool already_running     = false;

    std::function<void()> update_callback;
    std::function<bool()> window_close_callback;

    Context_t* parent_context = nullptr;
    bool is_modal             = false;
    std::vector<Context> child_contexts;

    Graphics graphics_module;
    Input input_module;
    // Audio audio_module;
    Metrics metrics_manager;

public:
    static Context create(bool transparent_framebuffer);
    Context_t& operator=(const Context_t&) = delete;
    Context_t(const Context_t&)            = delete;
    ~Context_t();

    void setTitle(const std::string& new_title);
    void setIcon(const uint8_t* data, uint32_t width, uint32_t height);
    void setSize(IVec2 new_size);
    void setBorderless(bool borderless);
    void setResizable(bool resizable);
    void setAspectRatioLock(int width, int height);
    void clearAspectRatioLock();
    void setCursor(Cursor type);
    void setRefreshRateLimit(float milliseconds);

    IVec2 getSize() const;
    bool isMinimised() const;
    bool hasTransparentFramebuffer() const;

    void writeClipboard(const std::string& value);
    std::string readClipboard();

    void setUpdateCallback(std::function<void()> callback);
    void setCloseCallback(std::function<bool()> callback);

    Context spawnChild(bool modal);

    void start();
    void close();

    Graphics getGraphics() const;
    Input getInput() const;
    Metrics getMetrics() const;

private:
    Context_t(bool transparent_framebuffer, Context_t* parent = nullptr);

    bool doWindowEvents();
    void doInput();
    void doUpdate();
    void doAudio();
    void doGraphics();

    static void keyFunction(GLFWwindow* window, int key, int scancode, int action, int mods);
    static void charFunction(GLFWwindow* window, unsigned int codepoint);
    static void mouseFunction(GLFWwindow* window, int button, int action, int mods);
    static void scrollFunction(GLFWwindow* window, double xoffset, double yoffset);
};

} // namespace rgk
