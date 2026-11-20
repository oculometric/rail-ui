#include "graphics.hpp"

#include <glad.h>

using namespace rgk;

Texture_t::Texture_t() { glGenTextures(1, &texture); }

Texture_t::~Texture_t() { glDeleteTextures(1, &texture); }

IVec2 Texture_t::getSize() const { return size; }

uint32_t Texture_t::getLayers() const { return layer_count; }

void Texture_t::upload(const uint8_t* pixels, uint32_t width, uint32_t height, uint32_t layers)
{
    if (layers <= 0) layer_count = 1;
    else
        layer_count = layers;

    glBindTexture(GL_TEXTURE_2D_ARRAY, texture);
    glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_RGBA8, static_cast<GLsizei>(width),
        static_cast<GLsizei>(height), static_cast<GLsizei>(layer_count), 0, GL_RGBA, GL_UNSIGNED_BYTE,
        pixels);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    size = { static_cast<int>(width), static_cast<int>(height) };
}

void Texture_t::bind(uint32_t slot)
{
    glActiveTexture(GL_TEXTURE0 + slot);
    glBindTexture(GL_TEXTURE_2D_ARRAY, texture);
}
