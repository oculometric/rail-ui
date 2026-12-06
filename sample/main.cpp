// #include "../art/generated/icon.hpp"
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
        c->setTitle("my window");
        c->setSize({ 640, 480 });
        c->getGraphics()->setClearColour({ 0.8f, 0.8f, 0.8f });
        c->setAspectRatioLock(4, 3);
        // c->setIcon(icon_data, 128, 128);
        // c->setRefreshRateLimit(10.0f);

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

            // std::cout.flush();
            // printf("\033[%i;%iH", 0, 0);
            // std::cout << c->getMetrics()->getSummary() << std::endl;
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
