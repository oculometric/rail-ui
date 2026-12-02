// #include "../art/generated/icon.hpp"
#include "../inc/rgk.hpp"

#include <chrono>
#include <cstring>
#include <fstream>
#include <iostream>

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
    inline constexpr VecN(std::initializer_list<data_type> values)
    {
        size_t i = 0;
        for (auto v : values)
        {
            if (i >= data_num) break;
            (*this)[i++] = v;
        }
    }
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
        for (size_t i = 0; i < data_num; ++i) result[i] = rgk::min((*this)[i], other[i]);
        return result;
    }
    inline result_type min(const data_type& other) const
    {
        result_type result;
        for (size_t i = 0; i < data_num; ++i) result[i] = rgk::min((*this)[i], other);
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
        for (size_t i = 0; i < data_num; ++i) result[i] = rgk::max((*this)[i], other[i]);
        return result;
    }
    inline result_type max(const data_type& other) const
    {
        result_type result;
        for (size_t i = 0; i < data_num; ++i) result[i] = rgk::max((*this)[i], other);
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
        for (size_t i = 0; i < data_num; ++i) result[i] = rgk::abs((*this)[i]);
        return result;
    }
    inline data_type length_sq() const
    {
        data_type result = 0;
        for (size_t i = 0; i < data_num; ++i) result += (*this)[i] * (*this)[i];
        return result;
    }
    inline data_type length() const { return rgk::sqrt(length_sq()); }
    inline result_type normal() const { return *this / length(); }
    inline result_type round() const
    {
        result_type result;
        for (size_t i = 0; i < data_num; ++i) result[i] = rgk::round((*this)[i]);
        return result;
    }
    inline result_type floor() const
    {
        result_type result;
        for (size_t i = 0; i < data_num; ++i) result[i] = rgk::floor((*this)[i]);
        return result;
    }
    inline result_type ceil() const
    {
        result_type result;
        for (size_t i = 0; i < data_num; ++i) result[i] = rgk::ceil((*this)[i]);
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

template<typename T, unsigned int N, typename R>
std::ostream& operator<<(std::ostream& os, const VecN<T, N, R>& v)
{
    os << "(" << v[0];
    for (size_t i = 1; i < N; ++i) os << ", " << v[i];
    os << ")";
    return os;
}

template<typename T> struct Vec2Test : public VecN<T, 2, Vec2Test<T>>
{
    using VecN<T, 2, Vec2Test<T>>::VecN;

    union
    { T x, u; };
    union
    { T y, v; };

    inline constexpr Vec2Test() : x(0), y(0) {}
};

constexpr size_t tmp2 = sizeof(Vec2Test<float>);

static void testFunc()
{
    const Vec2Test<int> i1       = { 10, 9 };
    const Vec2Test<float> i_to_f = i1;
    const Vec2Test<float> v1     = { 2, 3 };
    const Vec2Test<float> v2     = { 6, 7 };

    Vec2Test<float> result = v1 + v2;
    result += v2;
    result -= v1;
    result = -result;
    result = result.normal();
    result = result.abs();
    result += 1.0f;

    float t = Vec2Test<float>{ 1, 1 }.dot({ 0.5, 1 });

    std::cout << result.x << ", " << result.y << std::endl;
    std::cout << result << std::endl;
}

int main()
{
    testFunc();

    try
    {
        auto c = rgk::Context_t::create(false);
        c->setTitle("my window");
        c->setSize({ 640, 480 });
        c->getGraphics()->setClearColour({ 0.8f, 0.8f, 0.8f });
        c->setAspectRatioLock(4, 3);
        // c->setIcon(icon_data, 128, 128);
        c->setRefreshRateLimit(10.0f);

        // rgk::Texture bunny = c->getGraphics()->createTexture();
        // bunny->upload(icon_data, 128, 128);
        // rgk::makeImage(i1, bunny);

        // rgk::makeSlicebox(b1, c->getGraphics()->getDefaultSliceAtlas(), 2);

        // rgk::makeText(p3,
        //     "The quick brown fox jumps over the lazy dog!?@#$%^&*()-=_+[];:'\",.<>/?\\|~`1234567890",
        //     { 0, 0, 0, 1 },
        //     rgk::TextFormat{ 16.0f, rgk::ALIGN_CENTER, rgk::TEXT_FLAGS_WRAP | rgk::TEXT_FLAGS_ITALIC },
        //     c->getGraphics()->getDefaultFontAtlas());

        // rgk::makeText(p4, "Hello, World!\n\nthis is the RGK toolkit\nmade by cassette <3",
        //     { 1.0f, 0.6f, 0.0f, 1.0f }, { 0.008f, 0.016f, 0.078f, 1.0f },
        //     rgk::TextFormat{ 32.0f, rgk::ALIGN_CENTER, rgk::TEXT_FLAGS_UNDERLINE, 0.0f, 0.0f },
        //     c->getGraphics()->getDefaultFontAtlas());

        bool complexity_view = false;
        bool pixel_perfect   = false;

        rgk::Shortcut s = c->getInput()->createShortcut();
        s->configure('Q', rgk::MODIFIER_CTRL | rgk::MODIFIER_SHIFT,
            [&]()
            {
                std::cout << "goodbye!" << std::endl;
                c->requestClose();
            });

        rgk::Shortcut s2 = c->getInput()->createShortcut();
        s->configure('d', rgk::MODIFIER_ALT,
            [&]() { c->getGraphics()->setShowComplexityView(complexity_view = !complexity_view); });

        rgk::Shortcut s3 = c->getInput()->createShortcut();
        s3->configure('P', rgk::MODIFIER_ALT,
            [&]() { c->getGraphics()->setEnablePixelPerfect(pixel_perfect = !pixel_perfect); });

        // rgk::Button b = c->createWidget<rgk::Button>();
        // b->getTransform().configure(rgk::pixels(50, 50), rgk::chars(20, 2));

        rgk::Button b0     = c->createWidget<rgk::Button>();
        b0->getTransform() = rgk::Transform::make(rgk::pixels(0, 0),
            { rgk::percent(50.0f), rgk::chars(10) }, rgk::ANCHOR_TOP_CENTER, rgk::ANCHOR_TOP_CENTER);

        rgk::Widget panel = c->createWidget<rgk::Widget>();
        panel->getTransform().configure(rgk::pixels(0, 0), rgk::chars(20, 8), rgk::ANCHOR_MIDDLE_RIGHT,
            rgk::ANCHOR_TOP_RIGHT);

        rgk::Button b3 = c->createWidget<rgk::Button>();
        b3->getTransform().setParent(panel);
        b3->getTransform().setSize(rgk::chars(20, 2));

        rgk::Button b4 = c->createWidget<rgk::Button>();
        b4->getTransform().setParent(panel);
        b4->getTransform().setSize(rgk::chars(20, 2));
        b4->getTransform().setPosition(rgk::chars(0, 2));

        rgk::Button b5 = c->createWidget<rgk::Button>();
        b5->getTransform().setParent(panel);
        b5->getTransform().setSize(rgk::chars(20, 2));
        b5->getTransform().setPosition(rgk::chars(0, 4));

        rgk::Button b6 = c->createWidget<rgk::Button>();
        b6->getTransform().setParent(b5);
        b6->getTransform().setSize(rgk::chars(10, 2));
        b6->getTransform().setPosition(rgk::chars(0, 1));

        rgk::Button b7 = c->createWidget<rgk::Button>();
        b7->getTransform().setParent(b5);
        b7->getTransform().setSize(rgk::chars(10, 2));
        b7->getTransform().setPosition(rgk::chars(10, 1));

        rgk::Button b2     = c->createWidget<rgk::Button>();
        b2->getTransform() = rgk::Transform::make(rgk::pixels(0, 0),
            { rgk::percent(50.0f), rgk::chars(10) }, rgk::ANCHOR_BOTTOM_CENTER, rgk::ANCHOR_BOTTOM_CENTER);

        rgk::Shortcut s4 = c->getInput()->createShortcut();
        bool a           = true;
        bool b           = true;
        bool cc          = true;
        s4->configure('A', rgk::MODIFIER_NONE, [&]() { panel->setEnabled(a = !a); });
        rgk::Shortcut s5 = c->getInput()->createShortcut();
        s5->configure('B', rgk::MODIFIER_NONE, [&]() { b3->setEnabled(b = !b); });
        rgk::Shortcut s6 = c->getInput()->createShortcut();
        s6->configure('C', rgk::MODIFIER_NONE, [&]() { panel->getParent()->setEnabled(cc = !cc); });

        // auto fake  = c->createWidget<float>();
        // auto fake2 = c->createWidget<std::shared_ptr<float>>();

        // for (size_t i = 0; i < 100; ++i)
        // {
        //     rgk::Button bn = c->createWidget<rgk::Button>();
        //     bn->getTransform().setSize(rgk::chars(8, 2));
        //     bn->getTransform().setPosition(rgk::chars(i * 2, i));
        // }

        rgk::Label l = c->createWidget<rgk::Label>();
        l->setText("Hello, World!");

        while (!c->isClosing())
        {
            c->update();

            std::cout.flush();
            printf("\033[%i;%iH", 0, 0);
            std::cout << c->getMetrics()->getSummary() << std::endl;
        }
    }
    catch (const std::exception& e)
    {
        std::cerr << e.what() << '\n';
        std::ofstream f("log.log");
        f << e.what() << '\n';
        f.close();
    }
    return 0;
}
