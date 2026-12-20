#include "internal_utils.hpp"
#include "screenplay.hpp"

#include <fstream>

using namespace rail;

Widget ScreenplayLoader_t::loadTreeFromString(const char* source)
{
    auto [binary, binary_length] = compileTreeFromCharStream([&]() -> char { return *source++; });
    return loadTreeFromBinary(binary, binary_length);
}

Widget ScreenplayLoader_t::loadTreeFromString(const std::string& source)
{
    size_t index                 = 0;
    auto [binary, binary_length] = compileTreeFromCharStream(
        [&]() -> char
        {
            if (index < source.size()) return source[index++];
            return 0;
        });
    return loadTreeFromBinary(binary, binary_length);
}

Widget ScreenplayLoader_t::loadTreeFromTextFile(const char* path)
{
    std::ifstream f;
    f.open(path);
    if (!f.is_open())
    {
        RAIL_CHECK(true, "unable to read text from path")
        return nullptr;
    }
    auto [binary, binary_length] = compileTreeFromCharStream(
        [&]() -> char
        {
            if (f.eof()) return 0;
            char c;
            f.read(&c, 1);
            return c;
        });
    return loadTreeFromBinary(binary, binary_length);
}

std::pair<uint8_t*, size_t> ScreenplayLoader_t::compileTreeToBinary(const char* source)
{
    return compileTreeFromCharStream([&]() -> char { return *source++; });
}

std::pair<uint8_t*, size_t> ScreenplayLoader_t::compileTreeFromCharStream(
    const std::function<char(void)>& stream_function)
{
    // TODO: parse from string into binary
    return {};
}
