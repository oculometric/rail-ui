// #include "../art/generated/adelphe_floreal_bold.hpp"
// #include "../art/generated/adelphe_floreal_regular.hpp"
#include "../art/generated/font_IBM_VGA.hpp"
#include "../art/generated/icon.hpp"
// // #include "../art/generated/roboto_mono_bold.hpp"
// // #include "../art/generated/roboto_mono_regular.hpp"
// #include "../art/generated/line.hpp"
// #include "../art/generated/slice_a.hpp"
// #include "../art/generated/slice_b.hpp"
// #include "../art/generated/slice_c.hpp"
#include "../inc/rgk.hpp"

#include <chrono>
#include <cstring>
#include <fstream>
#include <iostream>

int main()
{
    try
    {
        auto c = rgk::Context_t::create(false);
        c->setTitle("RGK Test Window");
        c->setSize({ 640, 480 });
        c->getGraphics()->setClearColour({ 0.8f, 0.8f, 0.8f });
        c->setCursor(rgk::CURSOR_HAND);
        c->setAspectRatioLock(4, 3);
        c->setIcon(icon_data, 128, 128);

        // std::vector<unsigned char> combined_slice_atlas;
        // combined_slice_atlas.resize(24 * 24 * 4 * 3);
        // memcpy(combined_slice_atlas.data(), slice_a_data, 24 * 24 * 4);
        // memcpy(combined_slice_atlas.data() + (24 * 24 * 4 * 1), slice_b_data, 24 * 24 * 4);
        // memcpy(combined_slice_atlas.data() + (24 * 24 * 4 * 2), slice_c_data, 24 * 24 * 4);

        // rgk::Texture slice_atlas = c->getGraphics()->createTexture();
        // slice_atlas->upload(combined_slice_atlas.data(), 24, 24, 3);
        // rgk::Texture ibm_atlas = c->getGraphics()->createTexture();
        // ibm_atlas->upload(font_IBM_VGA_data, 320, 144);
        rgk::GridAtlasDesc default_atlas_desc = {
            { 10, 18 },
            {  8, 16 },
            {  1,  1 }
        };

        // rgk::GridAtlasDesc default_atlas_desc = {
        //     { 16, 28 },
        //     { 14, 24 },
        //     {  1,  2 }
        // };
        rgk::Texture bunny = c->getGraphics()->createTexture();
        bunny->upload(icon_data, 128, 128);
        // rgk::Texture line_atlas = c->getGraphics()->createTexture();
        // line_atlas->upload(line_data, 24, 24);
        // rgk::Texture adelphe_atlas_reg = c->getGraphics()->createTexture();
        // adelphe_atlas_reg->upload(adelphe_floreal_regular_data, 1024, 1024);
        // rgk::Texture adelphe_atlas_bol = c->getGraphics()->createTexture();
        // adelphe_atlas_bol->upload(adelphe_floreal_bold_data, 1024, 1024);
        // rgk::GridAtlasDesc adelphe_atlas_desc = {
        //     { 64, 64 },
        //     { 62, 62 },
        //     {  1,  1 }
        // };
        // rgk::Texture roboto_atlas_reg = c->getGraphics()->createTexture();
        // roboto_atlas_reg->upload(roboto_mono_regular_data, 704, 1248);
        // rgk::Texture roboto_atlas_bol = c->getGraphics()->createTexture();
        // roboto_atlas_bol->upload(roboto_mono_bold_data, 704, 1248);
        // rgk::GridAtlasDesc roboto_atlas_desc = {
        //     { 44, 78 },
        //     { 42, 76 },
        //     {  1,  1 }
        // };

        auto s1      = c->getGraphics()->createPrimitive();
        auto t1      = c->getGraphics()->createPrimitive();
        auto s2      = c->getGraphics()->createPrimitive();
        auto t2      = c->getGraphics()->createPrimitive();
        s1->position = { 200, 20 };
        s1->size     = { 100, 24 };
        rgk::makeSlicebox(s1, rgk::BORDERS_ALL, { 1.0f, 1.0f, 1.0f, 1.0f },
            c->getGraphics()->getDefaultSliceAtlas(), 0);
        t1->position = { 204, 24 };
        t1->size     = { 92, 16 };
        rgk::makeText(t1, "unpressed", { 0, 0, 0, 1 }, rgk::TextFormat{ 16.0f, rgk::ALIGN_CENTER },
            c->getGraphics()->getDefaultFontAtlas(), default_atlas_desc);
        s2->position = { 300, 20 };
        s2->size     = { 100, 24 };
        rgk::makeSlicebox(s2, rgk::BORDERS_ALL, { 1.0f, 1.0f, 1.0f, 1.0f },
            c->getGraphics()->getDefaultSliceAtlas(), 1);
        t2->position = { 304, 24 };
        t2->size     = { 92, 16 };
        rgk::makeText(t2, "pressed", { 0, 0, 0, 1 }, rgk::TextFormat{ 16.0f, rgk::ALIGN_CENTER },
            c->getGraphics()->getDefaultFontAtlas(), default_atlas_desc);

        auto b1      = c->getGraphics()->createPrimitive();
        b1->position = { 190, 10 };
        b1->size     = { 220, 44 };
        rgk::makeSlicebox(b1, c->getGraphics()->getDefaultSliceAtlas(), 2);

        b1->commitOrdering();
        s1->commitOrdering();
        t1->commitOrdering();
        s2->commitOrdering();
        t2->commitOrdering();

        auto p3      = c->getGraphics()->createPrimitive();
        p3->size     = { 92, 500 };
        p3->position = { 10, 24 };
        rgk::makeText(p3,
            "The quick brown fox jumps over the lazy dog!?@#$%^&*()-=_+[];:'\",.<>/?\\|~`1234567890",
            { 0, 0, 0, 1 },
            rgk::TextFormat{ 16.0f, rgk::ALIGN_CENTER, rgk::TEXT_FLAGS_WRAP | rgk::TEXT_FLAGS_ITALIC },
            c->getGraphics()->getDefaultFontAtlas(), default_atlas_desc);

        auto p4      = c->getGraphics()->createPrimitive();
        p4->position = { 0, 232 };
        p4->size     = { 640, 480 };
        rgk::makeText(p4, "Hello, World!\n\nthis is the RGK toolkit\nmade by cassette <3",
            { 1.0f, 0.6f, 0.0f, 1.0f }, { 0.008f, 0.016f, 0.078f, 1.0f },
            rgk::TextFormat{ 32.0f, rgk::ALIGN_CENTER, rgk::TEXT_FLAGS_UNDERLINE, 0.0f, 0.0f },
            c->getGraphics()->getDefaultFontAtlas(), default_atlas_desc);

        auto i1      = c->getGraphics()->createPrimitive();
        i1->position = { 200, 50 };
        i1->size     = { 128, 128 };
        rgk::makeImage(i1, bunny);

        auto line      = c->getGraphics()->createPrimitive();
        line->position = { 0, 0 };
        line->size     = { 1, 1 };
        rgk::makeLine(line, { 10, 10 }, { 100, 150 }, { 0, 1, 0, 1 }, 3.0f);

        float colour_scroll = 0.8f;
        c->setUpdateCallback(
            [&]()
            {
                float t =
                    static_cast<float>(
                        (std::chrono::system_clock::now().time_since_epoch().count() / 1000) & 0xFFFFFFFF) /
                    200000.0f;
                rgk::makeImage(i1, { 0.5f * std::sin(t) + 0.5f, 0.5f * std::cos(t / 2.0f) + 0.5f, 1, 1 },
                    bunny);

                if (c->getInput()->isButtonDown(rgk::MOUSE_LEFT))
                    c->writeClipboard("big balls test string");

                colour_scroll += c->getInput()->getScrollDelta() * 0.05f;
                colour_scroll = std::clamp(colour_scroll, 0.0f, 1.0f);
                c->getGraphics()->setClearColour({ colour_scroll, colour_scroll, colour_scroll });

                static bool complexity_view = false;
                if (c->getInput()->wasButtonReleased(static_cast<rgk::InputButton>('D')).isValid())
                    c->getGraphics()->setShowComplexityView(complexity_view = !complexity_view);
                rgk::makeLine(line, { 10, 10 }, c->getInput()->getMousePosition(), { 0, 0, 0, 1 }, 3.0f);
                c->getInput()->clearQueue();

                std::cout << c->getMetrics()->getSummary() << std::endl;
            });
        c->start();

        s1.reset();
        t1.reset();
        s2.reset();
        t2.reset();
        b1.reset();
        i1.reset();
        p3.reset();
        p4.reset();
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
