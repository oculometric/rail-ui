#pragma once

#include "rgk_fwd.hpp"

#include <chrono>
#include <string>

namespace rgk
{

enum Metric : int8_t
{
    METRIC_FRAMETIME = -1,

    METRIC_TIME_INPUT_PROCESSING,
    METRIC_TIME_AUDIO_PROCESSING,
    METRIC_TIME_GRAPHICS_PROCESSING,
    METRIC_TIME_PRIMITIVE_SORTING,
    METRIC_TIME_GEOMETRY_ASSEMBLING,
    METRIC_TIME_DRAW_BATCHING,
    METRIC_TIME_RENDERING,
    METRIC_TIME_INPUT_TO_SCREEN,

    METRIC_COUNT_INPUTS_HANDLED,
    METRIC_COUNT_AUDIOS_TICKED,
    METRIC_COUNT_PRIMITIVES_EVALUATED,
    METRIC_COUNT_DRAWCALLS_SUBMITTED,
    METRIC_COUNT_WIDGETS_UPDATED
};

class Metrics_t final
{
    friend class Context_t;
    friend class Graphics_t;
    friend class Input_t;
    friend class Audio_t;

private:
    float frame_delta;
    float frame_delta_smoothed;
    float frame_delta_history[128];
    std::chrono::high_resolution_clock::time_point last_frame_tick;
    std::chrono::high_resolution_clock::time_point time_points[8];
    float timers[8];
    size_t counters[8];

    float timer_results[8];
    size_t counter_results[8];

public:
    Metrics_t& operator=(const Metrics_t&) = delete;
    Metrics_t(const Metrics_t&)            = delete;
    ~Metrics_t()                           = default;

    float queryTimerMetric(Metric metric) const;
    size_t queryCounterMetric(Metric metric) const;

    float getSmoothedDeltaTime() const;

    std::string getSummary() const;

private:
    static Metrics create();
    Metrics_t() = default;

    void tickFrame();
    void timer(Metric metric, bool stop);
    void submitDrawTime(float duration);
    void counter(Metric metric, size_t count = 1);
};

} // namespace rgk
