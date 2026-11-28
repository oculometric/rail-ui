#include "graphics.hpp"

using namespace rgk;

// a 1-bit alpha-only input gets turned into an RGBA 32bpp alpha image
void rgk::alphaBitstreamDecompress(const uint32_t* bitstream, size_t bitstream_length, uint8_t* output)
{
    RGK_NEVER(bitstream == nullptr || output == nullptr,
        "invalid decoding buffers for alpha-bitstream decompression")
    for (size_t i = 0; i < bitstream_length; ++i)
    {
        uint32_t bits = bitstream[i];
        for (uint32_t mask = 1; mask != 0; mask <<= 1)
        {
            // go through each bit (lsb to msb)
            output[0] = 0xff;
            output[1] = 0xff;
            output[2] = 0xff;
            // if the bit is set, output opaque, otherwise transparent
            if (bits & mask) output[3] = 0xff;
            else
                output[3] = 0x00;

            // next pixel
            output += 4;
        }
    }
}

// 2 planes, a greyscale plane and an alpha plane. each is compressed as 16bpp (8 bit run, 8 bit value)
void rgk::greyscaleAlphaRLEDecompress(const uint32_t* rle, size_t rle_grey_length, size_t rle_alpha_length,
    uint8_t* output)
{
    RGK_NEVER(rle == nullptr || output == nullptr,
        "invalid decoding buffers for alpha-bitstream decompression")
    size_t pixel_offset = 0;

    for (size_t i = 0; i < rle_grey_length; ++i)
    {
        uint16_t data_low  = rle[i] & 0x0000FFFF;
        uint16_t data_high = (rle[i] & 0xFFFF0000) >> 16;

        for (size_t j = 0; j < ((data_low & 0xFF00) >> 8); ++j)
        {
            output[(pixel_offset * 4) + 0] = data_low & 0x00FF;
            output[(pixel_offset * 4) + 1] = data_low & 0x00FF;
            output[(pixel_offset * 4) + 2] = data_low & 0x00FF;
            ++pixel_offset;
        }

        for (size_t j = 0; j < ((data_high & 0xFF00) >> 8); ++j)
        {
            output[(pixel_offset * 4) + 0] = data_high & 0x00FF;
            output[(pixel_offset * 4) + 1] = data_high & 0x00FF;
            output[(pixel_offset * 4) + 2] = data_high & 0x00FF;
            ++pixel_offset;
        }
    }

    pixel_offset = 0;
    for (size_t i = rle_grey_length; i < rle_grey_length + rle_alpha_length; ++i)
    {
        uint16_t data_low  = rle[i] & 0x0000FFFF;
        uint16_t data_high = (rle[i] & 0xFFFF0000) >> 16;

        for (size_t j = 0; j < ((data_low & 0xFF00) >> 8); ++j)
        {
            output[(pixel_offset * 4) + 3] = data_low & 0x00FF;
            ++pixel_offset;
        }

        for (size_t j = 0; j < ((data_high & 0xFF00) >> 8); ++j)
        {
            output[(pixel_offset * 4) + 3] = data_high & 0x00FF;
            ++pixel_offset;
        }
    }
}
