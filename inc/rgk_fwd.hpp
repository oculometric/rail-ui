#pragma once

#include <cstdint>
#include <memory>

namespace rgk
{

template<typename T> struct Vec2;
template<typename T> struct Vec3;
template<typename T> struct Vec4;
typedef Vec2<int> IVec2;
typedef Vec2<float> FVec2;
typedef Vec3<float> FVec3;
typedef Vec4<float> FVec4;

typedef uint32_t APIObject;

/**
 * \defgroup graphics
 * @{
 */

enum TextureFlags : uint8_t;
typedef std::shared_ptr<class Texture_t> Texture;
struct Vertex;
typedef std::shared_ptr<class QuadMesh_t> Mesh;
enum PrimitiveModifyFlags : uint8_t;
typedef std::shared_ptr<class Primitive_t> Primitive;
enum BorderFlags : uint8_t;
enum Align : uint8_t;
enum TextFlags : uint8_t;
struct TextFormat;
struct Atlas;
typedef std::shared_ptr<class Graphics_t> Graphics;

/**@}*/

/**
 * \defgroup input
 * @{
 */

enum InputModifier : uint8_t;
enum InputButtonValue : uint32_t;
struct InputButton;
struct InputEvent;
typedef std::shared_ptr<class Shortcut_t> Shortcut;
typedef std::shared_ptr<class Input_t> Input;

/**@}*/

enum CursorShape : uint8_t;
typedef std::shared_ptr<class Context_t> Context;

enum TransformAnchor : uint8_t;
enum TransformArranger : uint8_t;
enum TransformUnit : uint8_t;
struct TransformDimension;
typedef Vec2<struct TransformDimension> TVec2;
struct Transform;
typedef std::shared_ptr<class Widget_t> Widget;

/**
 * \defgroup metrics
 * @{
 */

enum Metric : int8_t;
typedef std::shared_ptr<class Metrics_t> Metrics;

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
