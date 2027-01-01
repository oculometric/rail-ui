#include "internal_utils.hpp"
#include "screenplay.hpp"
#include "vector.hpp"
#include "widget.hpp"

#include <cstring>

using namespace rail;

ScreenplayLoader ScreenplayLoader_t::create(Context context)
{ return std::shared_ptr<ScreenplayLoader_t>(new ScreenplayLoader_t(context)); }

ScreenplayLoader_t::ScreenplayLoader_t(Context ctx)
{
#if RAIL_ENABLE_SCREENPLAY
    context = ctx;

    registerWidgetType<Widget>();
    registerWidgetType<Button>();
    registerWidgetType<Label>();
#endif
}

SConstructorArgument::SConstructorArgument()
{
    identifier_hash = 0;
    float_vector    = FVec4{ 0, 0, 0, 0 };
    type            = ARGUMENT_TYPE_FLOAT;
}

SConstructorArgument::SConstructorArgument(const SConstructorArgument& other)
{
    identifier_hash = other.identifier_hash;
    type            = other.type;
    if (type == ARGUMENT_TYPE_STRING)
    {
        new (&string_value) std::string();
        string_value = other.string_value;
    }
    else
    {
        memcpy(reinterpret_cast<void*>(&float_vector), &other.float_vector, sizeof(FVec4));
    }
}

SConstructorArgument::SConstructorArgument(uint32_t id, float v)
{
    identifier_hash = id;
    float_vector    = FVec4{ v, 0, 0, 0 };
    type            = ARGUMENT_TYPE_FLOAT;
}

SConstructorArgument::SConstructorArgument(uint32_t id, FVec2 v)
{
    identifier_hash = id;
    float_vector    = FVec4{ v.x, v.y, 0, 0 };
    type            = ARGUMENT_TYPE_FVEC2;
}

SConstructorArgument::SConstructorArgument(uint32_t id, FVec3 v)
{
    identifier_hash = id;
    float_vector    = FVec4{ v.x, v.y, v.z, 0 };
    type            = ARGUMENT_TYPE_FVEC3;
}

SConstructorArgument::SConstructorArgument(uint32_t id, FVec4 v)
{
    identifier_hash = id;
    float_vector    = v;
    type            = ARGUMENT_TYPE_FVEC4;
}

SConstructorArgument::SConstructorArgument(uint32_t id, int v)
{
    identifier_hash = id;
    float_vector    = IVec4{ v, 0, 0, 0 };
    type            = ARGUMENT_TYPE_INTEGER;
}

SConstructorArgument::SConstructorArgument(uint32_t id, IVec2 v)
{
    identifier_hash = id;
    float_vector    = IVec4{ v.x, v.y, 0, 0 };
    type            = ARGUMENT_TYPE_IVEC2;
}

SConstructorArgument::SConstructorArgument(uint32_t id, IVec3 v)
{
    identifier_hash = id;
    float_vector    = IVec4{ v.x, v.y, v.z, 0 };
    type            = ARGUMENT_TYPE_IVEC3;
}

SConstructorArgument::SConstructorArgument(uint32_t id, IVec4 v)
{
    identifier_hash = id;
    float_vector    = v;
    type            = ARGUMENT_TYPE_IVEC4;
}

SConstructorArgument::SConstructorArgument(uint32_t id, const char* v, size_t vs)
{
    identifier_hash = id;
    new (&string_value) std::string(v, vs);
    type = ARGUMENT_TYPE_STRING;
}

#if _WIN32
#pragma warning(push)
#pragma warning(disable : 4583)
#endif
SConstructorArgument::~SConstructorArgument()
{
    if (type == ARGUMENT_TYPE_STRING) string_value.~basic_string();
}
#if _WIN32
#pragma warning(pop)
#endif

bool SConstructorArgument::match(const char* identifier, SArgumentType _type) const
{
    if (_type != type) return false;
    if (ScreenplayLoader_t::calculateArgumentIdentifierHash(identifier, strlen(identifier)) !=
        identifier_hash)
        return false;

    return true;
}

