#pragma once

#include "rail_fwd.hpp"

#include <string>

namespace rail
{

/*

Widget optionalIdentifier(argName1: "arg", argName2: 2.5, argName3: <1, 2, 3>)
{
    // comment
    // this transform formatting indicates position and size mode, with specified anchor and pivot
    Button [<0, 0>, <10, 10>, TOPLEFT, MIDDLECENTER] child();
    // alternatively you can shorten it to this
    Label [<0, 0>, <10, 10>] child2();
    // if you want anchor-offset mode, that's written like this
    // you notice that the transform, identifier, and arguments can appear in any order
    // the only required elements are the type and the argument brackets
    Button [TOPLEFT, <0, 0>, BOTTOMRIGHT, <10, 10>] ();
    // those vector components can also be specified as <3c, 5c> to indicate characters or <50%, 10%> for
percentage (can be mixed and matched!)
};

*/

class ScreenplayLoader_t final
{
public:
    ScreenplayLoader_t& operator=(const ScreenplayLoader_t& other) = delete;
    ScreenplayLoader_t(const ScreenplayLoader_t& other)            = delete;
    ~ScreenplayLoader_t();

    static ScreenplayLoader create();

    Widget loadTreeFromString(const char* source, Context context);
    Widget loadTreeFromString(const std::string& source, Context context);
    Widget loadTreeFromTextFile(const char* path, Context context);

    Widget loadTreeFromBinary(const uint16_t* binary, size_t binary_length, Context context);

private:
    ScreenplayLoader_t();
};

} // namespace rail
