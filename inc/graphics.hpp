#pragma once

#include "rail_fwd.hpp"
#include "vector.hpp"

#include <functional>
#include <string>
#include <vector>

namespace rail
{

/**
 * @addtogroup graphics
 * @{
 */

/**
 * @brief enumerates possible operation flags for `GTexture_t` objects
 *
 * behaves as a series of bitflags for interpolation, sampler, and blending modes.
 */
enum GTextureMode : uint8_t
{
    TEXTURE_INTERPOLATION_PIXEL  = 0b000, ///< nearest/pixel interpolation
    TEXTURE_INTERPOLATION_LINEAR = 0b001, ///< linear interpolation
    TEXTURE_SAMPLER_CLAMPED      = 0b000, ///< sampled UVs are clamped to the edge of the texture
    TEXTURE_SAMPLER_REPEATING    = 0b010, ///< sampled UVs repeat in both dimensions
    TEXTURE_BLENDING_OPAQUE      = 0b000, ///< texture is alpha-dithered during primitive blending
    TEXTURE_BLENDING_TRANSLUCENT = 0b100, ///< texture is alpha-blended during primitive blending
    TEXTURE_DEFAULT_CONFIG       =        ///< default texture flag configuration
        TEXTURE_INTERPOLATION_PIXEL |
        TEXTURE_SAMPLER_CLAMPED | TEXTURE_BLENDING_TRANSLUCENT
};

///< @cond
inline GTextureMode operator|(GTextureMode a, GTextureMode b)
{ return static_cast<GTextureMode>(static_cast<uint8_t>(a) | static_cast<uint8_t>(b)); }
inline GTextureMode operator&(GTextureMode a, GTextureMode b)
{ return static_cast<GTextureMode>(static_cast<uint8_t>(a) & static_cast<uint8_t>(b)); }
///< @endcond

/**
 * @brief describes a texture object which can be used for rendering
 *
 * should always be handled via a smart pointer. constructed by calling `Graphics_t::createTexture`. data
 * should then be uploaded using `GTexture_t::upload`. rendering behaviour can be configured using
 * `GTexture_t::setFlags`.
 */
class GTexture_t final
{
    friend class Graphics_t;

private:
#if RAIL_ENABLE_GRAPHICS
#if RAIL_VULKAN_BACKEND
    APIObject vk_image        = nullptr;
    APIObject vk_image_view   = nullptr;
    APIObject vk_image_memory = nullptr;
    APIObject vk_sampler      = nullptr;
    std::weak_ptr<Graphics_t> owner;
#else
    APIObject texture = 0; ///< API-specific texture object
#endif
    IVec2 size           = { 1, 1 };               ///< size of the texture in pixels
    uint32_t layer_count = 1;                      ///< number of texture layers
    GTextureMode flags   = TEXTURE_DEFAULT_CONFIG; ///< interpolation, sampling, transparency behaviour
#endif

public:
    GTexture_t& operator=(const GTexture_t&) = delete;
    GTexture_t(const GTexture_t&)            = delete;
    ~GTexture_t();

