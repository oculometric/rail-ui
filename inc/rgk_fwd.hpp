#pragma once

#include <cstdint>
#include <memory>

namespace rgk ///< contains all types, functions, and constants for RGK
{

template<typename T> struct Vec2;
template<typename T> struct Vec3;
template<typename T> struct Vec4;
typedef Vec2<int> IVec2;   ///< 2-component vector of integers
typedef Vec2<float> FVec2; ///< 2-component vector of floats
typedef Vec3<float> FVec3; ///< 3-component vector of floats
typedef Vec4<float> FVec4; ///< 4-component vector of floats

#if RGK_VULKAN_BACKEND
typedef void* APIObject; // this MUST be the same size as uint64_t, otherwise bad things will happen
#else
typedef uint64_t APIObject; ///< generic API object handle abstraction
#endif

/**
 * @defgroup graphics  graphics module
 * @{
 */

enum TextureFlags : uint8_t;
enum PrimitiveModifyFlags : uint8_t;
enum BorderFlags : uint8_t;
enum Align : uint8_t;
enum TextFlags : uint8_t;
struct Vertex;
struct TextFormat;
struct GridAtlas;
struct CustomAtlas;
struct PrimitiveData;
typedef std::shared_ptr<class Texture_t> Texture;     ///< encapsulated texture instance
typedef std::shared_ptr<class QuadMesh_t> QuadMesh;   ///< encapsulated quad mesh instance
typedef std::shared_ptr<class Primitive_t> Primitive; ///< encapsulated primitive instance
typedef std::shared_ptr<class Graphics_t> Graphics;   ///< encapsulated graphics context instance

/**@}*/

/**
 * @defgroup input  input module
 * @{
 */

enum InputModifier : uint8_t;
enum InputButtonValue : uint32_t;
struct InputButton;
struct InputEvent;
typedef std::shared_ptr<class Shortcut_t> Shortcut; ///< encapsulated shortcut instance
typedef std::shared_ptr<class Input_t> Input;       ///< encapsulated input context instance

/**@}*/

/**
 * @defgroup context  context module
 * @{
 */

enum CursorShape : uint8_t;
typedef std::shared_ptr<class Context_t> Context; ///< encapsulated UI context instance

/**@}*/

/**
 * @defgroup widget  widget module
 * @{
 */

enum TransformAnchor : uint8_t;
enum TransformArranger : uint8_t;
enum TransformUnit : uint8_t;
struct TransformDimension;
struct Transform;
typedef Vec2<struct TransformDimension> TVec2;  ///< 2-component vector of transform dimensions
typedef std::shared_ptr<class Widget_t> Widget; ///< encapsulated base widget instance

/**@}*/

/**
 * @defgroup metrics  metrics module
 * @{
 */

enum Metric : int8_t;
typedef std::shared_ptr<class Metrics_t> Metrics; ///< encapsulated metrics manager instance

/**@}*/

#define RGK_NEVER(cond, report)             \
    if (cond)                               \
    {                                       \
        printf("rgk error: " #report "\n"); \
        exit(-1);                           \
    }

#if RGK_SAFETY_OFF
#define RGK_CHECK(cond, report) ;
#else
#define RGK_CHECK(cond, report) \
    if (cond) { printf("rgk error: " #report "\n"); }
#endif

} // namespace rgk
