#include "internal_utils.hpp"
#include "screenplay.hpp"

#include <cstring>
#include <fstream>

using namespace rail;

Widget ScreenplayLoader_t::loadTreeFromString(const char* source)
{
    auto [binary, binary_length] = compileTreeFromCharStream([&]() -> char { return *source++; });
    auto result                  = loadTreeFromBinary(binary, binary_length);
    if (binary) delete[] binary;
    return result;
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
    auto result = loadTreeFromBinary(binary, binary_length);
    if (binary) delete[] binary;
    return result;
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
            if (f.peek() == EOF) return 0;
            char c;
            f.read(&c, 1);
            return c;
        });
    auto result = loadTreeFromBinary(binary, binary_length);
    if (binary) delete[] binary;
    f.close();
    return result;
}

std::pair<uint8_t*, size_t> ScreenplayLoader_t::compileTreeToBinary(const char* source)
{
    return compileTreeFromCharStream([&]() -> char { return *source++; });
}

#define PARSE_ERROR(desc)                                                               \
    {                                                                                   \
        printf("Screenplay parsing error: " desc " (ln %u col %u)\n", current_line + 1, \
            current_column + 1);                                                        \
        /*__debugbreak();*/                                                             \
        return { nullptr, 0 };                                                          \
    }

#define RESERVE_BYTES(t) byte_data.resize(byte_data.size() + sizeof(t))
#define STEP_BACK(t, b)  reinterpret_cast<t*>(byte_data.data() + byte_data.size() - (sizeof(t) + b))
#define AT_OFFSET(t, o)  reinterpret_cast<t*>(byte_data.data() + o)

