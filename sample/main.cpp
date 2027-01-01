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

const char* screenplay_big_base = R"(
Widget [<1c,2p>, <10%, 120.5p>] a();
Widget [<0p,-2p>, <100c, 0.0005c>] scramblininininingAndThereWeGo();
Button [<5,5>, <5, 5>] daButtonYeah(text:"this is some text mhm yeah!")
{
    Button [<5,5>, <5, 5>] daButtonYeah(text:"this is some text mhm yeah!")
    {
        /* wait, this one has no children?? thats so sad!!! */
    };
    Button [<5,5>, <5, 5>] daButtonYeah(text:"this is some text mhm yeah!")
    {
        Button [<5,5>, <5, 5>] daButtonYeah(text:"this is some text mhm yeah!")
        {
            Label [<1,2>,<3,4>,TOP_LEFT,BOTTOM_RIGHT](text:"nice label text", italic:1, bold:1);
            Label [<1,2>,<3,4>,TOP_LEFT,BOTTOM_RIGHT](text:"nice label text", italic:1, bold:1);
            Label [<1,2>,<3,4>,TOP_LEFT,BOTTOM_RIGHT](text:"nice label text", italic:1, bold:1);
            Label [<1,2>,<3,4>,TOP_LEFT,BOTTOM_RIGHT](text:"nice label text", italic:1, bold:1);
            Label [<1,2>,<3,4>,TOP_LEFT,BOTTOM_RIGHT](text:"nice label text", italic:1, bold:1);
            Label [<1,2>,<3,4>,TOP_LEFT,BOTTOM_RIGHT](text:"nice label text", italic:1, bold:1);
            Label [<1,2>,<3,4>,TOP_LEFT,BOTTOM_RIGHT](text:"nice label text", italic:1, bold:1);
            Label [<1,2>,<3,4>,TOP_LEFT,BOTTOM_RIGHT](text:"nice label text", italic:1, bold:1);
            Label [<1,2>,<3,4>,TOP_LEFT,BOTTOM_RIGHT](text:"nice label text", italic:1, bold:1);
            Label [<1,2>,<3,4>,TOP_LEFT,BOTTOM_RIGHT](text:"nice label text", italic:1, bold:1);
        };
    };
};
// few more comments
// actullay
//
// we should
// have
// lots
//
//
// of
//
//
// comments!!!
)";

#if RAIL_ENABLE_WIDGETS
rail::Button b0;
#endif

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

        std::cout << "finished initialisation" << std::endl;

#if 0
        constexpr size_t buffer_multiplier = 5000;
        constexpr size_t test_runs         = 5;
        const size_t screenplay_big_size   = strlen(screenplay_big_base);
        const size_t screenplay_big_lines  = 37;
        char* big_test_buffer              = new char[(screenplay_big_size * buffer_multiplier) + 1];
        big_test_buffer[screenplay_big_size * buffer_multiplier] = '\0';
        for (size_t i = 0; i < buffer_multiplier; ++i)
        {
            memcpy(big_test_buffer + (i * screenplay_big_size), screenplay_big_base, screenplay_big_size);
        }
        std::cout << "created a test buffer of size " << screenplay_big_size * buffer_multiplier << " bytes"
                  << std::endl;
        std::cout << "that's about " << screenplay_big_lines * buffer_multiplier << " lines of text"
                  << std::endl;
        std::pair<uint8_t*, size_t> binary_data;
        float time = 0.0f;
        for (size_t i = 0; i < test_runs; ++i)
        {
            if (binary_data.first) delete[] binary_data.first;
            auto start                                = std::chrono::high_resolution_clock::now();
            binary_data                               = loader->compileTreeToBinary(big_test_buffer);
            std::chrono::duration<float> compile_time = std::chrono::high_resolution_clock::now() - start;
            time += compile_time.count();
            std::cout << "done " << i + 1 << " iterations\r";
            std::cout.flush();
        }
        std::cout << std::endl;
        std::cout << "binary compilation took ~" << (time / static_cast<float>(test_runs))
                  << " seconds per iteration" << std::endl;
        std::cout << "compiled binary buffer has size " << binary_data.second << " bytes" << std::endl;
        time = 0.0f;
        for (size_t i = 0; i < test_runs; ++i)
        {
            auto start  = std::chrono::high_resolution_clock::now();
            auto result = loader->loadTreeFromBinary(binary_data.first, binary_data.second);
            std::chrono::duration<float> decode_time = std::chrono::high_resolution_clock::now() - start;
            time += decode_time.count();
            result->removeFromHierarchy();
            result.reset();
            std::cout << "done " << i + 1 << " iterations\r";
            std::cout.flush();
        }
        std::cout << std::endl;
        std::cout << "binary decoding took ~" << (time / static_cast<float>(test_runs))
                  << " seconds per iteration" << std::endl;
        delete[] binary_data.first;
        delete[] big_test_buffer;
        // TODO: report memory usage at all stages