    /**
     * @brief queries the current size of the texture
     *
     * @returns vector representing texture size in pixels
     */
    IVec2 getSize() const;
    /**
     * @brief queries the number of layers in the texture
     *
     * @returns layer count, always one for non-array textures
     */
    uint32_t getLayers() const;
    /**
     * @brief uploads new texture data to the GPU resource
     *
     * the size of the new data does not need to match the size of the existing resource. `layers` can be
     * used to upload texture arrays, in which case data should be arranged with layers laid out
     * one-after-another vertically:
     * @code
     * +---------+
     * | layer 1 |
     * +---------+
     * | layer 2 |
     * +---------+
     * | etc...  |
     * @endcode
     * if `layers` is left as default or set to 1, the data is treated as a regular texture.
     *
     * @param pixels pixel data to be loaded, in R8G8B8A8 format
     * @param width width of each texture in pixels
     * @param height height of each texture in pixels
     * @param layers number of texture layers in the pixel data, or zero
     */
    void upload(const uint8_t* pixels, uint32_t width, uint32_t height, uint32_t layers = 0);
    /**
     * @brief configures rendering behaviour of the texture
     *
     * can be used to configure all rendering behaviour in one call. note that each category of flags
     * (interpolation, sampler, blending) can only take on one value.
     *
     * @param config combination of behaviour flags
     */
    void setFlags(GTextureMode config);
    /**
     * @brief queries the current texture rendering configuration
     *
     * @returns bitflags describing rendering behaviour
     */
    GTextureMode getFlags() const;
    /**
     * @brief sets interpolation mode of the texture
     *
     * @param pixel_perfect if `true`, nearest/pixel interpolation is used, otherwise linear interpolation
     * will be used
     */
    void setInterpolation(bool pixel_perfect);
    /**
     * @brief sets sampler behaviour for the texture
     *
     * @param repeating if `true`, texture sampling will repeat in the X and Y axes, otherwise UV
     * coordinates will be clamped to the edges of the texture
     */
    void setSampler(bool repeating);
    /**
     * @brief sets alpha blending behaviour for the texture
     *
     * if the texture is translucent, then draw calls using it will be executed in the order they are
     * requested in, however if the texture is set to be opaque the alpha value will be clipped or dithered,
     * and draw calls may be re-ordered. this should only happen when re-ordering preserves final results.
     *
     * @param translucent if `true`, all draw calls with the texture will be treated as alpha-blended,
     * otherwise alpha will be dithered
     */
    void setBlending(bool translucent);
#if !RAIL_VULKAN_BACKEND
    /**
     * @brief binds the texture resource in a specified slot to be used by a shader
     *
     * @param slot OpenGL texture slot index to bind against
     */
    void bind(uint32_t slot);
#endif

private:
    GTexture_t();

#if RAIL_VULKAN_BACKEND
    void createImage();
    void createSampler();
    APIObject getView();
    APIObject getSampler();
#endif
};

/**
 * @brief describes vertex structure used for meshes and by the internal shader
 *
 * currently all meshes are required to use the same vertex layout.
 */
struct GVertex final
{
public:
    FVec4 position_and_flags; ///< XY -> position; Z -> vertical order; W -> uint-to-float encoded bitflags
    FVec4 colour_foreground;  ///< foreground/high/colour parameter
    FVec4 colour_background;  ///< background/low/secondary colour parameter
    FVec4 uv_and_size;        ///< XY -> UV coordinates; ZW -> quad size in pixels, or secondary UV for text
};

/**
 * @brief describes a renderable mesh object
 *
 * should always be handled via a smart pointer. constructed by calling `Graphics_t::createMesh`. currently
 * only used internally. vertex data format follows the structure of `GVertex`.
 */
class GMesh_t final
{
    friend class Graphics_t;

private:
#if RAIL_ENABLE_GRAPHICS
#if RAIL_VULKAN_BACKEND
    APIObject vk_vertex_buffer;
    APIObject vk_vertex_buffer_memory;
    void* vertex_buffer_mapped;
    APIObject vk_index_buffer;
    APIObject vk_index_buffer_memory;
    void* index_buffer_mapped;
    std::weak_ptr<Graphics_t> owner;
#else
    APIObject vertex_array_object = 0; ///< API-specific mesh array object
    APIObject vertex_buffer       = 0; ///< API-specific vertex buffer
    APIObject index_buffer        = 0; ///< API-specific index buffer
#endif
    int index_count; ///< number of indices stored in the index buffer
#endif

public:
    GMesh_t& operator=(const GMesh_t&) = delete;
    GMesh_t(const GMesh_t&)            = delete;
    ~GMesh_t();

