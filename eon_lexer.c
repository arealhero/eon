#include "eon_lexer.h"

#include "eon_compilation_context.h"

#include <eon/io.h>

enum
{
    EOF_CHARACTER = '\0',
};

internal inline char
get_current_character(Lexer* lexer)
{
    if (lexer->current_index < lexer->code.length)
    {
        return lexer->code.data[lexer->current_index];
    }

    return EOF_CHARACTER;
}

// TODO(vlad): Change the return type to 'void'?
internal inline Bool
move_to_next_character(Lexer* lexer)
{
    if (lexer->current_index < lexer->code.length)
    {
        lexer->current_index += 1;
        lexer->current_column += 1;
        return true;
    }

    return false;
}

internal inline char
advance_and_get_current_character(Lexer* lexer)
{
    move_to_next_character(lexer);
    return get_current_character(lexer);
}

internal inline char
consume_current_character(Lexer* lexer)
{
    ASSERT(lexer->current_index < lexer->code.length);
    char current_char = get_current_character(lexer);
    move_to_next_character(lexer);
    return current_char;
}

internal Bool
consume_current_character_if_matched(Lexer* lexer, const char expected_char)
{
    if (lexer->current_index == lexer->code.length)
    {
        return false;
    }

    if (get_current_character(lexer) != expected_char)
    {
        return false;
    }

    move_to_next_character(lexer);
    return true;
}

internal inline void
create_token(Lexer* lexer, Token* token, const Token_Type type)
{
    const Size lexeme_length = lexer->current_index - lexer->lexeme_start_index;

    token->type = type;
    token->lexeme = (String_View) {
        .data   = lexer->code.data + lexer->lexeme_start_index,
        .length = lexeme_length,
    };
    token->location.offset_in_bytes = lexer->lexeme_start_index;
    token->location.length_in_bytes = lexeme_length;
    token->location.line = lexer->current_line;
    token->location.column = lexer->current_column - token->lexeme.length;
}

internal inline Bool
is_a_part_of_identifier_tail(const char c)
{
    return is_ascii_letter(c)
        || is_ascii_digit(c)
        || c == '_';
}

internal inline Bool
is_not_a_newline(const char c)
{
    return c != '\n';
}

typedef Bool (*Character_Predicate)(const char lookahead_char);

internal void
consume_characters_while_preciate_is_true(Lexer* lexer,
                                          const Character_Predicate predicate)
{
    while (lexer->current_index < lexer->code.length)
    {
        const char current_char = get_current_character(lexer);

        if (predicate(current_char))
        {
            move_to_next_character(lexer);
        }
        else
        {
            break;
        }
    }
}

internal void
emit_error_for_current_character(Compilation_Context* context, const String_View message)
{
    Lexer* lexer = &context->lexer;

    Diagnostic_Message error = {0};
    error.level = MESSAGE_LEVEL_ERROR;
    error.location.offset_in_bytes = lexer->current_index - 1;
    error.location.length_in_bytes = 1;
    error.location.line = lexer->current_line;
    error.location.column = lexer->current_column - 1;
    error.text = message;

    emit_diagnostic_message(context, &error);
}

