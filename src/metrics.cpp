#include "metrics.hpp"

#include <cstring>
#include <format>

using namespace rail;

float Metrics_t::queryTimerMetric(MType metric) const
{
#if RAIL_ENABLE_METRICS
    if (metric == METRIC_FRAMETIME) return frame_delta;
    else if (metric >= METRIC_TIME_INPUT_PROCESSING && metric <= METRIC_TIME_INPUT_TO_SCREEN)
        return timer_results[metric - METRIC_TIME_INPUT_PROCESSING];
    else
        return 0.0f;
#else
    return 0.0f;
#endif
}

size_t Metrics_t::queryCounterMetric(MType metric) const
{
#if RAIL_ENABLE_METRICS
    if (metric >= METRIC_COUNT_INPUTS_HANDLED && metric <= METRIC_COUNT_WIDGETS_UPDATED)
        return counter_results[metric - METRIC_COUNT_INPUTS_HANDLED];
    else
        return 0;
#else
    return 0;
#endif
}

float Metrics_t::getSmoothedDeltaTime() const
{
#if RAIL_ENABLE_METRICS
    return frame_delta_smoothed;
#else
    return 0.0f;
#endif
}

std::string Metrics_t::getSummary() const
{
#if RAIL_ENABLE_METRICS
    const float metric_frametime  = queryTimerMetric(METRIC_FRAMETIME);
    const float metric_input      = queryTimerMetric(METRIC_TIME_INPUT_PROCESSING);
    const float metric_widget     = queryTimerMetric(METRIC_TIME_HEIRARCHY_PROCESSING);
    const float metric_audio      = queryTimerMetric(METRIC_TIME_AUDIO_PROCESSING);
    const float metric_graphics   = queryTimerMetric(METRIC_TIME_GRAPHICS_PROCESSING);
    const size_t metric_processed = queryCounterMetric(METRIC_COUNT_PRIMITIVES_PROCESSED);
    const size_t metric_onscreen  = queryCounterMetric(METRIC_COUNT_PRIMITIVES_ONSCREEN);
    const size_t metric_rendered  = queryCounterMetric(METRIC_COUNT_PRIMITIVES_RENDERED);
    const size_t metric_draws     = queryCounterMetric(METRIC_COUNT_DRAWCALLS_SUBMITTED);
    const float metric_prims_saved =
        (static_cast<float>(metric_processed) - static_cast<float>(metric_draws)) * 100.0f /
        static_cast<float>(metric_processed);
    const float metric_prims_generated =
        static_cast<float>(metric_rendered) * 100.0f / static_cast<float>(metric_processed);
    const float metric_prims_onscreen =
        static_cast<float>(metric_onscreen) * 100.0f / static_cast<float>(metric_processed);

    const size_t graph_width    = 46;
    const size_t graph_height   = 6;
    const size_t history_length = (sizeof(frame_delta_history) / sizeof(frame_delta_history[0]));
    const float graph_max       = 3.0f * getSmoothedDeltaTime();
    std::string graph;
    for (size_t y = 0; y < graph_height; ++y)
    {
        graph += '|';
        graph += ' ';
        graph += '-';
        for (size_t x = 0; x < graph_width; ++x)
        {
            float sample = frame_delta_history[history_length - (2 * (graph_width - x))];
            sample += frame_delta_history[history_length - ((2 * (graph_width - x)) + 1)];
            sample /= 2;

            float line_height =
                graph_max * static_cast<float>(graph_height - (y + 1)) / static_cast<float>(graph_height);
            if (sample >= line_height) graph += '*';
            else
                graph += ' ';
        }
        graph += ' ';
        graph += "|\n";
    }

    return std::format(R"(|================ rail perf report ================|
| frametime:               {:6.3f}ms (avg {:5.2f}ms) |
| latency:                 {:6.3f}ms               |
|                                                 |
| input processing:        {:6.3f}ms ({:5.2f}%)      |
| widget processing:       {:6.3f}ms ({:5.2f}%)      |
| audio processing:        {:6.3f}ms ({:5.2f}%)      |
| graphics processing:     {:6.3f}ms ({:5.2f}%)      |
|     primitive sorting:   {:6.3f}ms               |
|     geometry assembling: {:6.3f}ms               |
|     draw call batching:  {:6.3f}ms               |
| rendering:               {:6.3f}ms               |
|                                                 |
| input events:            {:8d}               |
| audio updates:           {:8d}               |
| primitives processed:    {:8d}               |
| primitives onscreen:     {:8d} ({:5.1f}%)      |
| primitives rendered:     {:8d} ({:5.1f}%)      |
| draw calls:              {:8d} ({:5.1f}% saved)|
| widgets updated:         {:8d}               |
|                                                 |
| dT history:                                     |
{:s}|_________________________________________________|
)",
        metric_frametime, getSmoothedDeltaTime(), queryTimerMetric(METRIC_TIME_INPUT_TO_SCREEN),
        metric_input, metric_input * 100.0f / metric_frametime, metric_widget,
        metric_widget * 100.0f / metric_frametime, metric_audio, metric_audio * 100.0f / metric_frametime,
        metric_graphics, metric_graphics * 100.0f / metric_frametime,
        queryTimerMetric(METRIC_TIME_PRIMITIVE_SORTING), queryTimerMetric(METRIC_TIME_GEOMETRY_ASSEMBLING),
        queryTimerMetric(METRIC_TIME_DRAW_BATCHING), queryTimerMetric(METRIC_TIME_RENDERING),
        queryCounterMetric(METRIC_COUNT_INPUTS_HANDLED), queryCounterMetric(METRIC_COUNT_AUDIOS_TICKED),
        metric_processed, metric_onscreen, metric_prims_onscreen, metric_rendered, metric_prims_generated,
        metric_draws, metric_prims_saved, queryCounterMetric(METRIC_COUNT_WIDGETS_UPDATED), graph);
