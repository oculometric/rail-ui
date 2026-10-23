#include "../art/generated/demo_slice.hpp"
#include "../art/generated/font_IBM_VGA.hpp"
#include "../inc/rendering.hpp"

#include <fstream>
#include <iostream>

int main()
{
    try
    {
        auto c = rgk::Context_t::create();
        c->setTitle("RGK Test Window");
        c->setSize({ 640, 480 });
        c->setClearColour({ 1, 0, 1 });

        auto p1      = c->createPrimitive();
        auto p2      = c->createPrimitive();
        p2->position = { 100, 20 };
        p2->size     = { 100, 100 };

        rgk::Texture t = c->createTexture();
        t->upload(demo_slice_data, 24, 24);
        c->makeSlicebox(p2, rgk::BORDERS_BOTTOM | rgk::BORDERS_LEFT, { 0.8, 0.8, 0.8, 1.0 }, t);

        rgk::Texture ibm_atlas = c->createTexture();
        ibm_atlas->upload(font_IBM_VGA_data, 320, 144);
        rgk::GridAtlasDesc ibm_atlas_desc = {
            { 10, 18 },
            {  8, 16 },
            {  1,  1 }
        };
        auto p3      = c->createPrimitive();
        p3->size     = { 92, 500 };
        p3->position = { 104, 24 };
        c->makeText(p3,
            "The quick brown fox jumps over the lazy dog!?@#$%^&*()-=_+[];:'\",.<>/?\\|~`1234567890",
            { 0, 0, 0, 1 },
            rgk::TextFormat{ 16.0f, rgk::ALIGN_CENTER, rgk::TEXT_FLAGS_WRAP | rgk::TEXT_FLAGS_ITALIC },
            ibm_atlas, ibm_atlas_desc);

        auto p4      = c->createPrimitive();
        p4->position = { 0, 232 };
        p4->size     = { 640, 480 };
        c->makeText(p4, "Hello, World!\n\nthis is the RGK toolkit\nmade by cassette <3",
            { 1.0f, 0.6f, 0.0f, 1.0f }, { 0.008f, 0.016f, 0.078f, 1.0f },
            rgk::TextFormat{ 32.0f, rgk::ALIGN_CENTER, rgk::TEXT_FLAGS_NONE, 0.0f, 0.0f }, ibm_atlas, ibm_atlas_desc);

        while (true) c->present();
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