#pragma once

#include "rail_fwd.hpp"

namespace rail
{

static constexpr uint16_t BINARY_END_SIG = 0xCA55;

enum SBinaryVersion : uint32_t
{
    BINARY_VERSION_1 = 0x55CF23A1,
};

struct SBinaryScreenplay
{
    SBinaryVersion magic_version;
    uint64_t hash;
    uint32_t total_length;
};
// followed by statements

struct SBinaryStatement
{
    uint16_t type_hash;
    uint16_t child_count;
    uint16_t name_size;
    uint8_t arg_count;
    TLayout transform_mode;
    TAnchor anchors[2];
    float coordinates[4];
    TUnit units[4];
    uint16_t parity_bits;
};
// followed by name, then args, then chidlren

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

struct SBinaryArgument
{
    uint32_t identifier_hash : 24;
    SArgumentType type_id : 8;
};
// followed by string size and string OR int32_t OR int32_t[2] OR int32_t[3] OR int32_t[4]... etc

} // namespace rail