    /**
     * @brief uploads new mesh data to the GPU
     *
     * instead of specifying indices separately, the input array is assumed to be an array of quads, with
     * each quad formed by four consecutive entries in the array in the following order. the index array
     * is then generated automatically:
     * @code
     * 0---1
     * | \ |
     * 2---3
     * @endcode
     *
     * @param vertices_as_quads array of quads, each expressed as four vertices
     */
    void upload(const std::vector<GVertex>& vertices_as_quads);

#if !RAIL_VULKAN_BACKEND
    /**
     * @brief submits a draw call using the mesh data
     *
     * rendering is performed with whatever shader/pipeline is currently bound. an individual chunk of the
     * mesh data can be specified, or the whole mesh can be drawn at once.
     *
     * @param first_element the offset of the first **quad** to include in the draw
     * @param num_elements the number of **quads** to include starting from `first_element`
     */
    void draw(uint32_t first_element = 0, uint32_t num_elements = UINT32_MAX);
#endif

private:
    GMesh_t();

#if RAIL_VULKAN_BACKEND
    void createBuffers();
#endif
};

/**
 * @brief enumerates modification types for `GPrimitive_t` objects
 *
 * different modification flags are used to indicate the severity of modification applied to the primitive,
 * and thus the amount of effort spent to update its mesh data can be minimised.
 */
enum GDirtyState : uint8_t
{
    DIRTY_STATE_UNMODIFIED    = 0b000, ///< the primitive has not been modified at all
    DIRTY_STATE_MODIFIED      = 0b001, ///< geometry was modified, but quad count has not changed
    DIRTY_STATE_COUNT_CHANGED = 0b010, ///< quad count changed, more/less space may need to be allocated
    DIRTY_STATE_REORDERED     = 0b100  ///< the draw order of primitives has changed
};

/**
 * @brief enumerates bitflag toggles for slicebox borders
 *
 * a border being enabled means that it is shown, otherwise the border on that size is ignored and filled
 * with material from the middle texture slice.
 */
enum GBorder : uint8_t
{
    BORDER_ALL        = 0b1111, ///< all borders visible
    BORDER_NONE       = 0b0000, ///< center texture slice used for the whole quad
    BORDER_TOP        = 0b0001, ///< only the top border
    BORDER_BOTTOM     = 0b0010, ///< only the bottom border
    BORDER_HORIZONTAL = 0b0011, ///< only top and bottom borders
    BORDER_LEFT       = 0b0100, ///< only the left border
    BORDER_RIGHT      = 0b1000, ///< only the right border
    BORDER_VERTICAL   = 0b1100, ///< only left and right borders
};

///< @cond
inline GBorder operator|(GBorder a, GBorder b)
{ return static_cast<GBorder>(static_cast<uint8_t>(a) | static_cast<uint8_t>(b)); }
///< @endcond

/**
 * @brief enumerates alignment modes for text
 *
 * alignment is performed per-line when multiple lines are present. calculated alignment offset is snapped
 * to the nearest whole pixel.
 */
enum GAlign : uint8_t
{
    ALIGN_LEFT,   ///< align the left-most character to the left side of the bounding box
    ALIGN_CENTER, ///< align the center of the line to the center of the bounding box
    ALIGN_RIGHT   ///< align the right-most character to the right side of the bounding box
};

/**
 * @brief enumerates bitflag formatting options for text
 */
enum GTextFlag : uint8_t
{
    TEXT_FLAG_NONE          = 0,        ///< no special formatting
    TEXT_FLAG_ITALIC        = (1 << 0), ///< apply a skew effect to characters
    TEXT_FLAG_UNDERLINE     = (1 << 1), ///< show a horizontal line below each character
    TEXT_FLAG_STRIKETHROUGH = (1 << 2), ///< show a horizontal line through the center of each character
    TEXT_FLAG_BOLD          = (1 << 3), ///< use the bold text atlas
    TEXT_FLAG_WRAP          = (1 << 4), ///< wrap text horizontally according to the primitive width
};

///< @cond
inline GTextFlag operator|(GTextFlag a, GTextFlag b)
{ return static_cast<GTextFlag>(static_cast<uint8_t>(a) | static_cast<uint8_t>(b)); }
inline GTextFlag operator&(GTextFlag a, GTextFlag b)
{ return static_cast<GTextFlag>(static_cast<uint8_t>(a) & static_cast<uint8_t>(b)); }
inline GTextFlag operator~(GTextFlag a) { return static_cast<GTextFlag>(~static_cast<uint8_t>(a)); }
///< @endcond

/**
 * @brief describes formatting configuration for text
 */
struct GTextFormat final
{
    float font_size    = 16.0f;          ///< character height in pixels
    GAlign align       = ALIGN_LEFT;     ///< per-line horizontal alignment
    GTextFlag flags    = TEXT_FLAG_NONE; ///< additional formatting options
    float char_spacing = 1.0f;           ///< horizontal spacing between characters in pixels
    float line_spacing = 1.0f;           ///< vertical spacing between lines in pixels
};

/**
 * @brief a minimal description of texture and layer selection for rendering
 */
struct GAtlasSimple final
{
    GTexture texture;        ///< texture to be bound during rendering
    uint16_t base_layer = 0; ///< base layer index of the atlas within the texture
};

/**
 * @brief describes the layout of a grid-based texture atlas
 *
 * all values are measured in pixels. the pitch, size, and offset values allow for padding to be accounted
 * for.
 *
 * for example an atlas with 8x16 elements arranged with 1 pixel of padding on all sides of each element
 * would have:
 * - grid pitch of 10x18 (8+1+1 x 16+1+1)
 * - element size of 8x16
 * - element offset of 1x1
 */
struct GAtlasGrid final
{
    GAtlasSimple texture;                 ///< base atlas descriptor
    IVec2 grid_pitch     = IVec2{ 0, 0 }; ///< offset from the top-left of one element to the next
    IVec2 element_size   = IVec2{ 0, 0 }; ///< size of an element within a gridcell (excluding padding)
    IVec2 element_offset = IVec2{ 0, 0 }; ///< offset of an element within a gridcell
};

/**
 * @brief describes the layout of a texture atlas with custom arrangement
 *
 * allows custom arrangement (by size and position) of numbered rectangular segments within the texture.
 * useful for more complex atlassing tasks such as using icons of different sizes.
 */
struct GAtlasFreeform final
{
    GAtlasSimple texture;                       ///< base atlas descriptor
    IVec2 element_padding = IVec2{ 0, 0 };      ///< padding of elements within their rects (total)
    std::vector<std::pair<IVec2, IVec2>> rects; ///< offset and size of each rect in pixels
};

/**
 * @brief stores generator parameter data for `GPrimitive_t`
 *
 * contains some generator-specific parameters, which although it might look jank, reduces the amount of
 * work we have to do in regard to re-generating primitives significantly (and allows me to eliminate
 * lambdas from the basic types and avoid needless allocation).
 */
struct GDrawData final
{
public:
    FVec2 position         = { 0, 0 };       ///< desired base position of the primitive
    FVec2 size             = { 32, 32 };     ///< desired overall size of the primitive
    FVec4 blend_max_colour = { 1, 1, 1, 1 }; ///< multiplied against colour in the sampled texture
    FVec4 blend_min_colour = { 0, 0, 0, 0 }; ///< multiplied against one-minus colour in the sampled texture

private:
    union
    {
        GAtlasSimple texture;
        GAtlasGrid grid_atlas;
        GAtlasFreeform custom_atlas;
    };
    union
    {
        GBorder border_flags;
        GTextFormat text_format;
    };
    union
    {
        uint16_t icon_index = 0;
        float line_thickness;
        std::string text;
    };
    uint8_t using_atlas = 0;
    bool using_text     = false;

public:
    GDrawData();
    GDrawData& operator=(const GDrawData&) = delete;
    GDrawData(const GDrawData&)            = delete;
    ~GDrawData();