internal Bool
get_next_token(Compilation_Context* context, Token* token)
{
    Lexer* lexer = &context->lexer;

    if (lexer->current_index >= lexer->code.length)
    {
        lexer->lexeme_start_index = lexer->current_index;
        create_token(lexer, token, TOKEN_EOF);
        return true;
    }

    ASSERT(lexer->current_index < lexer->code.length);

    // FIXME(vlad): Remove 'lexeme_start_index' from Lexer and make this a local variable.
    lexer->lexeme_start_index = lexer->current_index;

    while (lexer->current_index < lexer->code.length)
    {
        // FIXME(vlad): Do not advance here.
        const char previous_char = consume_current_character(lexer);

        if (is_ascii_letter(previous_char) || previous_char == '_' || previous_char == '#')
        {
            consume_characters_while_preciate_is_true(lexer,
                                                      is_a_part_of_identifier_tail);

            create_token(lexer, token, TOKEN_IDENTIFIER);

            for (Index i = 0;
                 i < lexer->keywords_count;
                 ++i)
            {
                const Keyword* keyword = &lexer->keywords[i];
                if (strings_are_equal(token->lexeme, keyword->lexeme))
                {
                    token->type = keyword->type;
                    break;
                }
            }

            return true;
        }

        if (is_ascii_digit(previous_char))
        {
            const String_View error_message_about_trailing_digit_separator
                = string_view("Number literal cannot end with a digit separator");

            if (previous_char == '0' && get_current_character(lexer) == 'x')
            {
                move_to_next_character(lexer);

                char current_char = get_current_character(lexer);
                if (!is_ascii_hexadecimal_digit(current_char))
                {
                    emit_error_for_current_character(context, string_view("Hexadecimal numbers must contain at least one digit after the '0x' prefix"));
                    return false;
                }

                for (current_char = advance_and_get_current_character(lexer);
                     current_char != EOF_CHARACTER;
                     current_char = advance_and_get_current_character(lexer))
                {
                    if (current_char == DIGIT_SEPARATOR_SYMBOL)
                    {
                        current_char = advance_and_get_current_character(lexer);

                        if (!is_ascii_hexadecimal_digit(current_char))
                        {
                            emit_error_for_current_character(context, error_message_about_trailing_digit_separator);
                            return false;
                        }
                    }
                    else if (!is_ascii_hexadecimal_digit(current_char))
                    {
                        break;
                    }
                }

                create_token(lexer, token, TOKEN_NUMBER);
                return true;
            }

            Bool dot_was_already_encountered = false;
            while (lexer->current_index < lexer->code.length)
            {
                char character = get_current_character(lexer);

                if (character == DIGIT_SEPARATOR_SYMBOL)
                {
                    character = advance_and_get_current_character(lexer);

                    if (!is_ascii_digit(character))
                    {
                        emit_error_for_current_character(context, error_message_about_trailing_digit_separator);
                        return false;
                    }
                }
                else if (character == '.')
                {
                    if (dot_was_already_encountered)
                    {
                        emit_error_for_current_character(context, string_view("Second fraction separator encountered"));
                        return false;
                    }

                    dot_was_already_encountered = true;

                    character = advance_and_get_current_character(lexer);

                    if (character == DIGIT_SEPARATOR_SYMBOL)
                    {
                        move_to_next_character(lexer);
                        emit_error_for_current_character(context, string_view("Floating-point fraction cannot start with a digit separator"));
                        return false;
                    }
                    else if (!is_ascii_digit(character))
                    {
                        emit_error_for_current_character(context,
                                                         string_view("Floating-point fraction must have at least one digit. "
                                                                     "You can insert '0' if you want the number literal to represent "
                                                                     "a floating-point number with a zero fractional part"));
                        return false;
                    }
                }
                else if (!is_ascii_digit(character))
                {
                    break;
                }

                move_to_next_character(lexer);
            }

            create_token(lexer, token, TOKEN_NUMBER);
            return true;
        }

        switch (previous_char)
        {
            case '(': { create_token(lexer, token, TOKEN_LEFT_PAREN); return true; } break;
            case ')': { create_token(lexer, token, TOKEN_RIGHT_PAREN); return true; } break;
            case '{': { create_token(lexer, token, TOKEN_LEFT_BRACE); return true; } break;
            case '}': { create_token(lexer, token, TOKEN_RIGHT_BRACE); return true; } break;
            case '[': { create_token(lexer, token, TOKEN_LEFT_BRACKET); return true; } break;
            case ']': { create_token(lexer, token, TOKEN_RIGHT_BRACKET); return true; } break;
            case ':': { create_token(lexer, token, TOKEN_COLON); return true; } break;
            case ';': { create_token(lexer, token, TOKEN_SEMICOLON); return true; } break;
            case ',': { create_token(lexer, token, TOKEN_COMMA); return true; } break;
            case '+': { create_token(lexer, token, TOKEN_PLUS); return true; } break;
            case '*': { create_token(lexer, token, TOKEN_STAR); return true; } break;
            case '&': { create_token(lexer, token, TOKEN_AMPERSAND); return true; } break;
            case '|': { create_token(lexer, token, TOKEN_VERTICAL_BAR); return true; } break;

            case '!':
            {
                if (consume_current_character_if_matched(lexer, '='))
                {
                    create_token(lexer, token, TOKEN_NOT_EQUAL);
                }
                else
                {
                    create_token(lexer, token, TOKEN_NOT);
                }
                return true;
            } break;

            case '=':
            {
                if (consume_current_character_if_matched(lexer, '='))
                {
                    create_token(lexer, token, TOKEN_EQUAL);
                }
                else
                {
                    create_token(lexer, token, TOKEN_ASSIGN);
                }
                return true;
            } break;

            case '-':
            {
                if (consume_current_character_if_matched(lexer, '>'))
                {
                    create_token(lexer, token, TOKEN_ARROW);
                }
                else
                {
                    create_token(lexer, token, TOKEN_MINUS);
                }
                return true;
            } break;

            case '<':
            {
                if (consume_current_character_if_matched(lexer, '='))
                {
                    create_token(lexer, token, TOKEN_LESS_OR_EQUAL);
                }
                else
                {
                    create_token(lexer, token, TOKEN_LESS);
                }
                return true;
            } break;

            case '>':
            {
                if (consume_current_character_if_matched(lexer, '='))
                {
                    create_token(lexer, token, TOKEN_GREATER_OR_EQUAL);
                }
                else
                {
                    create_token(lexer, token, TOKEN_GREATER);
                }
                return true;
            } break;

            case '"':
            {
                // XXX(vlad): Remove multiline strings support?
                while (lexer->current_index < lexer->code.length)
                {
                    if (consume_current_character_if_matched(lexer, '"'))
                    {
                        create_token(lexer, token, TOKEN_STRING);
                        return true;
                    }
                    else if (consume_current_character_if_matched(lexer, '\n'))
                    {
                        lexer->current_column = 0; // TODO(vlad): 1?
                        lexer->current_line += 1;
                    }

                    move_to_next_character(lexer);
                }
            } break;

            case '/':
            {
                if (consume_current_character_if_matched(lexer, '/'))
                {
                    // NOTE(vlad): Single line comment, skipping this line.
                    consume_characters_while_preciate_is_true(lexer,
                                                              is_not_a_newline);
                    lexer->lexeme_start_index = lexer->current_index + 1;
                }
                else if (consume_current_character_if_matched(lexer, '*'))
                {
                    // NOTE(vlad): Block comment.
                    Size comment_depth = 1;

                    while (lexer->current_index < lexer->code.length)
                    {
                        if (consume_current_character_if_matched(lexer, '*')
                            && consume_current_character_if_matched(lexer, '/'))
                        {
                            comment_depth -= 1;
                            if (comment_depth == 0)
                            {
                                break;
                            }
                        }

                        if (consume_current_character_if_matched(lexer, '/')
                            && consume_current_character_if_matched(lexer, '*'))
                        {
                            comment_depth += 1;
                        }

                        move_to_next_character(lexer);
                    }
                }
                else
                {
                    create_token(lexer, token, TOKEN_SLASH);
                    return true;
                }
            } break;

            case ' ':
            case '\r':
            case '\t':
            {
                lexer->lexeme_start_index = lexer->current_index;
                // NOTE(vlad): Ignoring whitespaces.
            } break;

            case '\n':
            {
                lexer->current_column = 0;
                lexer->current_line += 1;
                lexer->lexeme_start_index = lexer->current_index;
            } break;

            default:
            {
                Diagnostic_Message error = {0};
                error.level = MESSAGE_LEVEL_ERROR;
                error.location.offset_in_bytes = lexer->current_index - 1;
                error.location.length_in_bytes = 1;
                error.location.line = lexer->current_line;
                error.location.column = lexer->current_column - 1;
                error.text = string_view("Unexpected character encountered");

                emit_diagnostic_message(context, &error);

                // TODO(vlad): Do we really need this?
                lexer->lexeme_start_index = lexer->current_index;

                // FIXME(vlad): Optionally trigger a debug trap?
                // FAIL();

                // TODO(vlad): Try to recover from this error?
                return false;
            } break;
        }
    }

    create_token(lexer, token, TOKEN_EOF);
    return true;
}

