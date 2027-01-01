#pragma once

#include "context.hpp"
#include "rail_fwd.hpp"

#include <cstring>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace rail
{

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

    bool match(const char* identifier, SArgumentType type) const;
};

class ScreenplayLoader_t final
{
    friend class Context_t;

private:
#if RAIL_ENABLE_SCREENPLAY
    struct SWidgetConstructor final
    {
        uint16_t name_hash;
        Widget (*function)(Context);
        std::set<uint32_t> argument_hashes;
    };

private:
    Context context;
    std::map<uint16_t, SWidgetConstructor> constructors;
#endif

public:
    ScreenplayLoader_t& operator=(const ScreenplayLoader_t& other) = delete;
    ScreenplayLoader_t(const ScreenplayLoader_t& other)            = delete;
    ~ScreenplayLoader_t()                                          = default;

    template<typename T> void registerWidgetType();

    Widget loadTreeFromString(const char* source);
    Widget loadTreeFromString(const std::string& source);
    Widget loadTreeFromTextFile(const char* path);
    std::pair<uint8_t*, size_t> compileTreeToBinary(const char* source);

    Widget loadTreeFromBinary(const uint8_t* binary, size_t binary_length);

    static uint64_t calculateHash(const uint8_t* data, size_t data_size);
    static uint16_t validateParity(const uint16_t* data, size_t steps);
    static uint16_t calculateStatementTypeHash(const char* type, size_t length);
    static uint32_t calculateArgumentIdentifierHash(const char* identifier, size_t length);

private:
    static ScreenplayLoader create(Context context);
    ScreenplayLoader_t(Context ctx);

    std::pair<uint8_t*, size_t> compileTreeFromCharStream(const std::function<char(void)>& stream_function);

    bool hasStatementTypeHash(uint16_t type_hash);
    bool hasArgumentIdentifierHash(uint16_t statement_type_hash, uint32_t argument_identifier_hash);
    Widget constructFromStatement(uint16_t type_hash, Transform transform,
        const std::vector<SConstructorArgument>& arguments);
};

template<typename T> inline void ScreenplayLoader_t::registerWidgetType()
{
#if RAIL_ENABLE_SCREENPLAY
    T archetype = context->createWidget<T>();

    SWidgetConstructor constructor;
    constructor.name_hash =
        calculateStatementTypeHash(archetype->getTypeIDName(), strlen(archetype->getTypeIDName()));
    constructor.function = [](Context ctx) -> Widget { return ctx->createWidget<T>(); };
    for (size_t i = 0; i < archetype->getArgumentIDCount(); ++i)
    {
        constructor.argument_hashes.insert(calculateArgumentIdentifierHash(archetype->getArgumentIDName(i),
            strlen(archetype->getArgumentIDName(i))));
    }
    RAIL_CHECK(constructors.count(constructor.name_hash) > 0,
        "tried to register a new Widget type, but its type name string hash was already present!")
    constructors[constructor.name_hash] = constructor;

    archetype->removeFromHierarchy();
#endif
}

} // namespace rail