    GAtlasSimple& getSimpleAtlas();
    GAtlasSimple getSimpleAtlas() const;
    GAtlasGrid& getGridAtlas();
    GAtlasGrid getGridAtlas() const;
    GAtlasFreeform& getCustomAtlas();
    GAtlasFreeform getCustomAtlas() const;
    GBorder& getBorderFlags();
    GBorder getBorderFlags() const;
    GTextFormat& getTextFormat();
    GTextFormat getTextFormat() const;
    uint16_t& getIconIndex();
    uint16_t getIconIndex() const;
    float& getLineThickness();
    float getLineThickness() const;
    std::string& getText();
    std::string getText() const;

    GTexture getTexture() const;
};

/**
 * @brief describes the simplest renderable object
 *
 * should always be handled via a smart pointer. constructed by calling `Graphics_t::createPrimitive`.
 * during rendering, each primitive (ordered according to the ordering index) is asked to generate some
 * geometry via the generator function. clipping, visibility, and transformations are handled automatically.
 * `Widget_t` types should allocate and configure primitives in order to contribute things to the screen.
 */
class GPrimitive_t final
{
    friend class Graphics_t;

public:
    /**
     * @brief function prototype which generates renderable geometry from primitive parameters
     *
     * can be user specified, but has some specific behaviour requirements:
     * - must return the number of quads requested
     * - if the vertex buffer parameter is `nullptr`, the function must return immediately, returning the
     * number of quads desired; if vertex buffer is non-null it can be assumed that it has been sized
     * appropriately and you should write your quad/vertex data into it
     * - only one draw call will ever be generated by a single primitive
     *
     * example pseudocode:
     * @code
     * is parameter 1 nullptr?
     *     if yes, return the desired quad count
     *     if no continue
     * write out all quads as sequences of four vertices to buffer described by parameter 1
     * including applying the position and size (from parameter 2)
     * @endcode
     */
    using Generator = size_t (*)(GVertex*, const GDrawData&);

private:
#if RAIL_ENABLE_GRAPHICS
    std::weak_ptr<Graphics_t> owner;     ///< graphics context which owns this primitive
    size_t ordering_index        = 0;    ///< used for ordering primitives during draw call generation
    bool visible                 = true; ///< if false, dummy geometry will be generated instead
    FVec2 clip_start             = { -1e10, -1e10 }; ///< clipping box top-left
    FVec2 clip_end               = { 1e10, 1e10 };   ///< clipping box bottom-right
    Generator geometry_generator = nullptr; ///< generator function for creating renderable geometry