internal inline String_View
token_type_to_string(const Token_Type type)
{
#define ADD_TOKEN(type, string) case type: return string_view(string)
    switch (type)
    {
        ADD_TOKEN(TOKEN_UNDEFINED, "UNDEFINED TOKEN");

        ADD_TOKEN(TOKEN_LEFT_PAREN, "'('");
        ADD_TOKEN(TOKEN_RIGHT_PAREN, "')'");
        ADD_TOKEN(TOKEN_LEFT_BRACE, "'{'");
        ADD_TOKEN(TOKEN_RIGHT_BRACE, "'}'");
        ADD_TOKEN(TOKEN_LEFT_BRACKET, "'['");
        ADD_TOKEN(TOKEN_RIGHT_BRACKET, "']'");

        ADD_TOKEN(TOKEN_COMMA, "','");
        ADD_TOKEN(TOKEN_DOT, "'.'");
        ADD_TOKEN(TOKEN_MINUS, "'-'");
        ADD_TOKEN(TOKEN_PLUS, "'+'");
        ADD_TOKEN(TOKEN_SLASH, "'/'");
        ADD_TOKEN(TOKEN_STAR, "'*'");
        ADD_TOKEN(TOKEN_COLON, "':'");
        ADD_TOKEN(TOKEN_SEMICOLON, "';'");

        ADD_TOKEN(TOKEN_NOT, "'!'");
        ADD_TOKEN(TOKEN_AMPERSAND, "'&'");
        ADD_TOKEN(TOKEN_VERTICAL_BAR, "'|'");

        ADD_TOKEN(TOKEN_ASSIGN, "'='");

        ADD_TOKEN(TOKEN_EQUAL, "'=='");
        ADD_TOKEN(TOKEN_NOT_EQUAL, "'!='");
        ADD_TOKEN(TOKEN_LESS, "'<'");
        ADD_TOKEN(TOKEN_LESS_OR_EQUAL, "'<='");
        ADD_TOKEN(TOKEN_GREATER, "'>'");
        ADD_TOKEN(TOKEN_GREATER_OR_EQUAL, "'>='");

        ADD_TOKEN(TOKEN_IDENTIFIER, "identifier");
        ADD_TOKEN(TOKEN_STRING, "string literal");
        ADD_TOKEN(TOKEN_NUMBER, "number");

        ADD_TOKEN(TOKEN_FOR, "'for'");
        ADD_TOKEN(TOKEN_IF, "'if'");
        ADD_TOKEN(TOKEN_ELSE, "'else'");
        ADD_TOKEN(TOKEN_WHILE, "'while'");
        ADD_TOKEN(TOKEN_TRUE, "'true'");
        ADD_TOKEN(TOKEN_FALSE, "'false'");
        ADD_TOKEN(TOKEN_ARROW, "'->'");
        ADD_TOKEN(TOKEN_RETURN, "'return'");
        ADD_TOKEN(TOKEN_BREAK, "'break'");
        ADD_TOKEN(TOKEN_CONTINUE, "'continue'");
        ADD_TOKEN(TOKEN_WILDCARD, "wildcard ('_')");
        ADD_TOKEN(TOKEN_FOREIGN, "'#foreign'");

        ADD_TOKEN(TOKEN_MUTABLE, "'mutable'");

        ADD_TOKEN(TOKEN_AS, "'as'");
        ADD_TOKEN(TOKEN_SIZE_OF, "'size_of'");

        ADD_TOKEN(TOKEN_EOF, "end of file");
    }
#undef ADD_TOKEN

    UNREACHABLE();
}

