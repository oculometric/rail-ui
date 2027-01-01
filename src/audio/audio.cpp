#include "audio.hpp"

#include "context.hpp"
#include "metrics.hpp"

using namespace rail;

void Audio_t::render()
{
#if RAIL_ENABLE_AUDIO
#endif
}

Audio Audio_t::create(std::weak_ptr<Context_t> context)
{
    Audio i = std::shared_ptr<Audio_t>(new Audio_t(context));
#if RAIL_ENABLE_AUDIO
    i->weak_self = i;
#endif
    return i;
}

Audio_t::Audio_t(std::weak_ptr<Context_t> context)
{
#if RAIL_ENABLE_AUDIO
    owner = context;
#endif
}
