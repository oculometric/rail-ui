#pragma once

#include "rail_fwd.hpp"

#include <math.h>

namespace rail
{

///< @cond

template<typename T> inline T sqrt(T f)
{
#if _WIN32
    return static_cast<T>(::sqrt(f));
#else
    return static_cast<T>(std::sqrt(f));
#endif
}
template<typename T> inline T abs(T f) { return std::abs(f); }
template<typename T> inline T round(T f)
{
#if _WIN32
    return static_cast<T>(::round(f));
#else
    return std::round(f);
#endif
}
template<typename T> inline T floor(T f)
{
#if _WIN32
    return static_cast<T>(::floor(f));
#else
    return std::floor(f);
#endif
}
template<typename T> inline T ceil(T f)
{
#if _WIN32
    return static_cast<T>(::ceil(f));
#else
    return std::ceil(f);
#endif
}
template<typename T> inline T min(T a, T b) { return std::min(a, b); }
template<typename T> inline T max(T a, T b) { return std::max(a, b); }

template<typename T, unsigned int data_num, typename R> struct VecN
{
    using data_type   = T;
    using result_type = R;

    inline constexpr data_type operator[](size_t i) const
    { return (reinterpret_cast<const data_type*>(this))[i]; }
    inline constexpr data_type& operator[](size_t i) { return (reinterpret_cast<data_type*>(this))[i]; }

#pragma region constructors
    inline constexpr VecN()
    {
        static_assert(sizeof(result_type) == data_num * sizeof(data_type));
        static_assert(std::is_base_of_v<VecN, result_type>);
    }
    // inline VecN(const std::vector<data_type>& values)
    // {
    //     size_t i = 0;
    //     for (auto v : values)
    //     {
    //         if (i >= data_num) break;
    //         (*this)[i++] = v;
    //     }
    // }
    template<typename other_type> inline constexpr VecN(const other_type& other)
    {
        static_assert(std::is_base_of_v<
            VecN<typename other_type::data_type, data_num, typename other_type::result_type>, other_type>);
        for (size_t i = 0; i < data_num; ++i) (*this)[i] = static_cast<data_type>(other[i]);
    }
    inline constexpr VecN(const VecN& other)
    {
        for (size_t i = 0; i < data_num; ++i) (*this)[i] = other[i];
    }
    inline constexpr operator result_type() const { return *reinterpret_cast<result_type*>(this); }
    inline constexpr VecN& operator=(const VecN& other)
    {
        for (size_t i = 0; i < data_num; ++i) (*this)[i] = other[i];
        return *this;
    }
    inline constexpr VecN& operator=(const result_type& other)
    {
        for (size_t i = 0; i < data_num; ++i) (*this)[i] = other[i];
        return *this;
    }
#pragma endregion constructors

#pragma region arithmetic
    inline constexpr result_type operator+(const result_type& other) const
    {
        result_type result;
        for (size_t i = 0; i < data_num; ++i) result[i] = (*this)[i] + other[i];
        return result;
    }
    inline constexpr result_type& operator+=(const result_type& other)
    {
        for (size_t i = 0; i < data_num; ++i) (*this)[i] += other[i];
        return *reinterpret_cast<result_type*>(this);
    }
    inline constexpr result_type operator+(const data_type& other) const
    {
        result_type result;
        for (size_t i = 0; i < data_num; ++i) result[i] = (*this)[i] + other;
        return result;
    }
    inline constexpr result_type& operator+=(const data_type& other)
    {
        for (size_t i = 0; i < data_num; ++i) (*this)[i] += other;
        return *reinterpret_cast<result_type*>(this);
    }
    inline constexpr result_type operator-(const result_type& other) const
    {
        result_type result;
        for (size_t i = 0; i < data_num; ++i) result[i] = (*this)[i] - other[i];
        return result;
    }
    inline constexpr result_type& operator-=(const result_type& other)
    {
        for (size_t i = 0; i < data_num; ++i) (*this)[i] -= other[i];
        return *reinterpret_cast<result_type*>(this);
    }
    inline constexpr result_type operator-(const data_type& other) const
    {
        result_type result;
        for (size_t i = 0; i < data_num; ++i) result[i] = (*this)[i] - other;
        return result;
    }
    inline constexpr result_type& operator-=(const data_type& other)
    {
        for (size_t i = 0; i < data_num; ++i) (*this)[i] -= other;
        return *reinterpret_cast<result_type*>(this);
    }
    inline constexpr result_type operator-() const
    {
        result_type result;
        for (size_t i = 0; i < data_num; ++i) result[i] = -(*this)[i];
        return result;
    }
    inline constexpr result_type operator*(const result_type& other) const
    {
        result_type result;
        for (size_t i = 0; i < data_num; ++i) result[i] = (*this)[i] * other[i];
        return result;
    }
    inline constexpr result_type& operator*=(const result_type& other)
    {
        for (size_t i = 0; i < data_num; ++i) (*this)[i] *= other[i];
        return *reinterpret_cast<result_type*>(this);
    }
    inline constexpr result_type operator*(const data_type& other) const
    {
        result_type result;
        for (size_t i = 0; i < data_num; ++i) result[i] = (*this)[i] * other;
        return result;
    }
    inline constexpr result_type& operator*=(const data_type& other)
    {
        for (size_t i = 0; i < data_num; ++i) (*this)[i] *= other;
        return *reinterpret_cast<result_type*>(this);
    }
    inline constexpr result_type operator/(const result_type& other) const
    {
        result_type result;
        for (size_t i = 0; i < data_num; ++i) result[i] = (*this)[i] / other[i];
        return result;
    }
    inline constexpr result_type& operator/=(const result_type& other)
    {
        for (size_t i = 0; i < data_num; ++i) (*this)[i] /= other[i];
        return *reinterpret_cast<result_type*>(this);
    }
    inline constexpr result_type operator/(const data_type& other) const
    {
        result_type result;
        for (size_t i = 0; i < data_num; ++i) result[i] = (*this)[i] / other;
        return result;
    }
    inline constexpr result_type& operator/=(const data_type& other)
    {
        for (size_t i = 0; i < data_num; ++i) (*this)[i] /= other;
        return *reinterpret_cast<result_type*>(this);
    }
#pragma endregion arithmetic

#pragma region utility
    inline result_type min(const result_type& other) const
    {
        result_type result;
        for (size_t i = 0; i < data_num; ++i) result[i] = rail::min((*this)[i], other[i]);
        return result;
    }
    inline result_type min(const data_type& other) const
    {
        result_type result;
        for (size_t i = 0; i < data_num; ++i) result[i] = rail::min((*this)[i], other);
        return result;
    }
    inline data_type min() const
    {
        data_type m = (*this)[0];
        for (size_t i = 1; i < data_num; ++i)
            if ((*this)[i] < m) m = (*this)[i];
        return m;
    }
    inline result_type max(const result_type& other) const
    {
        result_type result;
        for (size_t i = 0; i < data_num; ++i) result[i] = rail::max((*this)[i], other[i]);
        return result;
    }
    inline result_type max(const data_type& other) const
    {
        result_type result;
        for (size_t i = 0; i < data_num; ++i) result[i] = rail::max((*this)[i], other);
        return result;
    }
    inline data_type max() const
    {
        data_type m = (*this)[0];
        for (size_t i = 1; i < data_num; ++i)
            if ((*this)[i] > m) m = (*this)[i];
        return m;
    }
    inline result_type clamp(const result_type& minimum, const result_type& maximum)
    { return min(maximum).max(minimum); }
    inline result_type clamp(const data_type& minimum, const data_type& maximum)
    { return min(maximum).max(minimum); }
    inline result_type abs() const
    {
        result_type result;
        for (size_t i = 0; i < data_num; ++i) result[i] = rail::abs((*this)[i]);
        return result;
    }
    inline data_type length_sq() const
    {
        data_type result = 0;
        for (size_t i = 0; i < data_num; ++i) result += (*this)[i] * (*this)[i];
        return result;
    }
    inline data_type length() const { return rail::sqrt(length_sq()); }
    inline result_type normal() const { return *this / length(); }
    inline result_type round() const
    {
        result_type result;
        for (size_t i = 0; i < data_num; ++i) result[i] = rail::round((*this)[i]);
        return result;
    }
    inline result_type floor() const
    {
        result_type result;
        for (size_t i = 0; i < data_num; ++i) result[i] = rail::floor((*this)[i]);
        return result;
    }
    inline result_type ceil() const
    {
        result_type result;
        for (size_t i = 0; i < data_num; ++i) result[i] = rail::ceil((*this)[i]);
        return result;
    }
    inline data_type dot(const result_type& other) const
    {
        data_type result = 0;
        for (size_t i = 0; i < data_num; ++i) result += (*this)[i] * other[i];
        return result;
    }
    // TODO: cross product
#pragma endregion utility

#pragma region comparative
    inline bool operator==(const result_type& other) const { return (*this - other).length() <= 0; }
    inline bool operator!=(const result_type& other) const { return !(*this == other); }
    inline bool operator<(const result_type& other) const
    {
        for (size_t i = 0; i < data_num; ++i)
        {
            if ((*this)[i] >= other[i]) return false;
        }
        return true;
    }
#pragma endregion comparative
};

// template<typename T, unsigned int N, typename R>
// std::ostream& operator<<(std::ostream& os, const VecN<T, N, R>& v)
// {
//     os << "(" << v[0];
//     for (size_t i = 1; i < N; ++i) os << ", " << v[i];
//     os << ")";
//     return os;
// }

template<typename T> struct Vec2 : public VecN<T, 2, Vec2<T>>
{
    using VecN<T, 2, Vec2<T>>::VecN;

    union
    { T x, u; };
    union
    { T y, v; };

    inline constexpr Vec2() : x(0), y(0) {}
    inline constexpr Vec2(T _x, T _y) : x(_x), y(_y) {}
};

template<typename T> struct Vec3 : public VecN<T, 3, Vec3<T>>
{
    using VecN<T, 3, Vec3<T>>::VecN;

    union
    { T x, r; };
    union
    { T y, g; };
    union
    { T z, b; };

    inline constexpr Vec3() : x(0), y(0), z(0) {}
    inline constexpr Vec3(T _x, T _y, T _z) : x(_x), y(_y), z(_z) {}
};

template<typename T> struct Vec4 : public VecN<T, 4, Vec4<T>>
{
    using VecN<T, 4, Vec4<T>>::VecN;

    union
    { T x, r; };
    union
    { T y, g; };
    union
    { T z, b; };
    union
    { T w, a; };

    inline constexpr Vec4() : x(0), y(0), z(0), w(0) {}
    inline constexpr Vec4(T _x, T _y, T _z, T _w) : x(_x), y(_y), z(_z), w(_w) {}
    inline constexpr Vec4(const Vec2<T>& xy, const Vec2<T>& zw) : x(xy.x), y(xy.y), z(zw.x), w(zw.y) {}

    inline Vec2<T> xy() const { return { x, y }; }
    inline Vec2<T> xy(Vec2<T> v)
    {
        x = v.x;
        y = v.y;
        return v;
    }
    inline Vec2<T> yz() const { return { y, z }; }
    inline Vec2<T> yz(Vec2<T> v)
    {
        y = v.x;
        z = v.y;
        return v;
    }
    inline Vec2<T> zw() const { return { z, w }; }
    inline Vec2<T> zw(Vec2<T> v)
    {
        z = v.x;
        w = v.y;
        return v;
    }
    inline Vec2<T> zy() const { return { z, y }; }
    inline Vec2<T> xw() const { return { x, w }; }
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

} // namespace rail
