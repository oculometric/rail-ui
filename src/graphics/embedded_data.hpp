#pragma once

#include <stddef.h>
#include <stdint.h>

namespace rail
{

#if RAIL_ENABLE_GRAPHICS
#if RAIL_VULKAN_BACKEND
extern const size_t vertex_shader_blob_length;
extern const uint32_t vertex_shader_blob[];
extern const size_t fragment_shader_blob_length;
extern const uint32_t fragment_shader_blob[];
#else
extern const char* vertex_shader;
extern const char* fragment_shader;
#endif
#endif

#if RAIL_ENABLE_DEFAULT_RESOURCES
extern const size_t atlas95_font_bitstream_length;
extern const size_t atlas95_font_unpacked_size;
extern const uint32_t atlas95_font_bitstream[];

extern const size_t atlas95_slices_grey_length;
extern const size_t atlas95_slices_alpha_length;
extern const size_t atlas95_slices_unpacked_size;
extern const uint32_t atlas95_slices_bitstream[];

extern const size_t blend_size;
extern const uint32_t blend_data[];

extern const size_t pserif2_font_bitstream_length;
extern const size_t pserif2_font_unpacked_size;
extern const uint32_t pserif2_font_bitstream[];
#endif

} // namespace rail
