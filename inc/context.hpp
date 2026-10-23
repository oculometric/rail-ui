#pragma once

#include "rgk_fwd.hpp"
#include "vector.hpp"

#include <functional>
#include <string>

struct GLFWwindow;

namespace rgk
{

class Context_t
{
private:
    GLFWwindow* window = nullptr;
    IVec2 window_size  = { 0, 0 };

    bool window_should_close = false;
    bool window_is_minimised = false;

    std::function<void()> update_callback;
    std::function<bool()> window_close_callback;

    Graphics graphics_module;
    // Input input_module;
    // Audio audio_module;

    // TODO: parenting
    // TODO: window control

    // TODO: window state control
    // TODO: getters for modules

public:
    static Context create();
    Context_t& operator=(const Context_t&) = delete;
    Context_t(const Context_t&)            = delete;
    ~Context_t();

    void setTitle(const std::string& new_title);
    void setSize(IVec2 new_size);
    IVec2 getSize() const { return window_size; }
    bool getMinimised() const { return window_is_minimised; }
    void setCursor(); // TODO:

    void setUpdateCallback(std::function<void()> callback) { update_callback = callback; }
    void setCloseCallback(std::function<bool()> callback) { window_close_callback = callback; }

    void start();
    void close() { window_should_close = true; }

    Graphics getGraphics() const { return graphics_module; }

private:
    Context_t();

    void doWindowEvents();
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