    GDirtyState modifications    = DIRTY_STATE_REORDERED; ///< modification flags
    size_t last_known_quad_count = 0;                     ///< used to track when the quad count changes
    FVec2 last_known_offset      = { 0, 0 }; ///< used to track when the transform value changes

    const FVec2* transform_pointer = nullptr; ///< pointer to a vec2 offset which will be used as the
                                              ///< world-space offset of the primitive's owner when
                                              ///< generating geometry; if `nullptr` this is ignored
    GDrawData data;                           ///< primitive graphical configuration data
#endif

public:
    GPrimitive_t& operator=(const GPrimitive_t&) = delete;
    GPrimitive_t(const GPrimitive_t&)            = delete;
    ~GPrimitive_t();

    /**
     * @brief updates the `visible` state of the primitive
     *
     * when `is_visible` is `false`, geometry generation is skipped and dummy (blank, offscreen) quads are
     * written automatically instead.
     *
     * @param is_visible new visibility state
     */
    void setVisible(bool is_visible);
    /**
     * @brief specifies a new clipping rectangle for the primitive
     *
     * clipping can be useful for scrollable views or other scenarios where it makes sense to cut off
     * geometry according to an arbitrary boundary. the clipping rectangle is specified in pre-transform
     * space (i.e. relative to the primitive's owner before the transform matrix is applied).
     *
     * for example, a primitive with `position={0,3}` and `size={10,10}`, and `clip_max={0,8}` would be
     * cut off halfway down, and only the segment between `3 <= y <= 8` would be visible, even though the
     * size of the primitive technically ranges between `3 <= y <= 13`.
     *
     * @param clip_min top-left coordinate of the clipping box
     * @param clip_max bottom-right coordinate of the clipping box
     */
    void setClippingRect(FVec2 clip_min, FVec2 clip_max);
    /**
     * @brief clears the current clipping rectangle for the primitive
     */
    void clearClippingRect();
    /**
     * @brief configures a transformation variable to be dereferenced and applied when generating geometry
     *
     * for example, `Widget_t`s should use this to target the result of `Transform::getTransformPointer`
     * when configuring their primitives. be wary of only pointing this to data that you know will outlive
     * the primitive itself!
     *
     * @param transform_ptr pointer to transform information. if `nullptr` is passed, no transform will be
     * applied
     */
    void setTransform(const FVec2* transform_ptr);
    /**
     * @brief specifies a function which will generate geometry for the primitive
     *
     * see `GPrimitive_t::Generator` documentation for a detailed description of usage and
     * behaviour. the generator will only be called when needed, and determining this is handled by the
     * primitive.
     *
     * @param generator lambda or function pointer which will be called to generate geometry
     */
    void setGenerator(Generator generator);
    /**
     * @brief updates the ordering index of the primitive
     *
     * this allows the owner to refresh the rendering order of primitives by calling `commitOrdering` on
     * each one sequentially during a single frame. the ordering process restarts at the start of the next
     * frame - you don't need to call `commitOrdering` on every frame, only when you want to re-order
     * things. usually if you perform any re-ordering, you should re-order all primitives. for example:
     * @code
     * frame reset
     * commit a    - ordered 0
     * commit b    - ordered 1
     * commit c    - ordered 2
     * frame reset - a,b,c retain their previous ordering
     * commit d    - ordered 0 - a or d may be rendered first
     * commit a    - ordered 1 - a or b may be rendered first
     * @endcode
     */
    void commitOrdering();
    /**
     * @brief queries the current modification state of the primitive
     *
     * these flags are set by various code paths and only need to be queried by the renderer during geometry
     * assembly.
     *
     * @returns bitflags describing how the primitive has been modified since the last reset
     */
    GDirtyState getModificationFlags() const;

