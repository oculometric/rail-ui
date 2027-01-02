#include "context.hpp"

#include "audio.hpp"
#include "graphics.hpp"
#include "input.hpp"
#include "metrics.hpp"
#include "screenplay.hpp"

#include <chrono>
#include <thread>

using namespace rail;

Context rail::initialise(bool transparent_window) { return Context_t::create(transparent_window); }

Context Context_t::create(bool transparent_framebuffer)
{
    Context context          = std::shared_ptr<Context_t>(new Context_t(transparent_framebuffer));
    context->weak_self       = context;
    context->graphics_module = Graphics_t::create(context);
    context->input_module    = Input_t::create(context);
    context->metrics_manager = Metrics_t::create();
    context->audio_module    = Audio_t::create(context);
    context->root_widget     = context->createWidget<Widget>();
    return context;
}

void Context_t::setRefreshRateLimit(float milliseconds) { refresh_rate_limit = milliseconds; }

IVec2 Context_t::getSize() const { return window_size; }

bool Context_t::isMinimised() const { return window_is_minimised; }

bool Context_t::hasTransparentFramebuffer() const { return has_transparent_framebuffer; }

bool Context_t::isClosing() const { return window_should_close; }

void Context_t::requestClose() { window_should_close = true; }

void Context_t::rejectClose() { window_should_close = false; }

void Context_t::update()
{
    if (parent_context.lock()) return;

    metrics_manager->timer(METRIC_TIME_INPUT_TO_SCREEN, false);
    doWindowEvents();
    if (!window_is_minimised) doInput();
    doWidgetUpdate();
    doAudio();
    if (!window_is_minimised) doGraphics();
    metrics_manager->timer(METRIC_TIME_INPUT_TO_SCREEN, true);
    metrics_manager->tickFrame();

    auto now              = std::chrono::high_resolution_clock::now();
    float active_duration = std::chrono::duration<float, std::milli>(now - last_frame_time).count();
    float underflow       = refresh_rate_limit - active_duration;
    if (underflow > 0.0f) std::this_thread::sleep_for(std::chrono::duration<float, std::milli>(underflow));
    last_frame_time = std::chrono::high_resolution_clock::now();
}

Graphics Context_t::getGraphics() const { return graphics_module; }

#if RAIL_VULKAN_BACKEND
APIObject Context_t::getSurface() const
{
#if RAIL_ENABLE_GRAPHICS
    return vk_surface;
#else
    return nullptr;
#endif
}
#endif

Input Context_t::getInput() const { return input_module; }

Metrics Context_t::getMetrics() const { return metrics_manager; }

Audio Context_t::getAudio() const { return audio_module; }

Context Context_t::spawnChild(bool modal)
{
    Context context          = std::shared_ptr<Context_t>(new Context_t(false, weak_self));
    context->weak_self       = context;
    context->is_modal        = modal;
    context->graphics_module = Graphics_t::create(context);
    context->input_module    = Input_t::create(context);
    context->metrics_manager = Metrics_t::create();
    context->audio_module    = Audio_t::create(context);
    context->root_widget     = context->createWidget<Widget>();

    child_contexts.push_back(context);
    return context;
}

ScreenplayLoader Context_t::createLoader() { return ScreenplayLoader_t::create(weak_self.lock()); }

Context_t::Context_t(bool transparent_framebuffer, std::weak_ptr<Context_t> parent)
{
    parent_context              = parent;
    has_transparent_framebuffer = transparent_framebuffer;

    initWindow();
    initGraphicsAPI();
}

Context_t::~Context_t()
{
    root_widget.reset();
    graphics_module.reset();
    input_module.reset();
    metrics_manager.reset();

    destroyWindow();
}
