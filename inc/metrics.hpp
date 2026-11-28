#pragma once

#include "rgk_fwd.hpp"

#include <chrono>
#include <string>

namespace rgk
{

/**
 * @addtogroup metrics
 * @{
 */

/**
 * @brief enumates tracked metric types
 *
 * all metrics are tracked and reset on a per-frame basis. smoothed delta-time is queried separately.
 */
enum Metric : int8_t
{
    METRIC_FRAMETIME = -1, ///< delta time for the last frame (round-trip time)

    METRIC_TIME_INPUT_PROCESSING,     ///< time taken to process input events
    METRIC_TIME_HEIRARCHY_PROCESSING, ///< time taken to tick the widget heirarchy and deliver events
    METRIC_TIME_AUDIO_PROCESSING,     ///< time taken to update playing audio clips
    METRIC_TIME_GRAPHICS_PROCESSING,  ///< time taken to complete CPU-side graphics processing
    METRIC_TIME_PRIMITIVE_SORTING,    ///< time spent re-ordering primitives
    METRIC_TIME_GEOMETRY_ASSEMBLING,  ///< time spent executing geometry generators
    METRIC_TIME_DRAW_BATCHING,        ///< time spent processing and executing draw calls
    METRIC_TIME_RENDERING,            ///< GPU rendering time
    METRIC_TIME_INPUT_TO_SCREEN,      ///< latency between checking input and graphics hitting the screen

    METRIC_COUNT_INPUTS_HANDLED,       ///< number of input events fired
    METRIC_COUNT_AUDIOS_TICKED,        ///< number of audio clips updated
    METRIC_COUNT_PRIMITIVES_PROCESSED, ///< number of primitives currently known about
    METRIC_COUNT_PRIMITIVES_ONSCREEN,  ///< number of primitves visible onscreen
    METRIC_COUNT_PRIMITIVES_RENDERED,  ///< number of primitives which had to be re-generated
    METRIC_COUNT_DRAWCALLS_SUBMITTED,  ///< number of draw calls sent to the GPU
    METRIC_COUNT_WIDGETS_UPDATED       ///< number of widgets in the hierarchy
};

/**
 * @brief tracks various performance metrics on a per-frame basis, as well as delta time history
 *
 * useful for debugging and curiosity. can be enabled/disabled using the `RGK_ENABLE_METRICS` compile-time
 * define.
 */
class Metrics_t final
{
    friend class Context_t;
    friend class Graphics_t;
    friend class Input_t;
    friend class Audio_t;

private:
#if RGK_ENABLE_METRICS
    // number of delta-time history entries
    static constexpr size_t DELTA_HISTORY_LENGTH = 128;
    // number of timer metrics being tracked
    static constexpr size_t TIMER_NUM = (METRIC_TIME_INPUT_TO_SCREEN - METRIC_TIME_INPUT_PROCESSING) + 1;
    // number of counter metrics being tracked
    static constexpr size_t COUNTER_NUM = (METRIC_COUNT_WIDGETS_UPDATED - METRIC_COUNT_INPUTS_HANDLED) + 1;

    float frame_delta;                               ///< round-trip time since the last frame was rendered
    float frame_delta_smoothed;                      ///< smoothed version of the frame delta tracker
    float frame_delta_history[DELTA_HISTORY_LENGTH]; ///< history of the last N frame deltas
    std::chrono::high_resolution_clock::time_point last_frame_tick; ///< time when the last tick was fired
    std::chrono::high_resolution_clock::time_point time_points[TIMER_NUM]; ///< timer starts for each metric
    float timers[TIMER_NUM];      ///< this frame's ongoing timer results
    size_t counters[COUNTER_NUM]; ///< this frame's ongoing counter results

    float timer_results[TIMER_NUM];      ///< last frame's overall timer results
    size_t counter_results[COUNTER_NUM]; ///< last frame's overall counter results
#endif

public:
    Metrics_t& operator=(const Metrics_t&) = delete;
    Metrics_t(const Metrics_t&)            = delete;
    ~Metrics_t()                           = default;

    /**
     * @brief queries the result of a timing-based performance metric in milliseconds
     *
     * the enum value passed into this function must be one which begins with `METRIC_TIME_...`
     *
     * @param metric enum value denoting the specific metric to query
     * @returns time spent in code blocks relevant to the metric, or zero if the enum value is invalid
     */
    float queryTimerMetric(Metric metric) const;
    /**
     * @brief queries the result of a counter-based performance metric
     *
     * the enum value passed into this function must be one which begins with `METRIC_COUNT_...`
     *
     * @param metric enum value denoting the specific metric to query
     * @returns number of times the counter metric was triggered, or zero if the enum value is invalid
     */
    size_t queryCounterMetric(Metric metric) const;
    /**
     * @brief queries the average round-trip frame time for the last few frames in milliseconds
     *
     * every frame, the delta time history is updated with the following formula:
     * @code
     * smoothed = (0.9 * smoothed) + (0.1 * last)
     * @endcode
     *
     * @returns average round-trip frame time
     */
    float getSmoothedDeltaTime() const;

    /**
     * @brief generates a textual summary of the last frame's performance data
     *
     * @returns summary string
     */
    std::string getSummary() const;

private:
    /**
     * @brief initialises a new `Metrics_t` object
     *
     * the constructor must not be used, as the resulting metrics object will not be fully initialised.
     *
     * @returns fully initialised `Metrics` context
     */
    static Metrics create();

    Metrics_t() = default;

    /**
     * @brief collates and resets performance metrics
     */
    void tickFrame();
    /**
     * @brief starts or stops a timer metric
     *
     * the enum value passed into this function must be one which begins with `METRIC_TIME_...` when the
     * timer is stopped, its duration is calculated and added to the ongoing total time for this frame,
     * allowing the same timer to be run multiple times per frame (although not simultaneously).
     *
     * @param metric enum value denoting the specific timer to write to
     * @param stop if `false` the call will cause the timer to be started; if `true` the timer is stopped
     * and its duration is recorded
     */
    void timer(Metric metric, bool stop);
    /**
     * @brief records the GPU time taken for rendering the frame in milliseconds
     *
     * @param duration GPU execution time based on GPU query
     */
    void submitDrawTime(float duration);
    /**
     * @brief increments a counter metric
     *
     * the enum value passed into this function must be one which begins with `METRIC_COUNT_...`
     *
     * @param metric enum value denoting the specific counter to increment
     * @param count number of increments to add to the counter
     */
    void counter(Metric metric, size_t count = 1);
};

/**@}*/

} // namespace rgk
