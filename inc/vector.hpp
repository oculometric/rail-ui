#pragma once

#include "rgk_fwd.hpp"

#include <math.h>

namespace rgk
{

///< @cond

inline float sqrt(float f)
{
#if _WIN32
    return ::sqrt(f);
#else
    return std::sqrt(f);
#endif
}

inline float abs(float f) { return std::abs(f); }

inline float round(float f)
{
#if _WIN32
    return ::round(f);
#else
    return std::round(f);
#endif
}

inline float floor(float f)
{
#if _WIN32
    return ::floor(f);
#else
    return std::floor(f);
#endif
}

inline float ceil(float f)
{
#if _WIN32
    return ::ceil(f);
#else
    return std::ceil(f);
#endif
}

inline float min(float a, float b) { return std::min(a, b); }

inline float max(float a, float b) { return std::max(a, b); }

template<typename T> struct Vec2
{
    union
    {
        T x;
        T u;
    };

    union
    {
        T y;
        T v;
    };

    inline constexpr Vec2() : x(0), y(0) {}
    inline constexpr Vec2(T _x, T _y) : x(_x), y(_y) {}
    template<typename S> inline Vec2(Vec2<S> other)
    {
        x = static_cast<T>(other.x);
        y = static_cast<T>(other.y);
    }
    inline constexpr Vec2(const Vec2& other)
    {
        x = other.x;
        y = other.y;
    }

    inline Vec2& operator=(const Vec2& other)
    {
        x = other.x;
        y = other.y;
        return *this;
    }
    inline constexpr Vec2 operator+(const Vec2& other) const { return { x + other.x, y + other.y }; }
    inline Vec2& operator+=(const Vec2& other)
    {
        x += other.x;
        y += other.y;
        return *this;
    }
    inline constexpr Vec2 operator-(const Vec2& other) const { return { x - other.x, y - other.y }; }
    inline constexpr Vec2 operator-() const { return { -x, -y }; }
    inline Vec2& operator-=(const Vec2& other)
    {
        x -= other.x;
        y -= other.y;
        return *this;
    }
    inline constexpr Vec2 operator*(const Vec2& other) const { return { x * other.x, y * other.y }; }
    inline Vec2& operator*=(const Vec2& other)
    {
        x *= other.x;
        y *= other.y;
        return *this;
    }
    inline constexpr Vec2 operator/(const Vec2& other) const { return { x / other.x, y / other.y }; }
    inline Vec2& operator/=(const Vec2& other)
    {
        x /= other.x;
        y /= other.y;
        return *this;
    }
    inline constexpr Vec2 operator*(const T other) const { return { x * other, y * other }; }
    inline Vec2& operator*=(const T other)
    {
        x *= other;
        y *= other;
        return *this;
    }
    inline constexpr Vec2 operator/(const T other) const { return { x / other, y / other }; }
    inline Vec2& operator/=(const T other)
    {
        x /= other;
        y /= other;
        return *this;
    }
    inline Vec2 min(const Vec2& other) { return { rgk::min(x, other.x), rgk::min(y, other.y) }; }
    inline Vec2 max(const Vec2& other) { return { rgk::max(x, other.x), rgk::max(y, other.y) }; }
    inline Vec2 clamp(const Vec2& minimum, const Vec2& maximum) { return min(maximum).max(minimum); }
    inline Vec2 abs() { return { rgk::abs(x), rgk::abs(y) }; }
    inline T length() { return rgk::sqrt((x * x) + (y * y)); }
    inline Vec2 normalise() { return FVec2{ x, y } / length(); }
    inline bool operator==(const Vec2& other) const { return (*this - other).length() <= 0; }
    inline bool operator!=(const Vec2& other) const { return !(*this == other); }
    inline Vec2 round() { return Vec2{ rgk::round(x), rgk::round(y) }; }
};

template<typename T> struct Vec3
{
    union
    {
        T x;
        T r;
    };

    union
    {
        T y;
        T g;
    };

    union
    {
        T z;
        T b;
    };

    inline constexpr Vec3() : x(0), y(0), z(0) {}
    inline constexpr Vec3(T _x, T _y, T _z) : x(_x), y(_y), z(_z) {}
    template<typename S> inline Vec3(Vec3<S> other)
    {
        x = static_cast<T>(other.x);
        y = static_cast<T>(other.y);
        z = static_cast<T>(other.z);
    }
    inline constexpr Vec3(const Vec3& other)
    {
        x = other.x;
        y = other.y;
        z = other.z;
    }

    inline Vec3& operator=(const Vec3& other)
    {
        x = other.x;
        y = other.y;
        z = other.z;
        return *this;
    }
    inline constexpr Vec3 operator+(const Vec3& other) const
    { return { x + other.x, y + other.y, z + other.z }; }
    inline Vec3& operator+=(const Vec3& other)
    {
        x += other.x;
        y += other.y;
        z += other.z;
        return *this;
    }
    inline constexpr Vec3 operator-(const Vec3& other) const
    { return { x - other.x, y - other.y, z - other.z }; }
    inline Vec3& operator-=(const Vec3& other)
    {
        x -= other.x;
        y -= other.y;
        z -= other.z;
        return *this;
    }
    inline constexpr Vec3 operator*(const Vec3& other) const
    { return { x * other.x, y * other.y, z * other.z }; }
    inline Vec3& operator*=(const Vec3& other)
    {
        x *= other.x;
        y *= other.y;
        z *= other.z;
        return *this;
    }
    inline constexpr Vec3 operator/(const Vec3& other) const
    { return { x / other.x, y / other.y, z / other.z }; }
    inline Vec3& operator/=(const Vec3& other)
    {
        x /= other.x;
        y /= other.y;
        z /= other.z;
        return *this;
    }
    inline constexpr Vec3 operator*(const T other) const { return { x * other, y * other, z * other }; }
    inline Vec3& operator*=(const T other)
    {
        x *= other;
        y *= other;
        z *= other;
        return *this;
    }
    inline constexpr Vec3 operator/(const T other) const { return { x / other, y / other, z / other }; }
    inline Vec3& operator/=(const T other)
    {
        x /= other;
        y /= other;
        z /= other;
        return *this;
    }
    inline Vec3 min(const Vec3& other)
    { return { rgk::min(x, other.x), rgk::min(y, other.y), rgk::min(z, other.z) }; }
    inline Vec3 max(const Vec3& other)
    { return { rgk::max(x, other.x), rgk::max(y, other.y), rgk::max(z, other.z) }; }
    inline Vec3 clamp(const Vec3& minimum, const Vec3& maximum) { return min(maximum).max(minimum); }
    inline Vec3 abs() { return { rgk::abs(x), rgk::abs(y), rgk::abs(z) }; }
    inline bool operator==(const Vec3& other) const { return (*this - other).length() <= 0; }
    inline bool operator!=(const Vec3& other) const { return !(*this == other); }
};

template<typename T> struct Vec4
{
    union
    {
        T x;
        T r;
    };

    union
    {
        T y;
        T g;
    };

    union
    {
        T z;
        T b;
    };

    union
    {
        T w;
        T a;
    };

    inline constexpr Vec4() : x(0), y(0), z(0), w(0) {}
    inline constexpr Vec4(T _x, T _y, T _z, T _w) : x(_x), y(_y), z(_z), w(_w) {}
    inline constexpr Vec4(Vec2<T> xy, Vec2<T> zw) : x(xy.x), y(xy.y), z(zw.x), w(zw.y) {}
    template<typename S> inline Vec4(Vec4<S> other)
    {
        x = static_cast<T>(other.x);
        y = static_cast<T>(other.y);
        z = static_cast<T>(other.z);
        w = static_cast<T>(other.w);
    }
    inline constexpr Vec4(const Vec4& other)
    {
        x = other.x;
        y = other.y;
        z = other.z;
        w = other.w;
    }

    inline Vec4& operator=(const Vec4& other)
    {
        x = other.x;
        y = other.y;
        z = other.z;
        w = other.w;
        return *this;
    }
    inline constexpr Vec4 operator+(const Vec4& other) const
    { return { x + other.x, y + other.y, z + other.z, w + other.w }; }
    inline Vec4& operator+=(const Vec4& other)
    {
        x += other.x;
        y += other.y;
        z += other.z;
        w += other.w;
        return *this;
    }
    inline constexpr Vec4 operator-(const Vec4& other) const
    { return { x - other.x, y - other.y, z - other.z, w - other.w }; }
    inline Vec4& operator-=(const Vec4& other)
    {
        x -= other.x;
        y -= other.y;
        z -= other.z;
        w -= other.w;
        return *this;
    }
    inline constexpr Vec4 operator*(const Vec4& other) const
    { return { x * other.x, y * other.y, z * other.z, w * other.w }; }
    inline Vec4& operator*=(const Vec4& other)
    {
        x *= other.x;
        y *= other.y;
        z *= other.z;
        w *= other.w;
        return *this;
    }
    inline constexpr Vec4 operator/(const Vec4& other) const
    { return { x / other.x, y / other.y, z / other.z, w / other.w }; }
    inline Vec4& operator/=(const Vec4& other)
    {
        x /= other.x;
        y /= other.y;
        z /= other.z;
        w /= other.w;
        return *this;
    }
    inline constexpr Vec4 operator*(const T other) const
    { return { x * other, y * other, z * other, w * other }; }
    inline Vec4& operator*=(const T other)
    {
        x *= other;
        y *= other;
        z *= other;
        w *= other;
        return *this;
    }
    inline constexpr Vec4 operator/(const T other) const
    { return { x / other, y / other, z / other, w / other }; }
    inline Vec4& operator/=(const T other)
    {
        x /= other;
        y /= other;
        z /= other;
        w /= other;
        return *this;
    }
    inline Vec4 min(const Vec4& other)
    { return { rgk::min(x, other.x), rgk::min(y, other.y), rgk::min(z, other.z), rgk::min(w, other.w) }; }
    inline Vec4 max(const Vec4& other)
    { return { rgk::max(x, other.x), rgk::max(y, other.y), rgk::max(z, other.z), rgk::max(w, other.w) }; }
    inline Vec4 clamp(const Vec4& minimum, const Vec4& maximum) { return min(maximum).max(minimum); }
    inline Vec4 abs() { return { rgk::abs(x), rgk::abs(y), rgk::abs(z), rgk::abs(w) }; }

    inline Vec2<T> xy() { return { x, y }; }
    inline Vec2<T> xy(Vec2<T> v)
    {
        x = v.x;
        y = v.y;
        return v;
    }
    inline Vec2<T> yz() { return { y, z }; }
    inline Vec2<T> yz(Vec2<T> v)
    {
        y = v.x;
        z = v.y;
        return v;
    }
    inline Vec2<T> zw() { return { z, w }; }
    inline Vec2<T> zw(Vec2<T> v)
    {
        z = v.x;
        w = v.y;
        return v;
    }
    inline T length() { return rgk::sqrt((x * x) + (y * y) + (z * z) + (w * w)); }
    inline bool operator==(const Vec4& other) const { return (*this - other).length() <= 0; }
    inline bool operator!=(const Vec4& other) const { return !(*this == other); }
};

inline bool isPointInsideRect(const FVec2& point, const FVec2& rect_base, const FVec2& rect_size)
{
    return (point.x >= rect_base.x && point.y >= rect_base.y && point.x < rect_base.x + rect_size.x &&
            point.y < rect_base.y + rect_size.y);
}

inline bool doesIntersect(const FVec2& rect_a_base, const FVec2& rect_a_size, const FVec2& rect_b_base,
    const FVec2& rect_b_size)
{
    FVec2 rect_a_far = rect_a_base + rect_a_size;
    FVec2 rect_b_far = rect_b_base + rect_b_size;
    if (rect_a_base.x >= rect_b_far.x || rect_b_base.x >= rect_a_far.x || rect_a_base.y >= rect_b_far.y ||
        rect_b_base.y >= rect_a_far.y)
        return false;

    return true;
}

///< @endcond

} // namespace rgk
