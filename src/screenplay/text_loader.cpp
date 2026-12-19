#include "internal_utils.hpp"
#include "screenplay.hpp"

#include <fstream>

using namespace rail;

Widget ScreenplayLoader_t::loadTreeFromString(const char* source)
{
    return loadTreeFromCharStream([&]() -> char { return *source++; });
}

Widget ScreenplayLoader_t::loadTreeFromString(const std::string& source)
{
    size_t index = 0;
    return loadTreeFromCharStream(
        [&]() -> char
        {
            if (index < source.size()) return source[index++];
            return 0;
        });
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
    return loadTreeFromCharStream(
        [&]() -> char
        {
            if (f.eof()) return 0;
            char c;
            f.read(&c, 1);
            return c;
        });
}

Widget ScreenplayLoader_t::loadTreeFromCharStream(const std::function<char(void)>& stream_function)
{
    // TODO: parse from string now!
    return nullptr;
}
