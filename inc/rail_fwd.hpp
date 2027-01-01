#pragma once

#include <cstdint>
#include <memory>

namespace rail ///< contains all types, functions, and constants for RAIL
{

template<typename T> struct Vec2;
template<typename T> struct Vec3;
template<typename T> struct Vec4;
typedef Vec2<int> IVec2;   ///< 2-component vector of integers
typedef Vec3<int> IVec3;   ///< 3-component vector of integers
typedef Vec4<int> IVec4;   ///< 4-component vector of integers
typedef Vec2<float> FVec2; ///< 2-component vector of floats
typedef Vec3<float> FVec3; ///< 3-component vector of floats
typedef Vec4<float> FVec4; ///< 4-component vector of floats

#if RAIL_VULKAN_BACKEND
typedef void* APIObject;
#else
typedef uint32_t APIObject; ///< generic API object handle abstraction
#endif

/**
 * @defgroup graphics  graphics module
 * @{
 */

enum GTextureMode : uint8_t;
enum GDirtyState : uint8_t;
enum GBorder : uint8_t;
enum GAlign : uint8_t;
enum GTextFlag : uint8_t;
struct GVertex;
struct GTextFormat;
struct GAtlasSimple;
struct GAtlasGrid;
struct GAtlasFreeform;
struct GDrawData;
typedef std::shared_ptr<class GTexture_t> GTexture;     ///< encapsulated texture instance
typedef std::shared_ptr<class GMesh_t> GMesh;           ///< encapsulated quad mesh instance
typedef std::shared_ptr<class GPrimitive_t> GPrimitive; ///< encapsulated primitive instance
typedef std::shared_ptr<class Graphics_t> Graphics;     ///< encapsulated graphics context instance

/**@}*/

/**
 * @defgroup input  input module
 * @{
 */

enum IModifier : uint8_t;
enum IButtonValue : uint32_t;
struct IButton;
struct IEvent;
typedef std::shared_ptr<class IShortcut_t> IShortcut; ///< encapsulated shortcut instance
typedef std::shared_ptr<class Input_t> Input;         ///< encapsulated input context instance

/**@}*/

/**
 * @defgroup context  context module
 * @{
 */

enum CCursor : uint8_t;
typedef std::shared_ptr<class Context_t> Context; ///< encapsulated UI context instance

/**@}*/

/**
 * @defgroup widget  widget module
 * @{
 */

enum TAnchor : uint8_t;
enum TLayout : uint8_t;
enum TUnit : uint8_t;
enum WInputMode : uint8_t;
enum WVerticalAlign : uint8_t;
struct TDimension;
struct Transform;
typedef Vec2<struct TDimension> TVec2;          ///< 2-component vector of transform dimensions
typedef std::shared_ptr<class Widget_t> Widget; ///< encapsulated base widget instance

/**@}*/

/**
 * @defgroup metrics  metrics module
 * @{
 */

enum MType : int8_t;
typedef std::shared_ptr<class Metrics_t> Metrics; ///< encapsulated metrics manager instance

/**@}*/

/**
 * @defgroup metrics  metrics module
 * @{
 */

typedef std::shared_ptr<class Audio_t> Audio; ///< encapsulated audio manager instance

/**@}*/

/**
 * @defgroup screenplay  screenplay scripting module
 * @{
 */

enum SArgumentType : uint8_t;
struct SConstructorArgument;
typedef std::shared_ptr<class ScreenplayLoader_t> ScreenplayLoader;

/**@} */

#define RAIL_NEVER(cond, report)             \
    if (cond)                                \
    {                                        \
        printf("rail error: " #report "\n"); \
        exit(-1);                            \
    }

#if RAIL_SAFETY_OFF
#define RAIL_CHECK(cond, report) ;
#else
#define RAIL_CHECK(cond, report) \
    if (cond) { printf("rail error: " #report "\n"); }
#endif

} // namespace rail
