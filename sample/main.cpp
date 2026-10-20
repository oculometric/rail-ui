#include "../inc/rendering.hpp"

int main()
{
    auto c = rgk::Context_t::create();
    c->setTitle("RGK Test Window");
    c->setSize({ 640, 480 });
    c->setClearColour({ 1, 0, 1 });

    auto p1      = c->createPrimitive();
    auto p2      = c->createPrimitive();
    p2->position = { 100, 20 };
    p2->size = { 100, 100 };

    while (true) c->present();

    return 0;
}