std::pair<uint8_t*, size_t> ScreenplayLoader_t::compileTreeFromCharStream(
    const std::function<char(void)>& stream_function)
{
    STokenType last_token_type           = TOKEN_TYPE_NOTHING;
    STokenType current_token_type        = TOKEN_TYPE_NOTHING;
    char current_char                    = stream_function();
    SCharType last_meaningful_char_type  = CHAR_TYPE_INVALID;
    SCharType last_comment_char_type     = CHAR_TYPE_INVALID;
    uint32_t current_line                = 0;
    uint32_t current_column              = 0;
    uint32_t last_column                 = 0;
    SParseState current_state            = PARSE_STATE_TOP_LEVEL;
    uint16_t child_depth                 = 0;
    bool force_last_meaningful_char_type = false;

    std::vector<uint32_t> statement_header_offsets;
    uint32_t arg_header_offset = 0;
    uint32_t scratch_counter   = 0;
    int sign_flag              = 0;
    struct CoordState
    {
        bool already_seen_dot_in_literal : 1 = false;
        bool is_first_char_of_literal : 1    = true;
        bool have_seen_dimension_type : 1    = false;
        bool is_float : 1                    = false;
        uint8_t coord_count : 4              = 0;
    } coord_state;
    std::string text_buffer;
    std::vector<uint8_t> byte_data;
    RESERVE_BYTES(SBinaryScreenplay);
    AT_OFFSET(SBinaryScreenplay, 0)->magic_version          = BINARY_VERSION_1;
    AT_OFFSET(SBinaryScreenplay, 0)->top_level_widget_count = 0;

    // loop over the stream until we run out of characters
    while (current_char != '\0')
    {
        const SCharType current_char_type = getCharType(current_char);
        // if this flag is set, it means the current character is NOT part of the 'current token', and in
        // fact we need to start a new token with it (after checking that this transition represents valid
        // syntax)
        bool needs_token_restart = false;

        // switch on current token type - handling the current token processing:
        //     - depending on the token type, accumulate current char into ongoing tracking
        //     (id/string/float/int/coord extract)
        //     - depending on the token type, identify whether the current char means the start of a new
        //     token (if so, run token restart code)
        switch (current_token_type)
        {
        case TOKEN_TYPE_COMMENT_STARTER:
            if (current_char_type == CHAR_TYPE_SLASH)
            {
                // a double-slash single-line comment opener
                current_token_type = TOKEN_TYPE_COMMENT_UNTIL_EOL;
            }
            else if (current_char_type == CHAR_TYPE_STAR)
            {
                // a slash-start multi-line comment opener
                current_token_type = TOKEN_TYPE_COMMENT_UNTIL_CLOSED;
            }
            else
            {
                // just a dangling '/', which is invalid
                if (current_column == 0)
                {
                    --current_line;
                    current_column = last_column;
                }
                else
                    --current_column;
                PARSE_ERROR("expected '//' or '/*' token")
            }
            break;
        case TOKEN_TYPE_COMMENT_UNTIL_CLOSED:
            if (current_char_type == CHAR_TYPE_SLASH && last_comment_char_type == CHAR_TYPE_STAR)
            {
                // the start-slash multi-line comment terminator. no restart required
                current_token_type = TOKEN_TYPE_NOTHING;
            }
            last_comment_char_type = current_char_type;
            break;
        case TOKEN_TYPE_COMMENT_UNTIL_EOL:
            if (current_char == '\n' || current_char == '\r')
            {
                // EOL single-line comment terminator. no restart required
                current_token_type = TOKEN_TYPE_NOTHING;
            }
            break;
        case TOKEN_TYPE_STRING:
            if (current_char_type == CHAR_TYPE_QUOTE)
            {
                // end of text, so finalise the string literal. no restart required
                last_token_type    = TOKEN_TYPE_STRING;
                current_token_type = TOKEN_TYPE_NOTHING;
            }
            else if (current_char == '\n' || current_char == '\r')
            {
                // newlines are not allowed inside string literals
                PARSE_ERROR("unexpected newline within string literal")
            }
            else
            {
                // regular text character, add to tracked string
                byte_data.push_back(static_cast<uint8_t>(current_char));
                ++(*(AT_OFFSET(uint16_t, arg_header_offset + sizeof(SBinaryArgument))));
            }
            break;
        case TOKEN_TYPE_FLOAT:
            if (current_char_type == CHAR_TYPE_NUMERIC)
            {
                // numeric character, extract into the tracked float literal
                *(STEP_BACK(float, 0)) +=
                    static_cast<float>(current_char - '0') / static_cast<float>(scratch_counter);
                scratch_counter *= 10;
            }
            else if (current_char_type == CHAR_TYPE_DOT || current_char_type == CHAR_TYPE_DASH)
            {
                // we can't have another dot or minus sign inside an existing float literal
                PARSE_ERROR("invalid float literal")
            }
            else if (last_meaningful_char_type == CHAR_TYPE_DOT)
            {
                // float literals cannot end with a dot
                PARSE_ERROR("invalid float literal")
            }
            else
            {
                // we must be on the next token now, so finalise float literal and set restart flag
                *(STEP_BACK(float, 0)) *= static_cast<float>(sign_flag);
                needs_token_restart = true;
            }
            break;
        case TOKEN_TYPE_INT:
            if (current_char_type == CHAR_TYPE_NUMERIC)
            {
                // numeric character, extract it into the tracked int literal
                *(STEP_BACK(int, 0)) *= 10;
                *(STEP_BACK(int, 0)) += static_cast<int>(current_char - '0');
            }
            else if (current_char_type == CHAR_TYPE_DOT)
            {
                // a dot character inside the int literal implies it's actually a float literal
                static_assert(sizeof(float) == sizeof(int));
                *(STEP_BACK(float, 0)) = static_cast<float>(*(STEP_BACK(int, 0)));
                AT_OFFSET(SBinaryArgument, arg_header_offset)->type_id = ARGUMENT_TYPE_FLOAT;
                scratch_counter                                        = 10;
                current_token_type                                     = TOKEN_TYPE_FLOAT;
            }
            else if (current_char_type == CHAR_TYPE_DASH)
            {
                // cannot have another dash within the int literal
                PARSE_ERROR("invalid int literal")
            }
            else if (last_meaningful_char_type == CHAR_TYPE_DASH)
            {
                // cannot have an int literal which is *only* a dash
                PARSE_ERROR("unexpected '-' token")
            }
            else
            {
                // we must be on the next token now, so finalise int literal and set restart flag
                *(STEP_BACK(int, 0)) *= sign_flag;
                needs_token_restart = true;
            }
            break;
        case TOKEN_TYPE_COORDINATE:
            if (current_char_type == CHAR_TYPE_CLOSE_ABRACKET)
            {
                if (current_state == PARSE_STATE_TRANSFORM_SEEN_FIRST_OFF ||
                    current_state == PARSE_STATE_TRANSFORM_SEEN_POSITION_DIM)
                {
                    if (coord_state.coord_count + 1 != 2)
                    {
                        PARSE_ERROR("transform dimensions must be 2-dimensional")
                    }
                }
                else if (current_state == PARSE_STATE_TRANSFORM_SEEN_SECOND_OFF ||
                         current_state == PARSE_STATE_TRANSFORM_SEEN_SIZE_DIM)
                {
                    if (coord_state.coord_count + 1 != 2)
                    {
                        PARSE_ERROR("transform dimensions must be 2-dimensional")
                    }
                }
                else if (current_state == PARSE_STATE_ARGUMENTS_SEEN_VALUE)
                {
                    SArgumentType arg_type = ARGUMENT_TYPE_FLOAT;
                    switch (coord_state.coord_count + 1)
                    {
                    case 2:
                        if (coord_state.is_float) arg_type = ARGUMENT_TYPE_FVEC2;
                        arg_type = ARGUMENT_TYPE_IVEC2;
                        break;
                    case 3:
                        if (coord_state.is_float) arg_type = ARGUMENT_TYPE_FVEC3;
                        else
                            arg_type = ARGUMENT_TYPE_IVEC3;
                        break;
                    case 4:
                        if (coord_state.is_float) arg_type = ARGUMENT_TYPE_FVEC4;
                        else
                            arg_type = ARGUMENT_TYPE_IVEC4;
                        break;
                    default: PARSE_ERROR("coordinate literals must have at least 2 values")
                    }
                    AT_OFFSET(SBinaryArgument, arg_header_offset)->type_id = arg_type;
                }
                last_token_type    = TOKEN_TYPE_COORDINATE;
                current_token_type = TOKEN_TYPE_NOTHING;
            }
            else if (current_char_type == CHAR_TYPE_COMMA)
            {
                if (last_meaningful_char_type == CHAR_TYPE_COMMA ||
                    last_meaningful_char_type == CHAR_TYPE_DASH ||
                    last_meaningful_char_type == CHAR_TYPE_DOT)
                {
                    PARSE_ERROR("invalid coordinate/dimension literal")
                }
                else if (current_state == PARSE_STATE_ARGUMENTS_SEEN_VALUE &&
                         coord_state.coord_count + 1 == 4)
                {
                    PARSE_ERROR("coordinate literals may have at most 4 values")
                }
                else if (coord_state.coord_count + 1 == 2)
                {
                    PARSE_ERROR("transform dimensions must be 2-dimensional")
                }
                coord_state.already_seen_dot_in_literal = false;
                coord_state.is_first_char_of_literal    = true;
                coord_state.have_seen_dimension_type    = false;
                sign_flag                               = 1;
                scratch_counter                         = 10;
                ++coord_state.coord_count;
            }
            else if (current_char_type == CHAR_TYPE_DOT)
            {
                if (current_state == PARSE_STATE_ARGUMENTS_SEEN_VALUE)
                {
                    if (coord_state.already_seen_dot_in_literal)
                    {
                        PARSE_ERROR("invalid coordinate literal")
                    }
                    else if (!coord_state.is_float)
                    {
                        for (size_t i = 0; i < coord_state.coord_count; ++i)
                        {
                            *(STEP_BACK(float, i * sizeof(float))) =
                                static_cast<float>(*(STEP_BACK(int, i * sizeof(int))));
                        }
                        coord_state.is_float = true;
                    }
                    coord_state.already_seen_dot_in_literal = true;
                }
                else
                {
                    if (coord_state.already_seen_dot_in_literal || coord_state.have_seen_dimension_type)
                    {
                        PARSE_ERROR("invalid dimension literal")
                    }
                    coord_state.already_seen_dot_in_literal = true;
                }
                coord_state.is_first_char_of_literal = false;
            }
            else if (current_char_type == CHAR_TYPE_DASH)
            {
                if (!coord_state.is_first_char_of_literal)
                {
                    PARSE_ERROR("invalid coordinate/dimension literal")
                }
                sign_flag                            = -1;
                coord_state.is_first_char_of_literal = false;
            }
            else if (current_char_type == CHAR_TYPE_NUMERIC)
            {
                if (coord_state.have_seen_dimension_type)
                {
                    PARSE_ERROR("invalid coordinate/dimension literal")
                }
                if (current_state == PARSE_STATE_ARGUMENTS_SEEN_VALUE)
                {
                    if (coord_state.already_seen_dot_in_literal)
                    {
                        if (coord_state.is_float)
                        {
                            *(STEP_BACK(float, 0)) += static_cast<float>(current_char - '0') *
                                                      static_cast<float>(sign_flag) /
                                                      static_cast<float>(scratch_counter);
                            scratch_counter *= 10;
                        }
                        else
                        {
                            *(STEP_BACK(int, 0)) += static_cast<int>(current_char - '0') *
                                                    static_cast<int>(sign_flag) /
                                                    static_cast<int>(scratch_counter);
                            scratch_counter *= 10;
                        }
                    }
                    else
                    {
                        if (coord_state.is_float)
                        {
                            *(STEP_BACK(float, 0)) *= 10.0f;
                            *(STEP_BACK(float, 0)) +=
                                static_cast<float>(current_char - '0') * static_cast<float>(sign_flag);
                        }
                        else
                        {
                            *(STEP_BACK(int, 0)) *= 10;
                            *(STEP_BACK(int, 0)) +=
                                static_cast<int>(current_char - '0') * static_cast<int>(sign_flag);
                        }
                    }
                }
                else
                {
                    size_t coord_ind = coord_state.coord_count;
                    if (current_state == PARSE_STATE_TRANSFORM_SEEN_SECOND_OFF ||
                        current_state == PARSE_STATE_TRANSFORM_SEEN_SIZE_DIM)
                        coord_ind += 2;
                    if (coord_state.already_seen_dot_in_literal)
                    {
                        AT_OFFSET(SBinaryStatement, statement_header_offsets.back())
                            ->coordinates[coord_ind] += static_cast<float>(current_char - '0') *
                                                        static_cast<float>(sign_flag) /
                                                        static_cast<float>(scratch_counter);
                        scratch_counter *= 10;
                    }
                    else
                    {
                        AT_OFFSET(SBinaryStatement, statement_header_offsets.back())
                            ->coordinates[coord_ind] *= 10.0f;
                        AT_OFFSET(SBinaryStatement, statement_header_offsets.back())
                            ->coordinates[coord_ind] +=
                            static_cast<float>(current_char - '0') * static_cast<float>(sign_flag);
                    }
                }
                coord_state.is_first_char_of_literal = false;
            }
            else if (current_char == 'p')
            {
                if (current_state == PARSE_STATE_ARGUMENTS_SEEN_VALUE)
                {
                    PARSE_ERROR("dimension unit types are not permitted in a coordinate literal")
                }
                else if (coord_state.have_seen_dimension_type) { PARSE_ERROR("invalid dimension literal") }
                else if (current_state == PARSE_STATE_TRANSFORM_SEEN_FIRST_OFF ||
                         current_state == PARSE_STATE_TRANSFORM_SEEN_POSITION_DIM)
                {
                    AT_OFFSET(SBinaryStatement, statement_header_offsets.back())
                        ->units[coord_state.coord_count] = UNIT_PIXELS;
                }
                else if (current_state == PARSE_STATE_TRANSFORM_SEEN_SECOND_OFF ||
                         current_state == PARSE_STATE_TRANSFORM_SEEN_SIZE_DIM)
                {
                    AT_OFFSET(SBinaryStatement, statement_header_offsets.back())
                        ->units[coord_state.coord_count + 2] = UNIT_PIXELS;
                }
                coord_state.have_seen_dimension_type = true;
                coord_state.is_first_char_of_literal = false;
            }
            else if (current_char == 'c')
            {
                if (current_state == PARSE_STATE_ARGUMENTS_SEEN_VALUE)
                {
                    PARSE_ERROR("dimension unit types are not permitted in a coordinate literal")
                }
                else if (coord_state.have_seen_dimension_type) { PARSE_ERROR("invalid dimension literal") }
                else if (current_state == PARSE_STATE_TRANSFORM_SEEN_FIRST_OFF ||
                         current_state == PARSE_STATE_TRANSFORM_SEEN_POSITION_DIM)
                {
                    AT_OFFSET(SBinaryStatement, statement_header_offsets.back())
                        ->units[coord_state.coord_count] = UNIT_CHARS;
                }
                else if (current_state == PARSE_STATE_TRANSFORM_SEEN_SECOND_OFF ||
                         current_state == PARSE_STATE_TRANSFORM_SEEN_SIZE_DIM)
                {
                    AT_OFFSET(SBinaryStatement, statement_header_offsets.back())
                        ->units[coord_state.coord_count + 2] = UNIT_CHARS;
                }
                coord_state.have_seen_dimension_type = true;
                coord_state.is_first_char_of_literal = false;
            }
            else if (current_char == '%')
            {
                if (current_state == PARSE_STATE_ARGUMENTS_SEEN_VALUE)
                {
                    PARSE_ERROR("dimension unit types are not permitted in a coordinate literal")
                }
                else if (coord_state.have_seen_dimension_type) { PARSE_ERROR("invalid dimension literal") }
                else if (current_state == PARSE_STATE_TRANSFORM_SEEN_FIRST_OFF ||
                         current_state == PARSE_STATE_TRANSFORM_SEEN_POSITION_DIM)
                {
                    AT_OFFSET(SBinaryStatement, statement_header_offsets.back())
                        ->units[coord_state.coord_count] = UNIT_PERCENT;
                }
                else if (current_state == PARSE_STATE_TRANSFORM_SEEN_SECOND_OFF ||
                         current_state == PARSE_STATE_TRANSFORM_SEEN_SIZE_DIM)
                {
                    AT_OFFSET(SBinaryStatement, statement_header_offsets.back())
                        ->units[coord_state.coord_count + 2] = UNIT_PERCENT;
                }
                coord_state.have_seen_dimension_type = true;
                coord_state.is_first_char_of_literal = false;
            }
            else if (current_char_type == CHAR_TYPE_WHITESPACE)
            {
                // do nothing at all
            }
            else
            {
                PARSE_ERROR("unexpected token within coordinate/dimension literal")
            }
            break;
        case TOKEN_TYPE_WHITESPACE:
            if (current_char_type == CHAR_TYPE_WHITESPACE)
            {
                // literally do nothing, whitespace is discarded
            }
            else
            {
                // we're onto the next token, so throw this one away and set the restart flag
                current_token_type  = TOKEN_TYPE_NOTHING;
                needs_token_restart = true;
            }
            break;
        case TOKEN_TYPE_NOTHING:
            // we aren't working on any token right now, so run the restart code
            needs_token_restart = true;
            break;
        case TOKEN_TYPE_IDENTIFIER:
            if (current_char_type == CHAR_TYPE_ALPHABETIC || current_char_type == CHAR_TYPE_NUMERIC ||
                current_char == '_')
            {
                // alphabetic, numeric, and underscore characters are allowed in an identifier, so add it
                if (current_state == PARSE_STATE_SEEN_TYPEID)
                {
                    // add the character to the back of the byte data temporarily
                    text_buffer.push_back(current_char);
                }
                else if (current_state == PARSE_STATE_SEEN_NAME ||
                         current_state == PARSE_STATE_SEEN_TRANSFORM_AND_NAME)
                {
                    // add the character to the back of the byte data
                    byte_data.push_back(static_cast<uint8_t>(current_char));
                    ++scratch_counter;
                }
                else if (current_state == PARSE_STATE_ARGUMENTS_SEEN_ID)
                {
                    text_buffer.push_back(current_char);
                }
                else
                {
                    text_buffer.push_back(current_char);
                }
            }
            else
            {
                // we must be onto the next token now, so finalise the identifier (type, name, argument,
                // enum value) and set the restart flag
                needs_token_restart = true;
                if (current_state == PARSE_STATE_SEEN_NAME ||
                    current_state == PARSE_STATE_SEEN_TRANSFORM_AND_NAME)
                {
                    AT_OFFSET(SBinaryStatement, statement_header_offsets.back())->name_size =
                        static_cast<uint16_t>(scratch_counter);
                    scratch_counter = 0;
                }
                else if (current_state == PARSE_STATE_SEEN_TYPEID)
                {
                    // set the type hash to be the hash of the characters we just extracted
                    AT_OFFSET(SBinaryStatement, statement_header_offsets.back())->type_hash =
                        calculateStatementTypeHash(reinterpret_cast<const char*>(text_buffer.c_str()),
                            text_buffer.size());
                }
                else if (current_state == PARSE_STATE_ARGUMENTS_SEEN_ID)
                {
                    AT_OFFSET(SBinaryArgument, arg_header_offset)->identifier_hash =
                        calculateArgumentIdentifierHash(reinterpret_cast<const char*>(text_buffer.c_str()),
                            text_buffer.size());
                }
                else if (current_state == PARSE_STATE_TRANSFORM_SEEN_FIRST_ANC ||
                         current_state == PARSE_STATE_TRANSFORM_SEEN_ANCHOR)
                {
                    const TAnchor anchor = matchAnchorEnum(text_buffer);
                    if (anchor == static_cast<TAnchor>(-1))
                    {
                        PARSE_ERROR("unrecognised anchor enum value")
                    }
                    AT_OFFSET(SBinaryStatement, statement_header_offsets.back())->anchors[0] = anchor;
                }
                else if (current_state == PARSE_STATE_TRANSFORM_SEEN_SECOND_ANC ||
                         current_state == PARSE_STATE_TRANSFORM_SEEN_PIVOT)
                {
                    const TAnchor anchor = matchAnchorEnum(text_buffer);
                    if (anchor == static_cast<TAnchor>(-1))
                    {
                        PARSE_ERROR("unrecognised anchor enum value")
                    }
                    AT_OFFSET(SBinaryStatement, statement_header_offsets.back())->anchors[1] = anchor;
                }
                else
                {
                    PARSE_ERROR("an identifier is forbidden here")
                }
            }
            break;
        case TOKEN_TYPE_CONNECTOR:
        default:
            // this should literally never happen lmao
            RAIL_NEVER(true, "invalid current token type state, suspected stack corruption")
        }

        // token restart - handling the start of new token:
        //     - if the current token type is not nothing, last token type set to current
        //     (last token type now holds whatever was previously being tracked, possibly it already
        //     held it if we were doing a string, etc)
        //     - figure out what token type we're starting now, based on the current char type and the
        //     current parse state, last token type (e.g. last token type was connector, current char is a
        //     quote, so we are starting a string)
        //     - decide if that is allowed (e.g. last token type was an identifier, current char is
        //     comma which is not allowed)
        //     - update the current (new) token type, state, etc
        if (needs_token_restart)
        {
            if (current_token_type != TOKEN_TYPE_NOTHING)
            {
                // push current tracked token type into history, as long as it's not a nothing burger
                last_token_type = current_token_type;
            }

            switch (current_char_type)
            {
            case CHAR_TYPE_WHITESPACE:
                // next token will be whitespace. who care
                current_token_type = TOKEN_TYPE_WHITESPACE;
                break;
            case CHAR_TYPE_ALPHABETIC:
                if ((current_state == PARSE_STATE_TOP_LEVEL) ||
                    (current_state == PARSE_STATE_TRAVERSING_TO_CHILDREN &&
                        last_token_type == TOKEN_TYPE_CONNECTOR &&
                        last_meaningful_char_type == CHAR_TYPE_OPEN_CBRACE))
                {
                    // starting off strong top-level with a type id
                    // OR
                    // type identifier for the first of a series of children
                    current_state      = PARSE_STATE_SEEN_TYPEID;
                    current_token_type = TOKEN_TYPE_IDENTIFIER;
                }
                else if (current_state == PARSE_STATE_SEEN_TYPEID &&
                         last_token_type == TOKEN_TYPE_IDENTIFIER)
                {
                    // already seen the type id, now a name for the widget is specified
                    current_state      = PARSE_STATE_SEEN_NAME;
                    current_token_type = TOKEN_TYPE_IDENTIFIER;
                }
                else if (current_state == PARSE_STATE_SEEN_TRANSFORM &&
                         last_token_type == TOKEN_TYPE_CONNECTOR &&
                         last_meaningful_char_type == CHAR_TYPE_CLOSE_SBRACKET)
                {
                    // already seen the transform (and type id), now a name for the widget is specified
                    current_state      = PARSE_STATE_SEEN_TRANSFORM_AND_NAME;
                    current_token_type = TOKEN_TYPE_IDENTIFIER;
                }
                else if (current_state == PARSE_STATE_ARGUMENTS_SEEN_VALUE &&
                         last_token_type == TOKEN_TYPE_CONNECTOR &&
                         last_meaningful_char_type == CHAR_TYPE_COMMA)
                {
                    // argument identifier for the next arg after a comma
                    current_state      = PARSE_STATE_ARGUMENTS_SEEN_ID;
                    current_token_type = TOKEN_TYPE_IDENTIFIER;
                }
                else if (current_state == PARSE_STATE_INSIDE_ARGUMENTS &&
                         last_token_type == TOKEN_TYPE_CONNECTOR &&
                         last_meaningful_char_type == CHAR_TYPE_OPEN_BRACKET)
                {
                    // argument identifier for the first arg after the open bracket
                    current_state      = PARSE_STATE_ARGUMENTS_SEEN_ID;
                    current_token_type = TOKEN_TYPE_IDENTIFIER;
                }
                else if (current_state == PARSE_STATE_INSIDE_TRANSFORM &&
                         last_token_type == TOKEN_TYPE_CONNECTOR &&
                         last_meaningful_char_type == CHAR_TYPE_OPEN_SBRACKET)
                {
                    // first anchor enum for anchor-offset transform mode, after open square bracket
                    current_state      = PARSE_STATE_TRANSFORM_SEEN_FIRST_ANC;
                    current_token_type = TOKEN_TYPE_IDENTIFIER;
                }
                else if (current_state == PARSE_STATE_TRANSFORM_SEEN_FIRST_OFF &&
                         last_token_type == TOKEN_TYPE_CONNECTOR &&
                         last_meaningful_char_type == CHAR_TYPE_COMMA)
                {
                    // second anchor enum for anchor-offset transform mode, after first offset
                    current_state      = PARSE_STATE_TRANSFORM_SEEN_SECOND_ANC;
                    current_token_type = TOKEN_TYPE_IDENTIFIER;
                }
                else if (current_state == PARSE_STATE_TRANSFORM_SEEN_SIZE_DIM &&
                         last_token_type == TOKEN_TYPE_CONNECTOR &&
                         last_meaningful_char_type == CHAR_TYPE_COMMA)
                {
                    // anchor enum for position-size transform mode, after size dimension
                    current_state      = PARSE_STATE_TRANSFORM_SEEN_ANCHOR;
                    current_token_type = TOKEN_TYPE_IDENTIFIER;
                }
                else if (current_state == PARSE_STATE_TRANSFORM_SEEN_ANCHOR &&
                         last_token_type == TOKEN_TYPE_CONNECTOR &&
                         last_meaningful_char_type == CHAR_TYPE_COMMA)
                {
                    // pivot enum for position-size transform mode, after anchor
                    current_state      = PARSE_STATE_TRANSFORM_SEEN_PIVOT;
                    current_token_type = TOKEN_TYPE_IDENTIFIER;
                }
                else
                {
                    // otherwise, identifier is not permitted here
                    PARSE_ERROR("an identifier is not allowed here")
                }
                break;
            case CHAR_TYPE_DASH:
            case CHAR_TYPE_NUMERIC:
                if (current_state == PARSE_STATE_ARGUMENTS_SEEN_ID &&
                    last_token_type == TOKEN_TYPE_CONNECTOR && last_meaningful_char_type == CHAR_TYPE_COLON)
                {
                    // dash/numeric character starting an int literal after an arg id and a colon
                    current_state      = PARSE_STATE_ARGUMENTS_SEEN_VALUE;
                    current_token_type = TOKEN_TYPE_INT;
                }
                else
                {
                    // otherwise, int literal not allowed here (coords handled separately)
                    PARSE_ERROR("a numeric literal is not allowed here")
                }
                break;
            case CHAR_TYPE_QUOTE:
                if (current_state == PARSE_STATE_ARGUMENTS_SEEN_ID &&
                    last_token_type == TOKEN_TYPE_CONNECTOR && last_meaningful_char_type == CHAR_TYPE_COLON)
                {
                    // quote beginning a string literal after an arg id and a colon
                    current_state      = PARSE_STATE_ARGUMENTS_SEEN_VALUE;
                    current_token_type = TOKEN_TYPE_STRING;
                }
                else
                {
                    // otherwise, string literal not allowed here
                    PARSE_ERROR("a string literal is not allowed here")
                }
                break;
            case CHAR_TYPE_OPEN_ABRACKET:
                if (current_state == PARSE_STATE_ARGUMENTS_SEEN_ID &&
                    last_token_type == TOKEN_TYPE_CONNECTOR && last_meaningful_char_type == CHAR_TYPE_COLON)
                {
                    // angle bracket starts a coordinate literal after an arg id and a colon
                    current_state      = PARSE_STATE_ARGUMENTS_SEEN_VALUE;
                    current_token_type = TOKEN_TYPE_COORDINATE;
                }
                else if (current_state == PARSE_STATE_INSIDE_TRANSFORM &&
                         last_token_type == TOKEN_TYPE_CONNECTOR &&
                         last_meaningful_char_type == CHAR_TYPE_OPEN_SBRACKET)
                {
                    // angle bracket starts position dimension literal after square bracket
                    current_state      = PARSE_STATE_TRANSFORM_SEEN_POSITION_DIM;
                    current_token_type = TOKEN_TYPE_COORDINATE;
                }
                else if (current_state == PARSE_STATE_TRANSFORM_SEEN_POSITION_DIM &&
                         last_token_type == TOKEN_TYPE_CONNECTOR &&
                         last_meaningful_char_type == CHAR_TYPE_COMMA)
                {
                    // angle bracket starts size dimension literal after position dimension and comma
                    current_state      = PARSE_STATE_TRANSFORM_SEEN_SIZE_DIM;
                    current_token_type = TOKEN_TYPE_COORDINATE;
                }
                else if (current_state == PARSE_STATE_TRANSFORM_SEEN_FIRST_ANC &&
                         last_token_type == TOKEN_TYPE_CONNECTOR &&
                         last_meaningful_char_type == CHAR_TYPE_COMMA)
                {
                    // angle bracket starts first offset dimension literal after first anchor and comma
                    current_state      = PARSE_STATE_TRANSFORM_SEEN_FIRST_OFF;
                    current_token_type = TOKEN_TYPE_COORDINATE;
                }
                else if (current_state == PARSE_STATE_TRANSFORM_SEEN_SECOND_ANC &&
                         last_token_type == TOKEN_TYPE_CONNECTOR &&
                         last_meaningful_char_type == CHAR_TYPE_COMMA)
                {
                    // angle bracket starts second offset dimension literal after second anchor and comma
                    current_state      = PARSE_STATE_TRANSFORM_SEEN_SECOND_OFF;
                    current_token_type = TOKEN_TYPE_COORDINATE;
                }
                else
                {
                    // otherwise no coordinate literal for you
                    PARSE_ERROR("a coordinate literal is not allowed here")
                }
                break;
            case CHAR_TYPE_CLOSE_ABRACKET:
                // you can't have an orphaned angle bracket that's ILLEGAL (it will be handled by the
                // coordinate extractor)
                PARSE_ERROR("unexpected '>' token")
            case CHAR_TYPE_SLASH:
                // starting a comment, token parsing stage will handle the will-they-won't-they of
                // single-line or multi-line
                current_token_type = TOKEN_TYPE_COMMENT_STARTER;
                break;
            case CHAR_TYPE_STAR:
                // you can't have an orphaned star, you will be killed on sight
                PARSE_ERROR("unexpected '*' token")
            case CHAR_TYPE_DOT:
                // you also can't have an orphaned dot token
                PARSE_ERROR("unexpected '.' token")
            case CHAR_TYPE_COMMA:
                if (current_state == PARSE_STATE_ARGUMENTS_SEEN_VALUE &&
                    last_token_type == TOKEN_TYPE_FLOAT)
                {
                    // comma after float literal argument value
                    force_last_meaningful_char_type = true;
                }
                else if (current_state == PARSE_STATE_ARGUMENTS_SEEN_VALUE &&
                         last_token_type == TOKEN_TYPE_COORDINATE)
                {
                    // comma after coordinate literal argument value
                    force_last_meaningful_char_type = true;
                }
                else if (current_state == PARSE_STATE_ARGUMENTS_SEEN_VALUE &&
                         last_token_type == TOKEN_TYPE_INT)
                {
                    // comma after int literal argument value
                    force_last_meaningful_char_type = true;
                }
                else if (current_state == PARSE_STATE_ARGUMENTS_SEEN_VALUE &&
                         last_token_type == TOKEN_TYPE_STRING)
                {
                    // comma after string literal argument value
                    force_last_meaningful_char_type = true;
                }
                else if (current_state == PARSE_STATE_TRANSFORM_SEEN_FIRST_ANC &&
                         last_token_type == TOKEN_TYPE_IDENTIFIER)
                {
                    // comma after transform first anchor enum identifier
                    force_last_meaningful_char_type = true;
                }
                else if (current_state == PARSE_STATE_TRANSFORM_SEEN_FIRST_OFF &&
                         last_token_type == TOKEN_TYPE_COORDINATE)
                {
                    // comma after transform first offset dimension literal
                    force_last_meaningful_char_type = true;
                }
                else if (current_state == PARSE_STATE_TRANSFORM_SEEN_SECOND_ANC &&
                         last_token_type == TOKEN_TYPE_IDENTIFIER)
                {
                    // comma after transform second anchor enum identifier
                    force_last_meaningful_char_type = true;
                }
                else if (current_state == PARSE_STATE_TRANSFORM_SEEN_POSITION_DIM &&
                         last_token_type == TOKEN_TYPE_COORDINATE)
                {
                    // comma after transform position dimension literal
                    force_last_meaningful_char_type = true;
                }
                else if (current_state == PARSE_STATE_TRANSFORM_SEEN_SIZE_DIM &&
                         last_token_type == TOKEN_TYPE_COORDINATE)
                {
                    // comma after transform size dimension literal
                    force_last_meaningful_char_type = true;
                }
                else if (current_state == PARSE_STATE_TRANSFORM_SEEN_ANCHOR &&
                         last_token_type == TOKEN_TYPE_IDENTIFIER)
                {
                    // comma after transform anchor enum identifier
                    force_last_meaningful_char_type = true;
                }
                else
                {
                    // otherwise, no commas allowed
                    PARSE_ERROR("unexpected ',' token")
                }
                break;
            case CHAR_TYPE_COLON:
                if (current_state == PARSE_STATE_ARGUMENTS_SEEN_ID &&
                    last_token_type == TOKEN_TYPE_IDENTIFIER)
                {
                    // colon after argument identifier (before the argument value)
                    force_last_meaningful_char_type = true;
                }
                else
                {
                    // otherwise, colon is invalid
                    PARSE_ERROR("unexpected ':' token")
                }
                break;
            case CHAR_TYPE_SEMICOLON:
                if ((current_state == PARSE_STATE_SEEN_ARGUMENTS &&
                        last_token_type == TOKEN_TYPE_CONNECTOR &&
                        last_meaningful_char_type == CHAR_TYPE_CLOSE_BRACKET) ||
                    (current_state == PARSE_STATE_SEEN_CHILDREN &&
                        last_token_type == TOKEN_TYPE_CONNECTOR &&
                        last_meaningful_char_type == CHAR_TYPE_CLOSE_CBRACE))
                {
                    // semicolon after the end of the argument list close bracket, back to top level
                    // OR
                    // semicolon after the end of the child list close curly brace, back to top level
                    current_state                   = PARSE_STATE_TOP_LEVEL;
                    force_last_meaningful_char_type = true;
                    auto statement         = AT_OFFSET(SBinaryStatement, statement_header_offsets.back());
                    statement->parity_bits = validateParity(reinterpret_cast<const uint16_t*>(statement),
                        sizeof(SBinaryStatement) / sizeof(uint16_t));
                    statement_header_offsets.pop_back();
                }
                else if (current_state == PARSE_STATE_TOP_LEVEL &&
                         last_token_type == TOKEN_TYPE_CONNECTOR &&
                         last_meaningful_char_type == CHAR_TYPE_SEMICOLON)
                {
                    // semicolon out in the wild, stay at top level
                    force_last_meaningful_char_type = true;
                }
                else
                {
                    // otherwise, semicolon doesn't belong here
                    PARSE_ERROR("unexpected ';' token")
                }
                break;
            case CHAR_TYPE_OPEN_BRACKET:
                if (current_state == PARSE_STATE_SEEN_TYPEID && last_token_type == TOKEN_TYPE_IDENTIFIER)
                {
                    // open bracket after type identifier, we are looking for arguments now
                    current_state                   = PARSE_STATE_INSIDE_ARGUMENTS;
                    force_last_meaningful_char_type = true;
                }
                else if (current_state == PARSE_STATE_SEEN_NAME && last_token_type == TOKEN_TYPE_IDENTIFIER)
                {
                    // open bracket after widget name, we are looking for arguments now
                    current_state                   = PARSE_STATE_INSIDE_ARGUMENTS;
                    force_last_meaningful_char_type = true;
                }
                else if (current_state == PARSE_STATE_SEEN_TRANSFORM &&
                         last_token_type == TOKEN_TYPE_CONNECTOR &&
                         last_meaningful_char_type == CHAR_TYPE_CLOSE_SBRACKET)
                {
                    // open bracket after transform close square bracket, we are looking for arguments now
                    current_state                   = PARSE_STATE_INSIDE_ARGUMENTS;
                    force_last_meaningful_char_type = true;
                }
                else if (current_state == PARSE_STATE_SEEN_TRANSFORM_AND_NAME &&
                         last_token_type == TOKEN_TYPE_IDENTIFIER)
                {
                    // open bracket after name and transform, we are looking for arguments now
                    current_state                   = PARSE_STATE_INSIDE_ARGUMENTS;
                    force_last_meaningful_char_type = true;
                }
                else
                {
                    // otherwise, open bracket not allowed
                    PARSE_ERROR("unexpected '(' token")
                }
                break;
            case CHAR_TYPE_CLOSE_BRACKET:
                if (current_state == PARSE_STATE_ARGUMENTS_SEEN_VALUE &&
                    last_token_type == TOKEN_TYPE_FLOAT)
                {
                    // close bracket after float literal argument value, args are done
                    current_state                   = PARSE_STATE_SEEN_ARGUMENTS;
                    force_last_meaningful_char_type = true;
                }
                else if (current_state == PARSE_STATE_ARGUMENTS_SEEN_VALUE &&
                         last_token_type == TOKEN_TYPE_COORDINATE)
                {
                    // close bracket after coordinate literal argument value, args are done
                    current_state                   = PARSE_STATE_SEEN_ARGUMENTS;
                    force_last_meaningful_char_type = true;
                }
                else if (current_state == PARSE_STATE_ARGUMENTS_SEEN_VALUE &&
                         last_token_type == TOKEN_TYPE_INT)
                {
                    // close bracket after int literal argument value, args are done
                    current_state                   = PARSE_STATE_SEEN_ARGUMENTS;
                    force_last_meaningful_char_type = true;
                }
                else if (current_state == PARSE_STATE_ARGUMENTS_SEEN_VALUE &&
                         last_token_type == TOKEN_TYPE_STRING)
                {
                    // close bracket after string literal argument value, args are done
                    current_state                   = PARSE_STATE_SEEN_ARGUMENTS;
                    force_last_meaningful_char_type = true;
                }
                else if (current_state == PARSE_STATE_INSIDE_ARGUMENTS &&
                         last_token_type == TOKEN_TYPE_CONNECTOR &&
                         last_meaningful_char_type == CHAR_TYPE_OPEN_BRACKET)
                {
                    // close bracket after open bracket, args are already one
                    current_state                   = PARSE_STATE_SEEN_ARGUMENTS;
                    force_last_meaningful_char_type = true;
                }
                else
                {
                    // otherwise, a close bracket is invalid
                    PARSE_ERROR("unexpected ')' token")
                }
                break;
            case CHAR_TYPE_OPEN_CBRACE:
                if (current_state == PARSE_STATE_SEEN_ARGUMENTS &&
                    last_token_type == TOKEN_TYPE_CONNECTOR &&
                    last_meaningful_char_type == CHAR_TYPE_CLOSE_BRACKET)
                {
                    // opening curly brace after the argument list, we are starting to traverse children
                    ++child_depth;
                    current_state                   = PARSE_STATE_TRAVERSING_TO_CHILDREN;
                    force_last_meaningful_char_type = true;
                }
                else
                {
                    // otherwise, open curly is not valid
                    PARSE_ERROR("unexpected '{' token")
                }
                break;
            case CHAR_TYPE_CLOSE_CBRACE:
                if (current_state == PARSE_STATE_TRAVERSING_TO_CHILDREN &&
                    last_token_type == TOKEN_TYPE_CONNECTOR &&
                    last_meaningful_char_type == CHAR_TYPE_OPEN_CBRACE)
                {
                    // closing curly brace after the opening brace, no children, but we're done
                    --child_depth;
                    current_state                   = PARSE_STATE_SEEN_CHILDREN;
                    force_last_meaningful_char_type = true;
                }
                else if (current_state == PARSE_STATE_TOP_LEVEL &&
                         last_token_type == TOKEN_TYPE_CONNECTOR &&
                         last_meaningful_char_type == CHAR_TYPE_SEMICOLON)
                {
                    // closing curly brace after a semicolon, we're done traversing children
                    --child_depth;
                    current_state                   = PARSE_STATE_SEEN_CHILDREN;
                    force_last_meaningful_char_type = true;
                }
                else
                {
                    // otherwise, close curly brace is invalid
                    PARSE_ERROR("unexpected '}' token")
                }
                break;
            case CHAR_TYPE_OPEN_SBRACKET:
                if (current_state == PARSE_STATE_SEEN_TYPEID && last_token_type == TOKEN_TYPE_IDENTIFIER)
                {
                    // start of the transform block after type identifier
                    current_state                   = PARSE_STATE_INSIDE_TRANSFORM;
                    force_last_meaningful_char_type = true;
                }
                else
                {
                    // otherwise, square bracket not allowed
                    PARSE_ERROR("unexpected '[' token")
                }
                break;
            case CHAR_TYPE_CLOSE_SBRACKET:
                if (current_state == PARSE_STATE_TRANSFORM_SEEN_SIZE_DIM &&
                    last_token_type == TOKEN_TYPE_COORDINATE)
                {
                    // transform ending after size dimension, we have a short-hand position-size transform
                    AT_OFFSET(SBinaryStatement, statement_header_offsets.back())->transform_mode =
                        LAYOUT_POSITION_SIZE;
                    current_state                   = PARSE_STATE_SEEN_TRANSFORM;
                    force_last_meaningful_char_type = true;
                }
                else if (current_state == PARSE_STATE_TRANSFORM_SEEN_PIVOT &&
                         last_token_type == TOKEN_TYPE_IDENTIFIER)
                {
                    // transform ending after pivot enum, we have a position-size transform
                    AT_OFFSET(SBinaryStatement, statement_header_offsets.back())->transform_mode =
                        LAYOUT_POSITION_SIZE;
                    current_state                   = PARSE_STATE_SEEN_TRANSFORM;
                    force_last_meaningful_char_type = true;
                }
                else if (current_state == PARSE_STATE_TRANSFORM_SEEN_SECOND_OFF &&
                         last_token_type == TOKEN_TYPE_COORDINATE)
                {
                    // transform ending after second offset dimension, we have an anchor-offset transform
                    AT_OFFSET(SBinaryStatement, statement_header_offsets.back())->transform_mode =
                        LAYOUT_ANCHOR_OFFSET;
                    current_state                   = PARSE_STATE_SEEN_TRANSFORM;
                    force_last_meaningful_char_type = true;
                }
                else
                {
                    // otherwise, can't close the square bracket here
                    PARSE_ERROR("unexpected ']' token")
                }
                break;
            case CHAR_TYPE_INVALID:
            default:
                // invalid characters are not allowed outside string literals or other special cases
                PARSE_ERROR("illegal token")
            }

            if (force_last_meaningful_char_type)
            {
                // for connectors, forcibly push it into the history, even though the token type will be
                // NOTHING
                last_token_type           = TOKEN_TYPE_CONNECTOR;
                current_token_type        = TOKEN_TYPE_NOTHING;
                last_meaningful_char_type = current_char_type;
            }

            // switch on (new) current token type - handle new token startup:
            //     - perform first-pass setup for whatever token type is now current (e.g. for a string
            //     prepare the buffer, for the start of an id add the first char to the id buffer, etc)
            switch (current_token_type)
            {
            case TOKEN_TYPE_IDENTIFIER:
                // push the first letter into the new identifier string
                if (current_state == PARSE_STATE_SEEN_TYPEID)
                {
                    statement_header_offsets.push_back(static_cast<uint32_t>(byte_data.size()));
                    if (child_depth > 0)
                    {
                        AT_OFFSET(SBinaryStatement,
                            statement_header_offsets[statement_header_offsets.size() - 2])
                            ->child_count++;
                    }
                    else
                    {
                        AT_OFFSET(SBinaryScreenplay, 0)->top_level_widget_count++;
                    }
                    RESERVE_BYTES(SBinaryStatement);

                    // add the character to the back of the byte data temporarily
                    text_buffer.clear();
                    text_buffer.push_back(current_char);
                }
                else if (current_state == PARSE_STATE_SEEN_NAME ||
                         current_state == PARSE_STATE_SEEN_TRANSFORM_AND_NAME)
                {
                    scratch_counter = 0;

                    // add the character to the back of the byte data
                    byte_data.push_back(static_cast<uint8_t>(current_char));
                    ++scratch_counter;
                }
                else if (current_state == PARSE_STATE_ARGUMENTS_SEEN_ID)
                {
                    arg_header_offset = static_cast<uint32_t>(byte_data.size());
                    AT_OFFSET(SBinaryStatement, statement_header_offsets.back())->arg_count++;
                    RESERVE_BYTES(SBinaryArgument);

                    text_buffer.clear();
                    text_buffer.push_back(current_char);
                }
                else
                {
                    text_buffer.clear();
                    text_buffer.push_back(current_char);
                }
                break;
            case TOKEN_TYPE_INT:
                // push the first digit (or the dash) into the new int value
                if (current_char_type == CHAR_TYPE_DASH)
                {
                    sign_flag                                              = -1;
                    AT_OFFSET(SBinaryArgument, arg_header_offset)->type_id = ARGUMENT_TYPE_INTEGER;
                    RESERVE_BYTES(int);
                }
                else
                {
                    sign_flag                                              = 1;
                    AT_OFFSET(SBinaryArgument, arg_header_offset)->type_id = ARGUMENT_TYPE_INTEGER;
                    RESERVE_BYTES(int);
                    *(STEP_BACK(int, 0)) = static_cast<int>(current_char - '0');
                }
                break;
            case TOKEN_TYPE_STRING:
                // clear the string (ignore the open quote)
                AT_OFFSET(SBinaryArgument, arg_header_offset)->type_id = ARGUMENT_TYPE_STRING;
                RESERVE_BYTES(uint16_t);
                break;
            case TOKEN_TYPE_COORDINATE:
                coord_state.already_seen_dot_in_literal = false;
                coord_state.is_first_char_of_literal    = true;
                coord_state.have_seen_dimension_type    = false;
                sign_flag                               = 1;
                scratch_counter                         = 10;
                coord_state.is_float                    = false;
                coord_state.coord_count                 = 0;
                break;
            case TOKEN_TYPE_COMMENT_STARTER:
            case TOKEN_TYPE_COMMENT_UNTIL_CLOSED:
            case TOKEN_TYPE_COMMENT_UNTIL_EOL:
            case TOKEN_TYPE_FLOAT:
            case TOKEN_TYPE_WHITESPACE:
            case TOKEN_TYPE_CONNECTOR:
            case TOKEN_TYPE_NOTHING:
            default:
                // nothing else requires any first-character initialisation as far as i know
                break;
            }
        }

        if (force_last_meaningful_char_type) { force_last_meaningful_char_type = false; }
        else if (current_token_type != TOKEN_TYPE_COMMENT_STARTER &&
                 current_token_type != TOKEN_TYPE_COMMENT_UNTIL_CLOSED &&
                 current_token_type != TOKEN_TYPE_COMMENT_UNTIL_EOL &&
                 current_token_type != TOKEN_TYPE_NOTHING && current_token_type != TOKEN_TYPE_WHITESPACE &&
                 !(current_token_type == TOKEN_TYPE_COORDINATE &&
                     current_char_type == CHAR_TYPE_WHITESPACE))
        {
            // otherwise, unless we're processing a fancy special ignore-me type token, push the current
            // character type into the history
            last_meaningful_char_type = current_char_type;
        }

        // handle line number and column number tracking
        if (current_char == '\n')
        {
            ++current_line;
            last_column    = current_column - 1;
            current_column = 0;
        }
        else if (current_char == '\r')
        {
            last_column    = current_column - 1;
            current_column = 0;
        }
        else
        {
            last_column = current_column;
            ++current_column;
        }

        // next character please (yum yum)
        current_char = stream_function();
    }

    if (child_depth != 0)
    {
        // there's an un-closed curly brace somewhere, we still seem to be inside a child array
        PARSE_ERROR("expected '}' token")
    }

    if (current_token_type == TOKEN_TYPE_COMMENT_UNTIL_CLOSED)
    {
        // if there's still an open comment, there's obviously something wrong
        PARSE_ERROR("unterminated multi-line comment")
    }
    else if (current_token_type != TOKEN_TYPE_NOTHING && current_token_type != TOKEN_TYPE_WHITESPACE &&
             current_token_type != TOKEN_TYPE_COMMENT_UNTIL_EOL)
    {
        // if we ended in the middle of a token that isn't a nothing-burger, then that's an error
        PARSE_ERROR("unexpected EOF")
    }

    // just one final check that we're in the top-level processing state
    if (current_state != PARSE_STATE_TOP_LEVEL) { PARSE_ERROR("unexpected EOF") }

    // finalise the screenplay header (oh im sorry i mean the root descriptor)
    RESERVE_BYTES(uint16_t);
    *(STEP_BACK(uint16_t, 0))                     = BINARY_END_SIG;
    AT_OFFSET(SBinaryScreenplay, 0)->total_length = static_cast<uint32_t>(byte_data.size());
    AT_OFFSET(SBinaryScreenplay, 0)->hash = calculateHash(byte_data.data() + sizeof(SBinaryScreenplay),
        byte_data.size() - sizeof(SBinaryScreenplay));

    // TODO: eliminate this copy, this is horrible
    uint8_t* buf = new uint8_t[byte_data.size()];
    memcpy(buf, byte_data.data(), byte_data.size());
    return { buf, byte_data.size() };
}
