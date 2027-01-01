#pragma once

#include "rail_fwd.hpp"

namespace rail
{

#if RAIL_ENABLE_SCREENPLAY

static constexpr uint16_t BINARY_END_SIG = 0xCA55;

enum SBinaryVersion : uint32_t
{
    BINARY_VERSION_1 = 0x55CF23A1,
};

struct SBinaryScreenplay
{
    SBinaryVersion magic_version;
    uint32_t total_length;
    uint64_t hash;
    uint16_t top_level_widget_count;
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

struct SBinaryArgument
{
    uint32_t identifier_hash;
    SArgumentType type_id;
};
// followed by string size and string OR int32_t OR int32_t[2] OR int32_t[3] OR int32_t[4]... etc

enum SCharType : uint8_t
{
    CHAR_TYPE_INVALID,

    // misc types
    CHAR_TYPE_WHITESPACE,
    CHAR_TYPE_ALPHABETIC,
    CHAR_TYPE_NUMERIC,

    // connector types
    CHAR_TYPE_DASH,
    CHAR_TYPE_DOT,
    CHAR_TYPE_COMMA,
    CHAR_TYPE_COLON,
    CHAR_TYPE_SEMICOLON,
    CHAR_TYPE_QUOTE,
    CHAR_TYPE_OPEN_BRACKET,
    CHAR_TYPE_CLOSE_BRACKET,
    CHAR_TYPE_OPEN_CBRACE,
    CHAR_TYPE_CLOSE_CBRACE,
    CHAR_TYPE_OPEN_SBRACKET,
    CHAR_TYPE_CLOSE_SBRACKET,
    CHAR_TYPE_OPEN_ABRACKET,
    CHAR_TYPE_CLOSE_ABRACKET,

    // comment types
    CHAR_TYPE_SLASH,
    CHAR_TYPE_STAR
};

enum STokenType : uint8_t
{
    TOKEN_TYPE_NOTHING,              ///< there is no currently tracked token
    TOKEN_TYPE_STRING,               ///< single-line quoted text string literal
    TOKEN_TYPE_INT,                  ///< signed integer literal
    TOKEN_TYPE_FLOAT,                ///< signed float literal
    TOKEN_TYPE_COORDINATE,           ///< 2-4 dimentional coordinate literal
    TOKEN_TYPE_COMMENT_STARTER,      ///< beginning of a comment, expecting a * or / immediately
    TOKEN_TYPE_COMMENT_UNTIL_EOL,    ///< double-slash single line comment
    TOKEN_TYPE_COMMENT_UNTIL_CLOSED, ///< slash-star multi-line comment
    TOKEN_TYPE_WHITESPACE,           ///< meaningless whitespace token
    TOKEN_TYPE_IDENTIFIER,           ///< alphanumeric text identifier (type/name/arg/anchor)
    TOKEN_TYPE_CONNECTOR             ///< miscellaneous syntax separator token (colon, comma, etc)
};

enum SParseState : uint8_t
{
    PARSE_STATE_TOP_LEVEL,
    PARSE_STATE_SEEN_TYPEID,
    PARSE_STATE_INSIDE_TRANSFORM,
    PARSE_STATE_TRANSFORM_SEEN_POSITION_DIM,
    PARSE_STATE_TRANSFORM_SEEN_SIZE_DIM,
    PARSE_STATE_TRANSFORM_SEEN_ANCHOR,
    PARSE_STATE_TRANSFORM_SEEN_PIVOT,
    PARSE_STATE_TRANSFORM_SEEN_FIRST_ANC,
    PARSE_STATE_TRANSFORM_SEEN_FIRST_OFF,
    PARSE_STATE_TRANSFORM_SEEN_SECOND_ANC,
    PARSE_STATE_TRANSFORM_SEEN_SECOND_OFF,
    PARSE_STATE_SEEN_TRANSFORM,
    PARSE_STATE_SEEN_NAME,
    PARSE_STATE_SEEN_TRANSFORM_AND_NAME,
    PARSE_STATE_INSIDE_ARGUMENTS,
    PARSE_STATE_ARGUMENTS_SEEN_ID,
    PARSE_STATE_ARGUMENTS_SEEN_VALUE,
    PARSE_STATE_SEEN_ARGUMENTS,
    PARSE_STATE_TRAVERSING_TO_CHILDREN,
    PARSE_STATE_SEEN_CHILDREN
};

SCharType getCharType(char c);

#endif

} // namespace rail
