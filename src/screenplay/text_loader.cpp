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

#define PARSE_ERROR(desc)                                                               \
    {                                                                                   \
        printf("Screenplay parsing error: " desc " (ln %u col %u)\n", current_line + 1, \
            current_column + 1);                                                        \
        __debugbreak();                                                                 \
        return { nullptr, 0 };                                                          \
    }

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

    // TODO: this is temporary for testing
    std::string temp_string;
    int temp_int            = 0;
    int temp_int_sign_flag  = 0;
    float temp_float        = 0.0f;
    IVec4 temp_icoord       = { 0, 0, 0, 0 };
    FVec4 temp_fcoord       = { 0, 0, 0, 0 };
    Vec4<TUnit> temp_ucoord = { UNIT_PIXELS, UNIT_PIXELS, UNIT_PIXELS, UNIT_PIXELS };
    uint8_t coord_elems     = 0;

    // TODO: document all of this much better!
    while (current_char != '\0')
    {
        const SCharType current_char_type = getCharType(current_char);
        bool needs_token_restart          = false;

        // switch on current token type - handling the current token processing:
        //     - depending on the token type, accumulate current char into ongoing tracking
        //     (id/string/float/int/coord extract)
        //     - depending on the token type, identify whether the current char means the start of a new
        //     token (if so, run token restart code)
        switch (current_token_type)
        {
        case TOKEN_TYPE_COMMENT_STARTER:
            if (current_char_type == CHAR_TYPE_SLASH) current_token_type = TOKEN_TYPE_COMMENT_UNTIL_EOL;
            else if (current_char_type == CHAR_TYPE_STAR)
                current_token_type = TOKEN_TYPE_COMMENT_UNTIL_CLOSED;
            else
            {
                if (current_column == 0)
                {
                    --current_line;
                    current_column = last_column;
                }
                else
                    --current_column;
                PARSE_ERROR("expected '//' or '/*' token")
            }
            needs_token_restart = false;
            break;
        case TOKEN_TYPE_COMMENT_UNTIL_CLOSED:
            // if the current char is a terminator then terminate and skip restart
            if (current_char_type == CHAR_TYPE_SLASH && last_comment_char_type == CHAR_TYPE_STAR)
                current_token_type = TOKEN_TYPE_NOTHING;
            last_comment_char_type = current_char_type;
            needs_token_restart    = false;
            break;
        case TOKEN_TYPE_COMMENT_UNTIL_EOL:
            // if the current char is EOL then terminate and skip restart
            if (current_char == '\n' || current_char == '\r') current_token_type = TOKEN_TYPE_NOTHING;
            needs_token_restart = false;
            break;
        case TOKEN_TYPE_STRING:
            // if the current char is close quote then finalise string, perform special terminate and skip
            // restart, otherwise if newline inside string then error, otherwise add current char to
            // extracted string
            if (current_char_type == CHAR_TYPE_QUOTE)
            {
                // TODO: finalise text
                printf("finished extracting string '%s'\n", temp_string.c_str());
                last_token_type    = TOKEN_TYPE_STRING;
                current_token_type = TOKEN_TYPE_NOTHING;
            }
            else if (current_char == '\n' || current_char == '\r')
            {
                PARSE_ERROR("unexpected newline within string literal")
            }
            else
                temp_string.push_back(current_char);
            needs_token_restart = false;
            break;
        case TOKEN_TYPE_FLOAT:
            // if the current char is numeric, continue extracting it to a float, otherwise we must have
            // reached the end of the token so run restart
            if (current_char_type == CHAR_TYPE_NUMERIC)
            {
                temp_float += static_cast<float>(current_char - '0') / static_cast<float>(temp_int);
                temp_int *= 10;
                needs_token_restart = false;
            }
            else if (current_char_type == CHAR_TYPE_DOT || current_char_type == CHAR_TYPE_DASH)
            {
                PARSE_ERROR("invalid float literal")
            }
            else
            {
                // TODO: finalise float
                temp_float *= static_cast<float>(temp_int_sign_flag);
                needs_token_restart = true;
                printf("finished extracting float '%f'\n", temp_float);
            }
            break;
        case TOKEN_TYPE_INT:
            // if the current char is numeric, continue extracting it to a float, otherwise if its a dot
            // then migrate to a float token, otherwise the token is ending so run restart
            if (current_char_type == CHAR_TYPE_NUMERIC)
            {
                temp_int *= 10;
                temp_int += static_cast<int>(current_char - '0');
                needs_token_restart = false;
            }
            else if (current_char_type == CHAR_TYPE_DOT)
            {
                temp_float          = static_cast<float>(temp_int);
                temp_int            = 10;
                current_token_type  = TOKEN_TYPE_FLOAT;
                needs_token_restart = false;
            }
            else if (current_char_type == CHAR_TYPE_DASH) { PARSE_ERROR("invalid int literal") }
            else if (last_meaningful_char_type == CHAR_TYPE_DASH) { PARSE_ERROR("unexpected '-' token") }
            else
            {
                temp_int *= temp_int_sign_flag;
                // TODO: finalise int
                needs_token_restart = true;
                printf("finished extracting int '%i'\n", temp_int);
            }
            break;
        case TOKEN_TYPE_COORDINATE:
            // TODO: coordinate extraction
            if (current_char_type == CHAR_TYPE_CLOSE_ABRACKET)
            {
                // TODO: finalise coordinate structure
                last_token_type    = TOKEN_TYPE_COORDINATE;
                current_token_type = TOKEN_TYPE_NOTHING;
                printf("finished extracting coordinate\n");
            }
            needs_token_restart = false;
            break;
        case TOKEN_TYPE_WHITESPACE:
            // if current char is whitespace do nothing, otherwise throw away current token and run restart
            if (current_char_type == CHAR_TYPE_WHITESPACE) needs_token_restart = false;
            else
            {
                current_token_type  = TOKEN_TYPE_NOTHING;
                needs_token_restart = true;
            }
            break;
        case TOKEN_TYPE_NOTHING:
            // token restart is needed
            needs_token_restart = true;
            break;
        case TOKEN_TYPE_IDENTIFIER:
            // if the current char type is alphanumeric/underscore then continue extracting it, otherwise a
            // new token is starting to run restart
            if (current_char_type == CHAR_TYPE_ALPHABETIC || current_char_type == CHAR_TYPE_NUMERIC ||
                current_char == '_')
            {
                temp_string.push_back(current_char);
                needs_token_restart = false;
            }
            else
            {
                // TODO: finalise identifier
                needs_token_restart = true;
                std::string type_str;
                // if (current_token_type == TOKEN_TYPE_NAME) type_str = "name";
                // else if (current_token_type == TOKEN_TYPE_ARGUMENT)
                //     type_str = "argument";
                // else if (current_token_type == TOKEN_TYPE_IDENTIFIER)
                //     type_str = "identifier";
                printf("finished extracting %s '%s'\n", type_str.c_str(), temp_string.c_str());
            }
            break;
        case TOKEN_TYPE_CONNECTOR: PARSE_ERROR("this token is not allowed here")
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
            if (current_token_type != TOKEN_TYPE_NOTHING) last_token_type = current_token_type;

            switch (current_char_type)
            {
            case CHAR_TYPE_WHITESPACE: current_token_type = TOKEN_TYPE_WHITESPACE; break;
            case CHAR_TYPE_ALPHABETIC:
                if (last_token_type == TOKEN_TYPE_INT)
                {
                    PARSE_ERROR("an identifier may not begin with a number")
                }

                if (current_state == PARSE_STATE_TOP_LEVEL)
                {
                    current_state      = PARSE_STATE_SEEN_TYPEID;
                    current_token_type = TOKEN_TYPE_IDENTIFIER;
                }
                else if (current_state == PARSE_STATE_SEEN_TYPEID &&
                         last_token_type == TOKEN_TYPE_IDENTIFIER)
                {
                    current_state      = PARSE_STATE_SEEN_NAME;
                    current_token_type = TOKEN_TYPE_IDENTIFIER;
                }
                else if (current_state == PARSE_STATE_SEEN_TRANSFORM &&
                         last_token_type == TOKEN_TYPE_CONNECTOR &&
                         last_meaningful_char_type == CHAR_TYPE_CLOSE_SBRACKET)
                {
                    current_state      = PARSE_STATE_SEEN_TRANSFORM_AND_NAME;
                    current_token_type = TOKEN_TYPE_IDENTIFIER;
                }
                else if (current_state == PARSE_STATE_ARGUMENTS_SEEN_VALUE &&
                         last_token_type == TOKEN_TYPE_CONNECTOR &&
                         last_meaningful_char_type == CHAR_TYPE_COMMA)
                {
                    current_state      = PARSE_STATE_ARGUMENTS_SEEN_ID;
                    current_token_type = TOKEN_TYPE_IDENTIFIER;
                }
                else if (current_state == PARSE_STATE_INSIDE_ARGUMENTS &&
                         last_token_type == TOKEN_TYPE_CONNECTOR &&
                         last_meaningful_char_type == CHAR_TYPE_OPEN_BRACKET)
                {
                    current_state      = PARSE_STATE_ARGUMENTS_SEEN_ID;
                    current_token_type = TOKEN_TYPE_IDENTIFIER;
                }
                else if (current_state == PARSE_STATE_TRAVERSING_TO_CHILDREN &&
                         last_token_type == TOKEN_TYPE_CONNECTOR &&
                         last_meaningful_char_type == CHAR_TYPE_OPEN_CBRACE)
                {
                    ++child_depth;
                    current_state      = PARSE_STATE_SEEN_TYPEID;
                    current_token_type = TOKEN_TYPE_IDENTIFIER;
                }
                else if (current_state == PARSE_STATE_INSIDE_TRANSFORM &&
                         last_token_type == TOKEN_TYPE_CONNECTOR &&
                         last_meaningful_char_type == CHAR_TYPE_OPEN_SBRACKET)
                {
                    current_state      = PARSE_STATE_TRANSFORM_SEEN_FIRST_ANC;
                    current_token_type = TOKEN_TYPE_IDENTIFIER;
                }
                else if (current_state == PARSE_STATE_TRANSFORM_SEEN_FIRST_OFF &&
                         last_token_type == TOKEN_TYPE_CONNECTOR &&
                         last_meaningful_char_type == CHAR_TYPE_COMMA)
                {
                    current_state      = PARSE_STATE_TRANSFORM_SEEN_SECOND_ANC;
                    current_token_type = TOKEN_TYPE_IDENTIFIER;
                }
                else if (current_state == PARSE_STATE_TRANSFORM_SEEN_SIZE_DIM &&
                         last_token_type == TOKEN_TYPE_CONNECTOR &&
                         last_meaningful_char_type == CHAR_TYPE_COMMA)
                {
                    current_state      = PARSE_STATE_TRANSFORM_SEEN_ANCHOR;
                    current_token_type = TOKEN_TYPE_IDENTIFIER;
                }
                else if (current_state == PARSE_STATE_TRANSFORM_SEEN_ANCHOR &&
                         last_token_type == TOKEN_TYPE_CONNECTOR &&
                         last_meaningful_char_type == CHAR_TYPE_COMMA)
                {
                    current_state      = PARSE_STATE_TRANSFORM_SEEN_PIVOT;
                    current_token_type = TOKEN_TYPE_IDENTIFIER;
                }
                else
                {
                    PARSE_ERROR("an identifier is not allowed here")
                }
                break;
            case CHAR_TYPE_DASH:
            case CHAR_TYPE_NUMERIC:
                if (current_state == PARSE_STATE_ARGUMENTS_SEEN_ID &&
                    last_token_type == TOKEN_TYPE_CONNECTOR && last_meaningful_char_type == CHAR_TYPE_COLON)
                {
                    current_state      = PARSE_STATE_ARGUMENTS_SEEN_VALUE;
                    current_token_type = TOKEN_TYPE_INT;
                }
                else
                {
                    PARSE_ERROR("a numeric literal is not allowed here")
                }
                break;
            case CHAR_TYPE_QUOTE:
                if (current_state == PARSE_STATE_ARGUMENTS_SEEN_ID &&
                    last_token_type == TOKEN_TYPE_CONNECTOR && last_meaningful_char_type == CHAR_TYPE_COLON)
                {
                    current_state      = PARSE_STATE_ARGUMENTS_SEEN_VALUE;
                    current_token_type = TOKEN_TYPE_STRING;
                }
                else
                {
                    PARSE_ERROR("a string literal is not allowed here")
                }
                break;
            case CHAR_TYPE_OPEN_ABRACKET:
                if (current_state == PARSE_STATE_ARGUMENTS_SEEN_ID &&
                    last_token_type == TOKEN_TYPE_CONNECTOR && last_meaningful_char_type == CHAR_TYPE_COLON)
                {
                    current_state      = PARSE_STATE_ARGUMENTS_SEEN_VALUE;
                    current_token_type = TOKEN_TYPE_COORDINATE;
                }
                else if (current_state == PARSE_STATE_INSIDE_TRANSFORM &&
                         last_token_type == TOKEN_TYPE_CONNECTOR &&
                         last_meaningful_char_type == CHAR_TYPE_OPEN_SBRACKET)
                {
                    current_state      = PARSE_STATE_TRANSFORM_SEEN_POSITION_DIM;
                    current_token_type = TOKEN_TYPE_COORDINATE;
                }
                else if (current_state == PARSE_STATE_TRANSFORM_SEEN_POSITION_DIM &&
                         last_token_type == TOKEN_TYPE_CONNECTOR &&
                         last_meaningful_char_type == CHAR_TYPE_COMMA)
                {
                    current_state      = PARSE_STATE_TRANSFORM_SEEN_SIZE_DIM;
                    current_token_type = TOKEN_TYPE_COORDINATE;
                }
                else if (current_state == PARSE_STATE_TRANSFORM_SEEN_FIRST_ANC &&
                         last_token_type == TOKEN_TYPE_CONNECTOR &&
                         last_meaningful_char_type == CHAR_TYPE_COMMA)
                {
                    current_state      = PARSE_STATE_TRANSFORM_SEEN_FIRST_OFF;
                    current_token_type = TOKEN_TYPE_COORDINATE;
                }
                else if (current_state == PARSE_STATE_TRANSFORM_SEEN_SECOND_ANC &&
                         last_token_type == TOKEN_TYPE_CONNECTOR &&
                         last_meaningful_char_type == CHAR_TYPE_COMMA)
                {
                    current_state      = PARSE_STATE_TRANSFORM_SEEN_SECOND_OFF;
                    current_token_type = TOKEN_TYPE_COORDINATE;
                }
                else
                {
                    PARSE_ERROR("a coordinate literal is not allowed here")
                }
                break;
            case CHAR_TYPE_CLOSE_ABRACKET: PARSE_ERROR("unexpected '>' token")
            case CHAR_TYPE_SLASH:          current_token_type = TOKEN_TYPE_COMMENT_STARTER; break;
            case CHAR_TYPE_STAR:           PARSE_ERROR("unexpected '*' token")
            case CHAR_TYPE_DOT:            PARSE_ERROR("unexpected '.' token")
            case CHAR_TYPE_COMMA:
                if (current_state == PARSE_STATE_ARGUMENTS_SEEN_VALUE &&
                    last_token_type == TOKEN_TYPE_FLOAT)
                {
                    force_last_meaningful_char_type = true;
                }
                else if (current_state == PARSE_STATE_ARGUMENTS_SEEN_VALUE &&
                         last_token_type == TOKEN_TYPE_COORDINATE)
                {
                    force_last_meaningful_char_type = true;
                }
                else if (current_state == PARSE_STATE_ARGUMENTS_SEEN_VALUE &&
                         last_token_type == TOKEN_TYPE_INT)
                {
                    force_last_meaningful_char_type = true;
                }
                else if (current_state == PARSE_STATE_ARGUMENTS_SEEN_VALUE &&
                         last_token_type == TOKEN_TYPE_STRING)
                {
                    force_last_meaningful_char_type = true;
                }
                else if (current_state == PARSE_STATE_TRANSFORM_SEEN_FIRST_ANC &&
                         last_token_type == TOKEN_TYPE_IDENTIFIER)
                {
                    force_last_meaningful_char_type = true;
                }
                else if (current_state == PARSE_STATE_TRANSFORM_SEEN_FIRST_OFF &&
                         last_token_type == TOKEN_TYPE_COORDINATE)
                {
                    force_last_meaningful_char_type = true;
                }
                else if (current_state == PARSE_STATE_TRANSFORM_SEEN_SECOND_ANC &&
                         last_token_type == TOKEN_TYPE_IDENTIFIER)
                {
                    force_last_meaningful_char_type = true;
                }
                else if (current_state == PARSE_STATE_TRANSFORM_SEEN_POSITION_DIM &&
                         last_token_type == TOKEN_TYPE_COORDINATE)
                {
                    force_last_meaningful_char_type = true;
                }
                else if (current_state == PARSE_STATE_TRANSFORM_SEEN_SIZE_DIM &&
                         last_token_type == TOKEN_TYPE_COORDINATE)
                {
                    force_last_meaningful_char_type = true;
                }
                else if (current_state == PARSE_STATE_TRANSFORM_SEEN_ANCHOR &&
                         last_token_type == TOKEN_TYPE_IDENTIFIER)
                {
                    force_last_meaningful_char_type = true;
                }
                else
                {
                    PARSE_ERROR("unexpected ',' token")
                }
                break;
            case CHAR_TYPE_COLON:
                if (current_state == PARSE_STATE_ARGUMENTS_SEEN_ID &&
                    last_token_type == TOKEN_TYPE_IDENTIFIER)
                {
                    force_last_meaningful_char_type = true;
                }
                else
                {
                    PARSE_ERROR("unexpected ':' token")
                }
                break;
            case CHAR_TYPE_SEMICOLON:
                if (current_state == PARSE_STATE_SEEN_ARGUMENTS &&
                    last_token_type == TOKEN_TYPE_CONNECTOR &&
                    last_meaningful_char_type == CHAR_TYPE_CLOSE_BRACKET)
                {
                    current_state                   = PARSE_STATE_TOP_LEVEL;
                    force_last_meaningful_char_type = true;
                }
                else if (current_state == PARSE_STATE_TOP_LEVEL &&
                         last_token_type == TOKEN_TYPE_CONNECTOR &&
                         last_meaningful_char_type == CHAR_TYPE_CLOSE_CBRACE)
                {
                    force_last_meaningful_char_type = true;
                }
                else if (current_state == PARSE_STATE_TOP_LEVEL &&
                         last_token_type == TOKEN_TYPE_CONNECTOR &&
                         last_meaningful_char_type == CHAR_TYPE_SEMICOLON)
                {
                    force_last_meaningful_char_type = true;
                }
                else if (current_state == PARSE_STATE_SEEN_CHILDREN &&
                         last_token_type == TOKEN_TYPE_CONNECTOR &&
                         last_meaningful_char_type == CHAR_TYPE_CLOSE_CBRACE)
                {
                    current_state                   = PARSE_STATE_TOP_LEVEL;
                    force_last_meaningful_char_type = true;
                }
                else
                {
                    PARSE_ERROR("unexpected ';' token")
                }
                break;
            case CHAR_TYPE_OPEN_BRACKET:
                if (current_state == PARSE_STATE_SEEN_TYPEID && last_token_type == TOKEN_TYPE_IDENTIFIER)
                {
                    current_state                   = PARSE_STATE_INSIDE_ARGUMENTS;
                    force_last_meaningful_char_type = true;
                }
                else if (current_state == PARSE_STATE_SEEN_NAME && last_token_type == TOKEN_TYPE_IDENTIFIER)
                {
                    current_state                   = PARSE_STATE_INSIDE_ARGUMENTS;
                    force_last_meaningful_char_type = true;
                }
                else if (current_state == PARSE_STATE_SEEN_TRANSFORM &&
                         last_token_type == TOKEN_TYPE_CONNECTOR &&
                         last_meaningful_char_type == CHAR_TYPE_CLOSE_SBRACKET)
                {
                    current_state                   = PARSE_STATE_INSIDE_ARGUMENTS;
                    force_last_meaningful_char_type = true;
                }
                else if (current_state == PARSE_STATE_SEEN_TRANSFORM_AND_NAME &&
                         last_token_type == TOKEN_TYPE_CONNECTOR &&
                         last_meaningful_char_type == CHAR_TYPE_CLOSE_SBRACKET)
                {
                    current_state                   = PARSE_STATE_INSIDE_ARGUMENTS;
                    force_last_meaningful_char_type = true;
                }
                else if (current_state == PARSE_STATE_SEEN_TRANSFORM_AND_NAME &&
                         last_token_type == TOKEN_TYPE_IDENTIFIER)
                {
                    current_state                   = PARSE_STATE_INSIDE_ARGUMENTS;
                    force_last_meaningful_char_type = true;
                }
                else
                {
                    PARSE_ERROR("unexpected '(' token")
                }
                break;
            case CHAR_TYPE_CLOSE_BRACKET:
                if (current_state == PARSE_STATE_ARGUMENTS_SEEN_VALUE &&
                    last_token_type == TOKEN_TYPE_FLOAT)
                {
                    current_state                   = PARSE_STATE_SEEN_ARGUMENTS;
                    force_last_meaningful_char_type = true;
                }
                else if (current_state == PARSE_STATE_ARGUMENTS_SEEN_VALUE &&
                         last_token_type == TOKEN_TYPE_COORDINATE)
                {
                    current_state                   = PARSE_STATE_SEEN_ARGUMENTS;
                    force_last_meaningful_char_type = true;
                }
                else if (current_state == PARSE_STATE_ARGUMENTS_SEEN_VALUE &&
                         last_token_type == TOKEN_TYPE_INT)
                {
                    current_state                   = PARSE_STATE_SEEN_ARGUMENTS;
                    force_last_meaningful_char_type = true;
                }
                else if (current_state == PARSE_STATE_ARGUMENTS_SEEN_VALUE &&
                         last_token_type == TOKEN_TYPE_STRING)
                {
                    current_state                   = PARSE_STATE_SEEN_ARGUMENTS;
                    force_last_meaningful_char_type = true;
                }
                else if (current_state == PARSE_STATE_INSIDE_ARGUMENTS &&
                         last_token_type == TOKEN_TYPE_CONNECTOR &&
                         last_meaningful_char_type == CHAR_TYPE_OPEN_BRACKET)
                {
                    current_state                   = PARSE_STATE_SEEN_ARGUMENTS;
                    force_last_meaningful_char_type = true;
                }
                else
                {
                    PARSE_ERROR("unexpected ')' token")
                }
                break;
            case CHAR_TYPE_OPEN_CBRACE:
                if (current_state == PARSE_STATE_SEEN_ARGUMENTS &&
                    last_token_type == TOKEN_TYPE_CONNECTOR &&
                    last_meaningful_char_type == CHAR_TYPE_CLOSE_BRACKET)
                {
                    current_state                   = PARSE_STATE_TRAVERSING_TO_CHILDREN;
                    force_last_meaningful_char_type = true;
                }
                else
                {
                    PARSE_ERROR("unexpected '{' token")
                }
                break;
            case CHAR_TYPE_CLOSE_CBRACE:
                if (current_state == PARSE_STATE_TRAVERSING_TO_CHILDREN &&
                    last_token_type == TOKEN_TYPE_CONNECTOR &&
                    last_meaningful_char_type == CHAR_TYPE_OPEN_CBRACE)
                {
                    current_state                   = PARSE_STATE_SEEN_CHILDREN;
                    force_last_meaningful_char_type = true;
                }
                else if (current_state == PARSE_STATE_TOP_LEVEL &&
                         last_token_type == TOKEN_TYPE_CONNECTOR &&
                         last_meaningful_char_type == CHAR_TYPE_SEMICOLON)
                {
                    --child_depth;
                    current_state                   = PARSE_STATE_SEEN_CHILDREN;
                    force_last_meaningful_char_type = true;
                }
                else
                {
                    PARSE_ERROR("unexpected '}' token")
                }
                break;
            case CHAR_TYPE_OPEN_SBRACKET:
                if (current_state == PARSE_STATE_SEEN_TYPEID && last_token_type == TOKEN_TYPE_IDENTIFIER)
                {
                    current_state                   = PARSE_STATE_INSIDE_TRANSFORM;
                    force_last_meaningful_char_type = true;
                }
                else
                {
                    PARSE_ERROR("unexpected '[' token")
                }
                break;
            case CHAR_TYPE_CLOSE_SBRACKET:
                if (current_state == PARSE_STATE_TRANSFORM_SEEN_SIZE_DIM &&
                    last_token_type == TOKEN_TYPE_COORDINATE)
                {
                    current_state                   = PARSE_STATE_SEEN_TRANSFORM;
                    force_last_meaningful_char_type = true;
                }
                else if (current_state == PARSE_STATE_TRANSFORM_SEEN_PIVOT &&
                         last_token_type == TOKEN_TYPE_IDENTIFIER)
                {
                    current_state                   = PARSE_STATE_SEEN_TRANSFORM;
                    force_last_meaningful_char_type = true;
                }
                else if (current_state == PARSE_STATE_TRANSFORM_SEEN_SECOND_OFF &&
                         last_token_type == TOKEN_TYPE_COORDINATE)
                {
                    current_state                   = PARSE_STATE_SEEN_TRANSFORM;
                    force_last_meaningful_char_type = true;
                }
                else
                {
                    PARSE_ERROR("unexpected ']' token")
                }
                break;
            case CHAR_TYPE_INVALID: PARSE_ERROR("illegal token")
            }

            // switch on (new) current token type - handle new token startup:
            //     - perform first-pass setup for whatever token type is now current (e.g. for a string
            //     prepare the buffer, for the start of an id add the first char to the id buffer, etc)
            switch (current_token_type)
            {
            case TOKEN_TYPE_IDENTIFIER:
                temp_string.clear();
                temp_string.push_back(current_char);
                break;
            case TOKEN_TYPE_INT:
                if (current_char_type == CHAR_TYPE_DASH)
                {
                    temp_int_sign_flag = -1;
                    temp_int           = 0;
                }
                else
                {
                    temp_int_sign_flag = 1;
                    temp_int           = static_cast<int>(current_char - '0');
                }
                break;
            case TOKEN_TYPE_STRING: temp_string.clear(); break;
            case TOKEN_TYPE_COORDINATE:
                // TODO: prep accumulator for coordinate decoding
                break;
            case TOKEN_TYPE_COMMENT_STARTER:
            case TOKEN_TYPE_COMMENT_UNTIL_CLOSED:
            case TOKEN_TYPE_COMMENT_UNTIL_EOL:
            case TOKEN_TYPE_FLOAT:
            case TOKEN_TYPE_WHITESPACE:
            case TOKEN_TYPE_CONNECTOR:
            case TOKEN_TYPE_NOTHING:
            default:                              break;
            }
        }

        if (force_last_meaningful_char_type)
        {
            last_token_type                 = TOKEN_TYPE_CONNECTOR;
            current_token_type              = TOKEN_TYPE_NOTHING;
            last_meaningful_char_type       = current_char_type;
            force_last_meaningful_char_type = false;
        }
        else if (current_token_type != TOKEN_TYPE_COMMENT_STARTER &&
                 current_token_type != TOKEN_TYPE_COMMENT_UNTIL_CLOSED &&
                 current_token_type != TOKEN_TYPE_COMMENT_UNTIL_EOL &&
                 current_token_type != TOKEN_TYPE_NOTHING && current_token_type != TOKEN_TYPE_WHITESPACE)
        {
            last_meaningful_char_type = current_char_type;
        }
        if (current_char == '\n')
        {
            ++current_line;
            last_column    = current_column - 1;
            current_column = 0;
            printf("started line %u\n", current_line);
        }
        else if (current_char == '\r')
        {
            last_column    = current_column - 1;
            current_column = 0;
            printf("restarted line %u\n", current_line);
        }
        else
        {
            last_column = current_column;
            ++current_column;
        }
        current_char = stream_function();
    }

    if (current_token_type == TOKEN_TYPE_COMMENT_UNTIL_CLOSED)
    {
        PARSE_ERROR("unterminated multi-line comment")
    }
    else if (current_token_type != TOKEN_TYPE_NOTHING && current_token_type != TOKEN_TYPE_WHITESPACE &&
             current_token_type != TOKEN_TYPE_COMMENT_UNTIL_EOL)
    {
        PARSE_ERROR("unexpected EOF")
    }

    if (current_state != PARSE_STATE_TOP_LEVEL) { PARSE_ERROR("unexpected EOF") }

    __debugbreak();
    return {};
}
