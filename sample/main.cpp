#include "../art/generated/demo_slice.hpp"
#include "../art/generated/font_IBM_VGA.hpp"
#include "../art/generated/icon.hpp"
#include "../inc/context.hpp"
#include "../inc/graphics.hpp"

#include <fstream>
#include <iostream>

int main()
{
    try
    {
        auto c = rgk::Context_t::create(false);
        c->setTitle("RGK Test Window");
        c->setSize({ 640, 480 });
        c->getGraphics()->setClearColour({ 0.8, 0.8, 0.8 });
        c->setCursor(rgk::CURSOR_HAND);
        c->setAspectRatioLock(4, 3);
        c->setIcon(icon_data, 128, 128);

        auto p1      = c->getGraphics()->createPrimitive();
        auto p2      = c->getGraphics()->createPrimitive();
        p2->position = { 100, 20 };
        p2->size     = { 100, 100 };

        rgk::Texture t = c->getGraphics()->createTexture();
        t->upload(demo_slice_data, 24, 24);
        c->getGraphics()->makeSlicebox(p2, rgk::BORDERS_ALL, { 1.0, 1.0, 1.0, 1.0 }, t);

        rgk::Texture ibm_atlas = c->getGraphics()->createTexture();
        ibm_atlas->upload(font_IBM_VGA_data, 320, 144);
        rgk::GridAtlasDesc ibm_atlas_desc = {
            { 10, 18 },
            {  8, 16 },
            {  1,  1 }
        };
        auto p3      = c->getGraphics()->createPrimitive();
        p3->size     = { 92, 500 };
        p3->position = { 104, 24 };
        c->getGraphics()->makeText(p3,
            "The quick brown fox jumps over the lazy dog!?@#$%^&*()-=_+[];:'\",.<>/?\\|~`1234567890",
            { 0, 0, 0, 1 },
            rgk::TextFormat{ 16.0f, rgk::ALIGN_CENTER, rgk::TEXT_FLAGS_WRAP | rgk::TEXT_FLAGS_ITALIC },
            ibm_atlas, ibm_atlas_desc);

        auto p4      = c->getGraphics()->createPrimitive();
        p4->position = { 0, 232 };
        p4->size     = { 640, 480 };
        c->getGraphics()->makeText(p4, "Hello, World!\n\nthis is the RGK toolkit\nmade by cassette <3",
            { 1.0f, 0.6f, 0.0f, 1.0f }, { 0.008f, 0.016f, 0.078f, 1.0f },
            rgk::TextFormat{ 32.0f, rgk::ALIGN_CENTER, rgk::TEXT_FLAGS_UNDERLINE, 0.0f, 0.0f }, ibm_atlas,
            ibm_atlas_desc);

        c->start();

        t.reset();
        ibm_atlas.reset();
        p1.reset();
        p2.reset();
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