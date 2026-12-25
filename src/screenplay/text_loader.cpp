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

std::pair<uint8_t*, size_t> ScreenplayLoader_t::compileTreeFromCharStream(
    const std::function<char(void)>& stream_function)
{
    STokenType last_token_type    = TOKEN_TYPE_NOTHING;
    STokenType current_token_type = TOKEN_TYPE_NOTHING;
    char current_char             = stream_function();
    SCharType last_char_type      = CHAR_TYPE_INVALID;

    // TODO: this is temporary for testing
    std::string temp_string;
    int temp_int     = 0;
    float temp_float = 0.0f;

    // TODO: overhaul the token and char types, they're stupid
    while (current_char != '\0')
    {
        // TODO: parsing loop

        const SCharType current_char_type = getCharType(current_char);
        bool needs_token_restart          = false;

        // switch on current token type:
        //     - depending on the token type, accumulate current char into ongoing tracking
        //     (id/string/float/int/coord extract)
        //     - depending on the token type, identify whether the current char means the start of a new
        //     token (if so, run token restart code) (comments with terminators are NOT restarted,
        //     whitespace ending in a non-whitespace char is restarted, strings are not restarted,
        //     coordinates are not restarted everything else should restart i think)
        switch (current_token_type)
        {
        case TOKEN_TYPE_COMMENT_STARTER:
            if (current_char_type == CHAR_TYPE_SLASH) current_token_type = TOKEN_TYPE_COMMENT_UNTIL_EOL;
            else if (current_char_type == CHAR_TYPE_STAR)
                current_token_type = TOKEN_TYPE_COMMENT_UNTIL_CLOSED;
            else
            {
                // TODO: report an error, improperly opened comment
            }
            needs_token_restart = false;
            break;
        case TOKEN_TYPE_COMMENT_UNTIL_CLOSED:
            // if the current char is a terminator then terminate and skip restart
            if (current_char_type == CHAR_TYPE_SLASH && last_char_type == CHAR_TYPE_STAR)
                current_token_type = TOKEN_TYPE_NOTHING;
            needs_token_restart = false;
            break;
        case TOKEN_TYPE_COMMENT_UNTIL_EOL:
            // if the current char is EOL then terminate and skip restart
            if (current_char == '\n' || current_char == '\r') current_token_type = TOKEN_TYPE_NOTHING;
            needs_token_restart = false;
            break;
        case TOKEN_TYPE_TEXT:
            // if the current char is close quote then finalise string, perform special terminate and skip
            // restart, otherwise if newline inside string then error, otherwise add current char to
            // extracted string
            if (current_char_type == CHAR_TYPE_QUOTE)
            {
                // TODO: finalise text
                printf("finished extracting string '%s'\n", temp_string.c_str());
                last_token_type    = TOKEN_TYPE_TEXT;
                current_token_type = TOKEN_TYPE_NOTHING;
            }
            else if (current_char == '\n' || current_char == '\r')
            {
                // TODO: error out, newline not allowed inside string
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
                // TODO: add digit to tracked float
                needs_token_restart = false;
            }
            else
            {
                // TODO: finalise float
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
                current_token_type  = TOKEN_TYPE_FLOAT;
                needs_token_restart = false;
            }
            else
            {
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
        case TOKEN_TYPE_ARGUMENT:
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
                // TODO: finalise argument
                needs_token_restart = true;
                printf("finished extracting identifier/arg '%s'\n", temp_string.c_str());
            }
            break;
        case TOKEN_TYPE_CONNECTOR:
            // TODO: error, we cannot have a connector for the current token type
            break;
        }

        // token restart:
        //     - if the current token type is not nothing, last token type set to current
        //     (last token type now holds whatever was previously being tracked, possibly it already
        //     held it if we were doing a string, etc)
        //     - figure out what token type we're starting now, based on the current char type and the
        //     last token type (e.g. last token type was connector, current char is a quote, so we are
        //     starting a string)
        //     - decide if that is allowed (e.g. last token type was an identifier, current char is
        //     comma which is not allowed)
        //     - set the current token type to the new token type
        if (needs_token_restart)
        {
            if (current_token_type != TOKEN_TYPE_NOTHING) last_token_type = current_token_type;

            switch (current_char_type)
            {
            case CHAR_TYPE_WHITESPACE: current_token_type = TOKEN_TYPE_WHITESPACE; break;
            case CHAR_TYPE_ALPHABETIC:
                // TODO: check for token types which are not allowed before an identifier (this may be an
                // argument instead)
                current_token_type = TOKEN_TYPE_IDENTIFIER;
                break;
            case CHAR_TYPE_NUMERIC:
                // TODO: check for token types which are not allowed before an int/float
                current_token_type = TOKEN_TYPE_INT;
                break;
            case CHAR_TYPE_QUOTE:
                // TODO: check for token types which are not allowed before a string
                current_token_type = TOKEN_TYPE_TEXT;
                break;
            case CHAR_TYPE_OPEN_ABRACKET:
                // TODO: check for token types which are not allowed before a coordinate
                current_token_type = TOKEN_TYPE_COORDINATE;
                break;
            case CHAR_TYPE_CLOSE_ABRACKET:
                // TODO: error out, this is not allowed
                break;
            case CHAR_TYPE_SLASH: current_token_type = TOKEN_TYPE_COMMENT_STARTER; break;
            case CHAR_TYPE_STAR:
                // TODO: emit error, not allowed
                break;

            // TODO: connector types (need an additional meta-state maybe?)
            case CHAR_TYPE_DOT:
            case CHAR_TYPE_COMMA:
            case CHAR_TYPE_COLON:
            case CHAR_TYPE_SEMICOLON:
            case CHAR_TYPE_OPEN_BRACKET:
            case CHAR_TYPE_CLOSE_BRACKET:
            case CHAR_TYPE_OPEN_CBRACE:
            case CHAR_TYPE_CLOSE_CBRACE:
            case CHAR_TYPE_OPEN_SBRACKET:
            case CHAR_TYPE_CLOSE_SBRACKET:
                last_token_type    = TOKEN_TYPE_CONNECTOR;
                current_token_type = TOKEN_TYPE_NOTHING;
                break;
            case CHAR_TYPE_INVALID:
                // TODO: error due to disallowed character
                break;
            }

            // switch on (new) current token type:
            //     - perform first-pass setup for whatever token type is now current (e.g. for a string
            //     prepare the buffer, for the start of an id add the first char to the id buffer, etc)
            switch (current_token_type)
            {
            case TOKEN_TYPE_IDENTIFIER:
                temp_string.clear();
                temp_string.push_back(current_char);
                break;
            case TOKEN_TYPE_INT:  temp_int = static_cast<int>(current_char - '0'); break;
            case TOKEN_TYPE_TEXT: temp_string.clear(); break;
            case TOKEN_TYPE_COORDINATE:
                // TODO: prep accumulator for coordinate decoding
                break;
            default: break;
            }
        }

        last_char_type = current_char_type;
        current_char   = stream_function();
    }
    return {};
}
