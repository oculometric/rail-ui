#pragma once

#include "rail_fwd.hpp"

#include <string>
#include <vector>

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

enum SArgumentType : uint8_t
{
    ARGUMENT_TYPE_INTEGER,
    ARGUMENT_TYPE_IVEC2,
    ARGUMENT_TYPE_IVEC3,
    ARGUMENT_TYPE_IVEC4,
    ARGUMENT_TYPE_FLOAT,
    ARGUMENT_TYPE_FVEC2,
    ARGUMENT_TYPE_FVEC3,
    ARGUMENT_TYPE_FVEC4,
    ARGUMENT_TYPE_STRING
};

struct SConstructorArgument final
{
    uint32_t identifier_hash : 24 = 0;
    SArgumentType type : 8        = ARGUMENT_TYPE_INTEGER;
    union
    {
        FVec4 float_vector;
        IVec4 int_vector;
        std::string string_value;
    };
    // TODO: copy, constructors, etc
};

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

    Widget loadTreeFromBinary(const uint8_t* binary, size_t binary_length, Context context);

private:
    ScreenplayLoader_t();

    Widget loadTreeFromBinaryUnsafe(const uint8_t* binary, size_t binary_length, Context context);

    uint64_t calculateHash(const uint8_t* data, size_t data_size);
    uint16_t validateParity(const uint16_t* data, size_t steps);
    uint16_t calculateStatementTypeHash(const char* type, size_t length);
    bool hasStatementTypeHash(uint16_t type_hash);
    bool hasArgumentIdentifierHash(uint16_t statement_type_hash, uint32_t argument_identifier_hash);
    Widget constructFromStatement(uint16_t type_hash, Transform transform,
        const std::vector<SConstructorArgument>& arguments, Context context);
};

} // namespace rail