#endif

#if RAIL_ENABLE_SCREENPLAY
        if (loader->loadTreeFromTextFile("../sample/sample.sp") == nullptr)
        {
            std::cout << "shit, must have been a parsing error!" << std::endl;
            return 1;
        }
        b0                 = c->findWidget<rail::Button>("b0");
        rail::Widget panel = c->findWidget<rail::Widget>("panel");
        rail::Button b3    = c->findWidget<rail::Button>("b3");
#endif

        // rail::GTexture bunny = c->getGraphics()->createTexture();
        // bunny->upload(icon_data, 128, 128);

        bool complexity_view = false;
        bool pixel_perfect   = false;

#if RAIL_ENABLE_INPUT
        rail::IShortcut s = c->getInput()->createShortcut();
        s->configure('Q', rail::MODIFIER_CTRL | rail::MODIFIER_SHIFT,
            [&]()
            {
                std::cout << "goodbye!" << std::endl;
                c->requestClose();
            });

        rail::IShortcut s2 = c->getInput()->createShortcut();
        s2->configure('d', rail::MODIFIER_ALT,
            [&]() { c->getGraphics()->setShowComplexityView(complexity_view = !complexity_view); });

        rail::IShortcut s3 = c->getInput()->createShortcut();
        s3->configure('P', rail::MODIFIER_ALT,
            [&]() { c->getGraphics()->setEnablePixelPerfect(pixel_perfect = !pixel_perfect); });
#endif

        // b0                 = c->createWidget<rail::Button>();
        // b0->getTransform() = rail::Transform::make(rail::pixels(0, 0),
        //     { rail::percent(50.0f), rail::pixels(100) }, rail::ANCHOR_TOP_CENTER,
        //     rail::ANCHOR_TOP_CENTER);
        // b0->setText("add a new button");
#if RAIL_ENABLE_WIDGETS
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
#endif

        // rail::Widget panel = c->createWidget<rail::Widget>();
        // panel->getTransform().configure(rail::pixels(0, 0), rail::chars(20, 8),
        // rail::ANCHOR_MIDDLE_RIGHT,
        //     rail::ANCHOR_TOP_RIGHT);

        // rail::Button b3 = c->createWidget<rail::Button>();
        // b3->getTransform().setParent(panel);
        // b3->getTransform().setSize(rail::chars(20, 2));

        // rail::Button b4 = c->createWidget<rail::Button>();
        // b4->getTransform().setParent(panel);
        // b4->getTransform().setSize(rail::chars(20, 2));
        // b4->getTransform().setPosition(rail::chars(0, 2));

        // rail::Button b5 = c->createWidget<rail::Button>();
        // b5->getTransform().setParent(panel);
        // b5->getTransform().setSize(rail::chars(20, 2));
        // b5->getTransform().setPosition(rail::chars(0, 4));

        // rail::Button b6 = c->createWidget<rail::Button>();
        // b6->getTransform().setParent(b5);
        // b6->getTransform().setSize(rail::chars(10, 2));
        // b6->getTransform().setPosition(rail::chars(0, 1));

        // rail::Button b7 = c->createWidget<rail::Button>();
        // b7->getTransform().setParent(b5);
        // b7->getTransform().setSize(rail::chars(10, 2));
        // b7->getTransform().setPosition(rail::chars(10, 1));

        // rail::Button b2 = c->createWidget<rail::Button>();
        // b2->getTransform() =
        //     rail::Transform::make(rail::pixels(0, 0), { rail::percent(50.0f), rail::chars(10) },
        //         rail::ANCHOR_BOTTOM_CENTER, rail::ANCHOR_BOTTOM_CENTER);

#if RAIL_ENABLE_WIDGETS
        rail::IShortcut s4 = c->getInput()->createShortcut();
        bool a             = true;
        bool b             = true;
        bool cc            = true;
        s4->configure('A', rail::MODIFIER_NONE, [&]() { panel->setEnabled(a = !a); });
        rail::IShortcut s5 = c->getInput()->createShortcut();
        s5->configure('B', rail::MODIFIER_NONE, [&]() { b3->setEnabled(b = !b); });
        rail::IShortcut s6 = c->getInput()->createShortcut();
        s6->configure('C', rail::MODIFIER_NONE, [&]() { panel->getParent()->setEnabled(cc = !cc); });
#endif
        // rail::Label l = c->createWidget<rail::Label>();
        // l->setText("Hello, World!");
        // l->getTransform().setSize(rail::pixels(100, 100));
        // l->setAlignment(rail::VERTICAL_ALIGN_TOP);

        while (!c->isClosing())
        {
            c->update();

            // std::cout.flush();
            // printf("\033[%i;%iH", 0, 0);
            // std::cout << c->getMetrics()->getSummary() << std::endl;
        }

#if RAIL_ENABLE_WIDGETS
        b0.reset();
#endif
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
