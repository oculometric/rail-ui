// #include "../art/generated/icon.hpp"
#include "../inc/rail.hpp"

#include <chrono>
#include <cstring>
#include <fstream>
#include <iostream>

const char* demo_screenplay = R"(
Widget optionalIdentifier(argName1: "arg", argName2: -2.5, argName3: <1, 2, 3>)
{
    // comment
    // this transform formatting indicates position and size mode, with specified anchor and pivot
    Button [<0, 0>, <10, 10>, TOPLEFT, MIDDLECENTER] child();
    // alternatively you can shorten it to this
    Label [<0, 0>, <10, 10>] child2(gabagoop: 4, scrimble: -4, float: 4.45);
    // if you want anchor-offset mode, that's written like this
    // you notice that the transform, identifier, and arguments can appear in any order
    // the only required elements are the type and the argument brackets
    Button [TOPLEFT, <0, 0>, BOTTOMRIGHT,/*this little comment*/<10, 10>] ();
    ;
    ;
    /* those vector components can also be specified as <3c, 5c> to
    indicate characters or <50%, 10%> for percentage (can be mixed and matched!) */
    Button finalbut();
};
)";

const char* test_screenplay = R"(
    // TODO: this requires writing
)";

rail::Button b0;

int main()
{
    try
    {
        auto c = rail::initialise(false);
        c->setTitle("my window");
        c->setSize({ 640, 480 });
        c->getGraphics()->setClearColour({ 0.8f, 0.8f, 0.8f });
        c->setAspectRatioLock(4, 3);
        // c->setIcon(icon_data, 128, 128);
        c->setRefreshRateLimit(12.0f);

        auto loader = c->createLoader();
        loader->loadTreeFromString(demo_screenplay);

        // rail::GTexture bunny = c->getGraphics()->createTexture();
        // bunny->upload(icon_data, 128, 128);
        // rail::makeImage(i1, bunny);

        // rail::makeSlicebox(b1, c->getGraphics()->getDefaultSliceAtlas(), 2);

        // rail::makeText(p3,
        //     "The quick brown fox jumps over the lazy dog!?@#$%^&*()-=_+[];:'\",.<>/?\\|~`1234567890",
        //     { 0, 0, 0, 1 },
        //     rail::GTextFormat{ 16.0f, rail::ALIGN_CENTER, rail::TEXT_FLAG_WRAP | rail::TEXT_FLAG_ITALIC
        //     }, c->getGraphics()->getDefaultFontAtlas());

        // rail::makeText(p4, "Hello, World!\n\nthis is the RAIL toolkit\nmade by cassette <3",
        //     { 1.0f, 0.6f, 0.0f, 1.0f }, { 0.008f, 0.016f, 0.078f, 1.0f },
        //     rail::GTextFormat{ 32.0f, rail::ALIGN_CENTER, rail::TEXT_FLAG_UNDERLINE, 0.0f, 0.0f },
        //     c->getGraphics()->getDefaultFontAtlas());

        bool complexity_view = false;
        bool pixel_perfect   = false;

        rail::IShortcut s = c->getInput()->createShortcut();
        s->configure('Q', rail::MODIFIER_CTRL | rail::MODIFIER_SHIFT,
            [&]()
            {
                std::cout << "goodbye!" << std::endl;
                c->requestClose();
            });

        rail::IShortcut s2 = c->getInput()->createShortcut();
        s->configure('d', rail::MODIFIER_ALT,
            [&]() { c->getGraphics()->setShowComplexityView(complexity_view = !complexity_view); });

        rail::IShortcut s3 = c->getInput()->createShortcut();
        s3->configure('P', rail::MODIFIER_ALT,
            [&]() { c->getGraphics()->setEnablePixelPerfect(pixel_perfect = !pixel_perfect); });

        // rail::Button b = c->createWidget<rail::Button>();
        // b->getTransform().configure(rail::pixels(50, 50), rail::chars(20, 2));

        b0                 = c->createWidget<rail::Button>();
        b0->getTransform() = rail::Transform::make(rail::pixels(0, 0),
            { rail::percent(50.0f), rail::pixels(100) }, rail::ANCHOR_TOP_CENTER, rail::ANCHOR_TOP_CENTER);
        b0->setText("add a new button");
        b0->setCallback(
            []()
            {
                rail::FVec2 offset = { 10, 10 };
                if (b0->countChildren() > 0)
                {
                    offset += b0->getChild(b0->countChildren() - 1)->getTransform().getEvaluatedPosition();
                }
                rail::Button b_temp = b0->getContext()->createWidget<rail::Button>();
                b_temp->setText("i am a button");
                b_temp->setParent(b0);
                b_temp->getTransform().setPosition(pixels(offset));
                b_temp->getTransform().setSize(rail::chars(16, 2));
            });

        rail::Widget panel = c->createWidget<rail::Widget>();
        panel->getTransform().configure(rail::pixels(0, 0), rail::chars(20, 8), rail::ANCHOR_MIDDLE_RIGHT,
            rail::ANCHOR_TOP_RIGHT);

        rail::Button b3 = c->createWidget<rail::Button>();
        b3->getTransform().setParent(panel);
        b3->getTransform().setSize(rail::chars(20, 2));

        rail::Button b4 = c->createWidget<rail::Button>();
        b4->getTransform().setParent(panel);
        b4->getTransform().setSize(rail::chars(20, 2));
        b4->getTransform().setPosition(rail::chars(0, 2));

        rail::Button b5 = c->createWidget<rail::Button>();
        b5->getTransform().setParent(panel);
        b5->getTransform().setSize(rail::chars(20, 2));
        b5->getTransform().setPosition(rail::chars(0, 4));

        rail::Button b6 = c->createWidget<rail::Button>();
        b6->getTransform().setParent(b5);
        b6->getTransform().setSize(rail::chars(10, 2));
        b6->getTransform().setPosition(rail::chars(0, 1));

        rail::Button b7 = c->createWidget<rail::Button>();
        b7->getTransform().setParent(b5);
        b7->getTransform().setSize(rail::chars(10, 2));
        b7->getTransform().setPosition(rail::chars(10, 1));

        rail::Button b2 = c->createWidget<rail::Button>();
        b2->getTransform() =
            rail::Transform::make(rail::pixels(0, 0), { rail::percent(50.0f), rail::chars(10) },
                rail::ANCHOR_BOTTOM_CENTER, rail::ANCHOR_BOTTOM_CENTER);

        rail::IShortcut s4 = c->getInput()->createShortcut();
        bool a             = true;
        bool b             = true;
        bool cc            = true;
        s4->configure('A', rail::MODIFIER_NONE, [&]() { panel->setEnabled(a = !a); });
        rail::IShortcut s5 = c->getInput()->createShortcut();
        s5->configure('B', rail::MODIFIER_NONE, [&]() { b3->setEnabled(b = !b); });
        rail::IShortcut s6 = c->getInput()->createShortcut();
        s6->configure('C', rail::MODIFIER_NONE, [&]() { panel->getParent()->setEnabled(cc = !cc); });

        // auto fake  = c->createWidget<float>();
        // auto fake2 = c->createWidget<std::shared_ptr<float>>();

        // for (size_t i = 0; i < 100; ++i)
        // {
        //     rail::Button bn = c->createWidget<rail::Button>();
        //     bn->getTransform().setSize(rail::chars(8, 2));
        //     bn->getTransform().setPosition(rail::chars(i * 2, i));
        // }

        rail::Label l = c->createWidget<rail::Label>();
        l->setText("Hello, World!");
        l->getTransform().setSize(rail::pixels(100, 100));
        l->setAlignment(rail::VERTICAL_ALIGN_TOP);

        while (!c->isClosing())
        {
            c->update();

            // std::cout.flush();
            // printf("\033[%i;%iH", 0, 0);
            // std::cout << c->getMetrics()->getSummary() << std::endl;
        }

        b0.reset();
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