    void setPosition(FVec2 local_position_pixels);
    void setSize(FVec2 size_pixels);
    void setRect(FVec2 local_position_pixels, FVec2 size_pixels);
    void setTint(FVec4 tint);
    void setBlend(FVec4 high_colour, FVec4 low_colour);

    ///< @cond
    void makeSlicebox(GBorder borders, const GAtlasSimple& atlas);
    void makeSlicebox(FVec4 high_colour, FVec4 low_colour, GBorder borders, const GAtlasSimple& atlas);
    void makeText(const std::string& text, const GTextFormat& format, const GAtlasGrid& atlas);
    void makeText(FVec4 foreground, FVec4 background, const std::string& text, const GTextFormat& format,
        const GAtlasGrid& atlas);
    void makeText(const std::string& text, const GTextFormat& format, const GAtlasFreeform& atlas);
    void makeText(FVec4 foreground, FVec4 background, const std::string& text, const GTextFormat& format,
        const GAtlasFreeform& atlas);
    void makeIcon(uint16_t icon_index, const GAtlasGrid& atlas);
    void makeIcon(FVec4 high_colour, FVec4 low_colour, uint16_t icon_index, const GAtlasGrid& atlas);
    void makeIcon(uint16_t icon_index, const GAtlasFreeform& atlas);
    void makeIcon(FVec4 high_colour, FVec4 low_colour, uint16_t icon_index, const GAtlasFreeform& atlas);
    void makeLine(float thickness);
    void makeLine(FVec2 start_point, FVec2 end_point, FVec4 colour, float thickness);
    void makeImage(const GAtlasSimple& texture);
    void makeImage(FVec4 tint, const GAtlasSimple& texture);
    ///< @endcond

private:
    GPrimitive_t(std::weak_ptr<Graphics_t> context);

    /**
     * @brief queries quad count and populates a vertex buffer
     *
     * calls the generator function internally if appropriate. handles owner
     * transform, clipping rectangle, Z-offset, and visibility toggle.
     *
     * if `buffer` is `nullptr` then the quad count is queried and the `texture` is updated, and then the
     * function returns, allowing the caller to query information about the primitive without actually
     * generating all the geometry.
     *
     * @param texture texture reference which may be overwritten by the generator function
     * @param buffer memory allocated for quads to be written to, or `nullptr`
     * @param z Z-height value to be applied to all quads
     * @param snap if `true`, all geometry will be snapped to whole pixels to ensure 'pixel-perfect'
     * rendering
     * @returns number of quads which the primitive intends to generate
     */
    size_t generateGeometry(GTexture& texture, GVertex* buffer, float z, bool snap);
    /**
     * @brief flags the primitive as being modified in place
     *
     * this is appropriate when the parameters of the primitive have changed in a way where the number of
     * quads and the overall order of primitives has not changed; for example when the position of the owner
     * changes or the colour of the geometry is altered.
     *
     * as a result, only the current primitive needs to be regenerated, saving computation and buffer
     * reallocation when the geometry is being assembled each frame.
     */
    void setParamsChangedFlag();
    /**
     * @brief flags the primitive as having changed the number of requested quads
     *
     * this is appropriate when the space required by the primitive has changed, but its order has not; for
     * example when the length of a text segment changes and more quads are emitted as a result.
     *
     * as a consequence, the buffer must be sized and primitives which occur after this one in the buffer
     * must also be regenerated.
     */
    void setQuadCountChangedFlag();
    /**
     * @brief flags the primitive as having its order changed
     *
     * this is the most extreme form of primitive modification, and as a consequence all primitives after it
     * (both in its old order index and its new order index) must be regenerated.
     */
    void setOrderChangedFlag();
    /**
     * @brief resets the primitive's modification flags
     */
    void resetModificationFlags();
};

/**
 * @brief handles all rendering activity for a UI `Context_t`
 *
 * should always be handled via a smart pointer. initialised internally upon creating a context.
 */
class Graphics_t final
{
    friend class Context_t;
    friend class GPrimitive_t;

private:
#if RAIL_ENABLE_GRAPHICS
    std::weak_ptr<Graphics_t> weak_self;       ///< self reference so primitives can know who we are
    std::weak_ptr<Context_t> owner;            ///< overall context which owns this graphical context
    FVec3 clear_colour = { 0.8f, 0.8f, 0.8f }; ///< colour used to clear the background
#if RAIL_VULKAN_BACKEND
    APIObject vk_command_pool = nullptr;
    std::vector<APIObject> vk_command_buffers;
    APIObject vk_descriptor_pool       = nullptr;
    APIObject vk_descriptor_set_layout = nullptr;
    APIObject vk_pipeline_layout       = nullptr;
    APIObject vk_vertex_module         = nullptr;
    APIObject vk_fragment_module       = nullptr;
    APIObject vk_render_pass           = nullptr;
    APIObject vk_opaque_pipeline       = nullptr;
    APIObject vk_translucent_pipeline  = nullptr;
    APIObject vk_debug_pipeline        = nullptr;

