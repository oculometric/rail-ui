#include "graphics.hpp"

using namespace rail;

void rail::alphaBitstreamDecompress(const uint32_t* bitstream, size_t bitstream_length, uint8_t* output)
{
    RAIL_NEVER(bitstream == nullptr || output == nullptr,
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

void rail::greyscaleAlphaRLEDecompress(const uint32_t* rle, size_t rle_grey_length, size_t rle_alpha_length,
    uint8_t* output)
{
    RAIL_NEVER(rle == nullptr || output == nullptr,
        "invalid decoding buffers for alpha-bitstream decompression")
    size_t pixel_offset = 0;

    for (size_t i = 0; i < rle_grey_length; ++i)
    {
        uint16_t data_low  = rle[i] & 0x0000FFFF;
        uint16_t data_high = (rle[i] & 0xFFFF0000) >> 16;

        size_t s = static_cast<size_t>((data_low & 0xFF00) >> 8);
        for (size_t j = 0; j < s; ++j)
        {
            const uint8_t v                = static_cast<uint8_t>(data_low & 0x00FF);
            output[(pixel_offset * 4) + 0] = v;
            output[(pixel_offset * 4) + 1] = v;
            output[(pixel_offset * 4) + 2] = v;
            ++pixel_offset;
        }

        s = static_cast<size_t>((data_high & 0xFF00) >> 8);
        for (size_t j = 0; j < s; ++j)
        {
            const uint8_t v                = static_cast<uint8_t>(data_high & 0x00FF);
            output[(pixel_offset * 4) + 0] = v;
            output[(pixel_offset * 4) + 1] = v;
            output[(pixel_offset * 4) + 2] = v;
            ++pixel_offset;
        }
    }

    pixel_offset = 0;
    for (size_t i = rle_grey_length; i < rle_grey_length + rle_alpha_length; ++i)
    {
        uint16_t data_low  = rle[i] & 0x0000FFFF;
        uint16_t data_high = (rle[i] & 0xFFFF0000) >> 16;

        size_t s = static_cast<size_t>((data_low & 0xFF00) >> 8);
        for (size_t j = 0; j < s; ++j)
        {
            output[(pixel_offset * 4) + 3] = static_cast<uint8_t>(data_low & 0x00FF);
            ++pixel_offset;
        }

        s = static_cast<size_t>((data_high & 0xFF00) >> 8);
        for (size_t j = 0; j < s; ++j)
        {
            output[(pixel_offset * 4) + 3] = static_cast<uint8_t>(data_high & 0x00FF);
            ++pixel_offset;
        }
    }
}