uint64_t ScreenplayLoader_t::calculateHash(const uint8_t* data, size_t data_size)
{
    // based on ElfHash
    uint64_t hash = 0;
    uint64_t high = 0;
    for (size_t i = 0; i < data_size; ++i)
    {
        hash = (hash << 4) + data[i];
        high = hash & (0xF0ull << (8 * 7));
        if (high != 0) hash ^= high >> (8 * 7);
        hash &= ~high;
    }
    return hash;
}

uint16_t ScreenplayLoader_t::validateParity(const uint16_t* data, size_t steps)
{
    uint16_t accumulator = 0;
    for (size_t i = 0; i < steps; ++i) accumulator ^= data[i];
    return accumulator;
}

uint16_t ScreenplayLoader_t::calculateStatementTypeHash(const char* type, size_t length)
{
    // based on ElfHash
    uint16_t hash = 0;
    uint16_t high = 0;
    for (size_t i = 0; i < length; ++i)
    {
        hash = static_cast<uint16_t>((hash << 4) + type[i]);
        high = static_cast<uint16_t>(hash & (0xF0 << (8 * 1)));
        if (high != 0) hash ^= high >> (8 * 1);
        hash &= ~high;
    }
    return hash;
}

uint32_t ScreenplayLoader_t::calculateArgumentIdentifierHash(const char* identifier, size_t length)
{
    // based on ElfHash
    uint32_t hash = 0;
    uint32_t high = 0;
    for (size_t i = 0; i < length; ++i)
    {
        hash = (hash << 4) + static_cast<uint32_t>(identifier[i]);
        high = hash & (0xF0u << (8 * 3));
        if (high != 0) hash ^= high >> (8 * 3);
        hash &= ~high;
    }
    return hash;
}

bool ScreenplayLoader_t::hasStatementTypeHash(uint16_t type_hash)
{
#if RAIL_ENABLE_SCREENPLAY
    return constructors.count(type_hash) > 0;
#else
    return false;
#endif
}

bool ScreenplayLoader_t::hasArgumentIdentifierHash(uint16_t statement_type_hash,
    uint32_t argument_identifier_hash)
{
#if RAIL_ENABLE_SCREENPLAY
    return constructors[statement_type_hash].argument_hashes.count(argument_identifier_hash) > 0;
#else
    return false;
#endif
}

Widget ScreenplayLoader_t::constructFromStatement(uint16_t type_hash, Transform transform,
    const std::vector<SConstructorArgument>& arguments)
{
#if RAIL_ENABLE_SCREENPLAY
    Widget w = constructors[type_hash].function(context);
    w->applyParams(arguments);
    w->getTransform() = transform;
    return w;
#else
    return nullptr;
#endif
}

#if RAIL_ENABLE_SCREENPLAY
SCharType rail::getCharType(char c)
{
    if (c >= 'a' && c <= 'z') return CHAR_TYPE_ALPHABETIC;
    if (c >= 'A' && c <= 'Z') return CHAR_TYPE_ALPHABETIC;
    if (c >= '0' && c <= '9') return CHAR_TYPE_NUMERIC;
    switch (c)
    {
    case '\n':
    case '\r':
    case '\t':
    case ' ':  return CHAR_TYPE_WHITESPACE;
    case '.':  return CHAR_TYPE_DOT;
    case ',':  return CHAR_TYPE_COMMA;
    case ':':  return CHAR_TYPE_COLON;
    case ';':  return CHAR_TYPE_SEMICOLON;
    case '\"': return CHAR_TYPE_QUOTE;
    case '(':  return CHAR_TYPE_OPEN_BRACKET;
    case ')':  return CHAR_TYPE_CLOSE_BRACKET;
    case '{':  return CHAR_TYPE_OPEN_CBRACE;
    case '}':  return CHAR_TYPE_CLOSE_CBRACE;
    case '[':  return CHAR_TYPE_OPEN_SBRACKET;
    case ']':  return CHAR_TYPE_CLOSE_SBRACKET;
    case '<':  return CHAR_TYPE_OPEN_ABRACKET;
    case '>':  return CHAR_TYPE_CLOSE_ABRACKET;
    case '/':  return CHAR_TYPE_SLASH;
    case '*':  return CHAR_TYPE_STAR;
    case '-':  return CHAR_TYPE_DASH;
    default:   return CHAR_TYPE_INVALID;
    }
}
#endif
