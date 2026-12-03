#include "graphics.hpp"

#if RGK_VULKAN_BACKEND
#include <vulkan/vulkan.h>
#else
#include <glad.h>
#endif

using namespace rgk;

Texture_t::Texture_t()
{
#if RGK_VULKAN_BACKEND
    // TODO: vulkan texture initialisation
#else
    glGenTextures(1, &texture);
#endif
}

Texture_t::~Texture_t()
{
#if RGK_VULKAN_BACKEND
    // TODO: vulkan texture destruction
#else
    glDeleteTextures(1, &texture);
#endif
}

IVec2 Texture_t::getSize() const { return size; }

uint32_t Texture_t::getLayers() const { return layer_count; }

void Texture_t::upload(const uint8_t* pixels, uint32_t width, uint32_t height, uint32_t layers)
{
    if (layers <= 0) layer_count = 1;
    else
        layer_count = layers;

#if RGK_VULKAN_BACKEND
    // TODO: vulkan texture upload
#else
    glBindTexture(GL_TEXTURE_2D_ARRAY, texture);
    glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_RGBA8, static_cast<GLsizei>(width),
        static_cast<GLsizei>(height), static_cast<GLsizei>(layer_count), 0, GL_RGBA, GL_UNSIGNED_BYTE,
        pixels);
#endif
    setFlags(flags);

    size = { static_cast<int>(width), static_cast<int>(height) };
}

void Texture_t::setFlags(TextureFlags config)
{
    flags = config;

#if RGK_VULKAN_BACKEND
    // TODO: vulkan texture flags
#else
    glBindTexture(GL_TEXTURE_2D_ARRAY, texture);
    if (flags & TEXTURE_INTERPOLATION_LINEAR)
    {
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    }
    else
    {
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    }
    if (flags & TEXTURE_SAMPLER_REPEATING)
    {
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_R, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }
    else
    {
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }
#endif
}

TextureFlags Texture_t::getFlags() const { return flags; }

void Texture_t::setInterpolation(bool pixel_perfect)
{
    if (pixel_perfect) setFlags(flags & static_cast<TextureFlags>(~TEXTURE_INTERPOLATION_LINEAR));
    else
        setFlags(flags | TEXTURE_INTERPOLATION_LINEAR);
}

void Texture_t::setSampler(bool repeating)
{
    if (repeating) setFlags(flags | TEXTURE_SAMPLER_REPEATING);
    else
        setFlags(flags & static_cast<TextureFlags>(~TEXTURE_SAMPLER_REPEATING));
}

void Texture_t::setBlending(bool translucent)
{
    if (translucent) setFlags(flags | TEXTURE_BLENDING_TRANSLUCENT);
    else
        setFlags(flags & static_cast<TextureFlags>(~TEXTURE_BLENDING_TRANSLUCENT));
}

void Texture_t::bind(uint32_t slot)
{
#if RGK_VULKAN_BACKEND
    // TODO: vulkan texture binding
#else
    glActiveTexture(GL_TEXTURE0 + slot);
    glBindTexture(GL_TEXTURE_2D_ARRAY, texture);
#endif
}
