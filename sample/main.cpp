#include "../inc/rendering.hpp"

int main()
{
    auto c = rgk::Context_t::create();
    c->setTitle("RGK Test Window");
    c->setSize({ 640, 480 });
    c->setClearColour({ 1, 0, 1 });

    while (true) c->present();

    return 0;
}