    APIObject vk_swapchain       = nullptr;
    IVec2 current_swapchain_size = IVec2{ 0, 0 };
    std::vector<APIObject> vk_swapchain_images;
    std::vector<APIObject> vk_swapchain_views;
    std::vector<APIObject> vk_available_semaphores;
    std::vector<APIObject> vk_completed_semaphores;
    std::vector<APIObject> vk_in_flight_fences;
    APIObject vk_depth_image        = nullptr;
    APIObject vk_depth_image_memory = nullptr;
    APIObject vk_depth_view         = nullptr;
    std::vector<APIObject> vk_framebuffers;
    size_t frame_index      = 0;
    APIObject vk_query_pool = nullptr;

    APIObject vk_uniform_buffer        = nullptr;
    APIObject vk_uniform_buffer_memory = nullptr;
    void* vk_uniform_buffer_mapped     = nullptr;
    std::vector<APIObject> vk_descriptor_sets;
#else
    APIObject unified_shader = 0; ///< API object for the everything-shader
    APIObject query_id       = 0; ///< used for querying GPU times
#endif
    GTexture colour_test_texture;      ///< a simple texture used when nothing is bound
    GMesh mesh;                        ///< primitive geometry is uploaded to this
    std::vector<GVertex> geometry;     ///< backing array of primitive geometry
    size_t primitive_index_marker = 0; ///< index used for `GPrimitive_t::commitOrdering`
    std::vector<std::weak_ptr<GPrimitive_t>> allocated_primitives; ///< all primitives owned by this
                                                                   ///< graphics context; primitives remove
                                                                   ///< themselves when deallocated
    bool debug_complexity        = false; ///< if `true`, overdraw view will be shown instead of UI textures
    bool pixel_perfect           = true;  ///< if `true` all geometry will be snapped to pixels
    bool global_requires_rebuild = true;  ///< flag for forcing a full rebuild of geometry

#if RAIL_ENABLE_DEFAULT_RESOURCES
    GTexture default_slice_atlas; ///< default texture used for slicebox rendering
    GTexture default_font_atlas;  ///< default texture used for text rendering
    GTexture default_icon_atlas;  ///< TODO: default texture used for icon rendering
    GTexture blend_texture;       ///< simple texture with alpha blending for testing
#endif
#endif

public:
    Graphics_t& operator=(const Graphics_t&) = delete;
    Graphics_t(const Graphics_t&)            = delete;
    ~Graphics_t();

    /**
     * @brief sets the background colour of the view
     *
     * @param new_colour clear colour for the framebuffer
     */
    void setClearColour(FVec3 new_colour);
    /**
     * @brief toggles whether or not the overdraw complexity debug view should be shown
     *
     * if `show_complexity_view` is set to `true`, instead of regular UI rendering a coloured debug view
     * will be shown to illustrate the number of times a pixel is drawn to.
     *
     * @param show_complexity_view whether the debug view is shown
     */
    void setShowComplexityView(bool show_complexity_view);
    /**
     * @brief toggles whether `GPrimitive_t` geometry is locked to whole-number pixel co-ordinates
     *
     * this snapping is performed internally during geometry generation. this option should be enabled if
     * your UI is using pixel-art style textures, pixel interpolation, or otherwise requires pixel-perfect
     * rendering precision.
     *
     * @param enable_pixel_perfect whether geometry is pixel-snapped
     */
    void setEnablePixelPerfect(bool enable_pixel_perfect);

