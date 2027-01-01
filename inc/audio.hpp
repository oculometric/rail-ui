#pragma once

#include "rail_fwd.hpp"

namespace rail
{

class Audio_t
{
    friend class Context_t;

private:
#if RAIL_ENABLE_AUDIO
    std::weak_ptr<Audio_t> weak_self; ///< self reference
    std::weak_ptr<Context_t> owner;   ///< overall context which owns this input context
#endif

public:
    Audio_t& operator=(const Audio_t&) = delete;
    Audio_t(const Audio_t&)            = delete;
    ~Audio_t()                         = default;

    void render();

private:
    static Audio create(std::weak_ptr<Context_t> context);

    Audio_t(std::weak_ptr<Context_t> context);
};

} // namespace rail
