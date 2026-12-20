#pragma once

#include "rail_fwd.hpp"

#include <context.hpp>
#include <functional>
#include <map>
#include <set>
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
    uint32_t identifier_hash = 0;
    SArgumentType type       = ARGUMENT_TYPE_INTEGER;
    union
    {
        FVec4 float_vector;
        IVec4 int_vector;
        std::string string_value;
    };

    SConstructorArgument();
    SConstructorArgument(const SConstructorArgument& other);
    SConstructorArgument(uint32_t id, float v);
    SConstructorArgument(uint32_t id, FVec2 v);
    SConstructorArgument(uint32_t id, FVec3 v);
    SConstructorArgument(uint32_t id, FVec4 v);
    SConstructorArgument(uint32_t id, int v);
    SConstructorArgument(uint32_t id, IVec2 v);
    SConstructorArgument(uint32_t id, IVec3 v);
    SConstructorArgument(uint32_t id, IVec4 v);
    SConstructorArgument(uint32_t id, const char* v, size_t vs);
    SConstructorArgument& operator=(const SConstructorArgument&) = delete;
    ~SConstructorArgument();
};

class ScreenplayLoader_t final
{
private:
    struct SWidgetConstructor final
    {
        uint16_t name_hash;
        Widget (*function)(Context);
        std::set<uint32_t> argument_hashes;
    };

private:
    Context context;
    std::map<uint16_t, SWidgetConstructor> constructors;

public:
    ScreenplayLoader_t& operator=(const ScreenplayLoader_t& other) = delete;
    ScreenplayLoader_t(const ScreenplayLoader_t& other)            = delete;
    ~ScreenplayLoader_t()                                          = default;

    static ScreenplayLoader create(Context context);

    template<typename T> void registerWidgetType();

    Widget loadTreeFromString(const char* source);
    Widget loadTreeFromString(const std::string& source);
    Widget loadTreeFromTextFile(const char* path);
    std::pair<uint8_t*, size_t> compileTreeToBinary(const char* source);

    Widget loadTreeFromBinary(const uint8_t* binary, size_t binary_length);

private:
    ScreenplayLoader_t(Context ctx);

    std::pair<uint8_t*, size_t> compileTreeFromCharStream(const std::function<char(void)>& stream_function);

    uint64_t calculateHash(const uint8_t* data, size_t data_size);
    uint16_t validateParity(const uint16_t* data, size_t steps);
    uint16_t calculateStatementTypeHash(const char* type, size_t length);
    bool hasStatementTypeHash(uint16_t type_hash);
    uint32_t calculateArgumentIdentifierHash(const char* identifier, size_t length);
    bool hasArgumentIdentifierHash(uint16_t statement_type_hash, uint32_t argument_identifier_hash);
    Widget constructFromStatement(uint16_t type_hash, Transform transform,
        const std::vector<SConstructorArgument>& arguments);
};

template<typename T> inline void ScreenplayLoader_t::registerWidgetType()
{
    T archetype = context->createWidget<T>();

    SWidgetConstructor constructor;
    constructor.name_hash =
        calculateStatementTypeHash(archetype->getTypeIDName(), sizeof(archetype->getTypeIDName()));
    constructor.function = [](Context ctx) -> Widget { return ctx->createWidget<T>(); };
    for (size_t i = 0; i < archetype->getArgumentIDCount(); ++i)
    {
        constructor.argument_hashes.insert(calculateArgumentIdentifierHash(archetype->getArgumentIDName(i),
            sizeof(archetype->getArgumentIDName(i))));
    }
    constructors[constructor.name_hash] = constructor;

    // TODO: destroy archetype widget!
}

} // namespace rail