    /**
     * @brief initialises a new `GPrimitive_t` owned by this graphical context
     *
     * allocated primitives will always be rendered, and always by this graphical context. `GTexture_t`s
     * used by primitives **must** belong to the same graphical context. `GPrimitive_t`s must also be
     * allocated within the graphical context owned by the same `Context_t` they belong to. otherwise bad
     * things may happen.
     *
     * @returns newly created blank primitive
     */
    GPrimitive createPrimitive();
    /**
     * @brief initialises a new `GTexture_t` owned by this graphical context
     *
     * @returns newly created empty texture
     */
    GTexture createTexture();
    /**
     * @brief initialises a new `Mesh_t` owned by this graphical context
     *
     * @returns newly created empty mesh
     */
    GMesh createMesh();

    /**
     * @brief retrieves the default texture atlas for rendering sliceboxes
     *
     * this is part of the 'atlas95' default resource pack.
     *
     * @returns texture consisting of four layers, with various types of 9-slice pattern
     */
    GTexture getDefaultSliceAtlas() const;
    /**
     * @brief retrieves the default font atlas for rendering text
     *
     * this is the IBM 8x16 font from int10h.org, and is part of the 'atlas95' default resource pack.
     *
     * @returns grid atlas which can be used for text rendering by primitives
     */
    GAtlasGrid getDefaultFontAtlas() const;
    /**
     * @brief retrieves the default icon atlas for rendering pictograms
     *
     * this is part of the 'atlas95' default resource pack.
     *
     * @returns texture containing a bunch of default icons
     */
    GTexture getDefaultIconAtlas() const;
    /**
     * @brief retrieves the blending test texture
     *
     * consists of two strips, a red top strip and a cyan bottom strip, which blend from opaque to
     * transparent from left to right.
     *
     * @returns blending test texture
     */
    GTexture getBlendTexture() const;

    /**
     * @brief executes all rendering operations
     *
     * this involves configuring rendering state, clearing the framebuffer, then rendering all known
     * `GPrimitive_t`s. the latter consists of:
     * - scanning primitives for modification flags
     * - sorting according to ordering index (as needed)
     * - executing geometry generators (as needed)
     * - batching consecutive primitives when they share the same texture binding to reduce draw cost
     * - super-batching consecutive draw calls into opaque and translucent sequences
     * - executing draw calls (opaque sequences are executed in reverse to reduce overdraw while preserving
     * transparency blending behaviour)
     */
    void render();

#if RAIL_VULKAN_BACKEND
    APIObject getCommandPool();
#endif

private:
    /**
     * @brief initialises a new `Graphics_t` object
     *
     * the constructor must not be used, as the resulting graphics context will not be fully initialised.
     *
     * @param context UI `Context_t` which owns this graphical context
     * @returns fully initialised `Graphics` context belonging to the specified UI context
     */
    static Graphics create(std::weak_ptr<Context_t> context);

    Graphics_t(std::weak_ptr<Context_t> context);

#if RAIL_VULKAN_BACKEND
    void createSwapchainAndDependentResources();
    void destroySwapchain();
#endif
};

// TODO: move these into graphics_t as static funcs
/**
 * @brief decodes an alpha bitstream-compressed image into an RGBA8 image
 *
 * set bits in the bitstream correspond to { 255, 255, 255, 255 } pixels in the output, and unset bits
 * correspond to { 0, 0, 0, 0 }.
 *
 * @param bitstream pointer to the raw bitstream data
 * @param bitstream_length length of the bitstream data in 32-bit elements
 * @param output pre-allocated buffer into which the result will be written
 */
void alphaBitstreamDecompress(const uint32_t* bitstream, size_t bitstream_length, uint8_t* output);
/**
 * @brief decodes a 2-plane grey-alpha RLE-compressed image into an RGBA8 image
 *
 * the image is encoded as two planes, a greyscale plane and an alpha plane. each one is stored as a series
 * of 16-bit entries, where the first 8 bits represent the run length, and the seconds 8 bits represent the
 * value.
 *
 * @param rle pointer to raw input data
 * @param rle_grey_length length of the compressed greyscale plane in 32-bit elements
 * @param rle_alpha_length length of the compressed alpha plane in 32-bit elements
 * @param output pre-allocated buffer into which the result will be written
 */
void greyscaleAlphaRLEDecompress(const uint32_t* rle, size_t rle_grey_length, size_t rle_alpha_length,
    uint8_t* output);

/**@}*/

} // namespace rail
