#pragma once

#include "rgk_fwd.hpp"
#include "vector.hpp"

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

class Context_t
{
private:
    GLFWwindow* window = nullptr;
    IVec2 window_size  = { 0, 0 };
    std::array<GLFWcursor*, CURSOR_MAX_ENUM> cursors;
    bool has_transparent_framebuffer = false;

    bool window_should_close = false;
    bool window_is_minimised = false;

    std::function<void()> update_callback;
    std::function<bool()> window_close_callback;

    Context_t* parent_context = nullptr;
    bool is_modal = false;
    std::vector<Context> child_contexts;

    Graphics graphics_module;
    // Input input_module;
    // Audio audio_module;

    // TODO: parenting
    // TODO: window control

    // TODO: window state control
    // TODO: getters for modules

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

    IVec2 getSize() const { return window_size; }
    bool getMinimised() const { return window_is_minimised; }
    bool getTransparentFramebuffer() const { return has_transparent_framebuffer; }

    void setUpdateCallback(std::function<void()> callback) { update_callback = callback; }
    void setCloseCallback(std::function<bool()> callback) { window_close_callback = callback; }

    Context spawnChild(bool modal);

    void start();
    void close() { window_should_close = true; }

    Graphics getGraphics() const { return graphics_module; }

private:
    Context_t(bool transparent_framebuffer, Context_t* parent = nullptr);

    bool doWindowEvents();
    void doUpdate();
    void doInput() {}; // TODO:
    void doAudio() {}; // TODO:
    void doGraphics();

    // TODO: move into input module
    static void keyFunction(GLFWwindow* window, int key, int scancode, int action, int mods);
    static void charFunction(GLFWwindow* window, unsigned int codepoint);
    static void mouseFunction(GLFWwindow* window, int button, int action, int mods);
    static void scrollFunction(GLFWwindow* window, double xoffset, double yoffset);
};

}; // namespace rgk