#else
    return "";
#endif
}

Metrics Metrics_t::create() { return std::shared_ptr<Metrics_t>(new Metrics_t()); }

void Metrics_t::tickFrame()
{
#if RAIL_ENABLE_METRICS
    // frame delta into history
    memcpy(frame_delta_history, frame_delta_history + 1,
        sizeof(frame_delta_history) - sizeof(frame_delta_history[0]));
    frame_delta_history[(sizeof(frame_delta_history) / sizeof(frame_delta_history[0])) - 1] = frame_delta;

    // move the last frame's accumulated data into the results, and reset
    for (size_t i = 0; i < sizeof(timers) / sizeof(timers[0]); ++i)
    {
        timer_results[i] = timers[i];
        timers[i]        = 0.0f;
    }
    memcpy(counter_results, counters, sizeof(counters));
    memset(counters, 0, sizeof(counters));

    // query current delta frame
    const std::chrono::high_resolution_clock::time_point now = std::chrono::high_resolution_clock::now();
    const std::chrono::duration<float, std::milli> diff      = now - last_frame_tick;
    frame_delta                                              = diff.count();
    last_frame_tick                                          = now;

    frame_delta_smoothed = (0.9f * frame_delta_smoothed) + (0.1f * frame_delta);
#endif
}

void Metrics_t::timer(MType metric, bool stop)
{
#if RAIL_ENABLE_METRICS
    if (metric >= METRIC_TIME_INPUT_PROCESSING && metric <= METRIC_TIME_INPUT_TO_SCREEN)
    {
        if (stop)
        {
            const std::chrono::duration<float, std::milli> diff =
                std::chrono::high_resolution_clock::now() -
                time_points[metric - METRIC_TIME_INPUT_PROCESSING];
            timers[metric - METRIC_TIME_INPUT_PROCESSING] += diff.count();
        }
        else
            time_points[metric - METRIC_TIME_INPUT_PROCESSING] = std::chrono::high_resolution_clock::now();
    }
#endif
}

void Metrics_t::submitDrawTime(float duration)
{
#if RAIL_ENABLE_METRICS
    timers[METRIC_TIME_RENDERING] = duration;
#endif
}

void Metrics_t::counter(MType metric, size_t count)
{
#if RAIL_ENABLE_METRICS
    if (metric >= METRIC_COUNT_INPUTS_HANDLED && metric <= METRIC_COUNT_WIDGETS_UPDATED)
        counters[metric - METRIC_COUNT_INPUTS_HANDLED] += count;
#endif
}
