#pragma once

#include <eon/common.h>
#include <eon/containers.h>
#include <eon/string.h>

#include "eon_forward_declarations.h"
#include "eon_diagnostics.h"

enum Token_Type
{
    TOKEN_UNDEFINED = 0,

    TOKEN_LEFT_PAREN, TOKEN_RIGHT_PAREN,
    TOKEN_LEFT_BRACE, TOKEN_RIGHT_BRACE,
    TOKEN_LEFT_BRACKET, TOKEN_RIGHT_BRACKET,

    TOKEN_COMMA, TOKEN_DOT, TOKEN_MINUS, TOKEN_PLUS, TOKEN_SLASH, TOKEN_STAR,
    TOKEN_COLON, TOKEN_SEMICOLON,

    TOKEN_NOT,
    TOKEN_AMPERSAND,
    TOKEN_VERTICAL_BAR,

    TOKEN_ASSIGN,

    TOKEN_EQUAL, TOKEN_NOT_EQUAL,
    TOKEN_LESS, TOKEN_LESS_OR_EQUAL,
    TOKEN_GREATER, TOKEN_GREATER_OR_EQUAL,

    TOKEN_IDENTIFIER, TOKEN_STRING, TOKEN_NUMBER,

    // NOTE(vlad): Reserved keywords and digraphs.
    TOKEN_FOR, TOKEN_IF, TOKEN_ELSE, TOKEN_WHILE,
    TOKEN_TRUE, TOKEN_FALSE,
    TOKEN_ARROW, TOKEN_RETURN,
    TOKEN_BREAK, TOKEN_CONTINUE,
    TOKEN_WILDCARD,

    TOKEN_FOREIGN,
    TOKEN_AS,
    TOKEN_SIZE_OF,

    // NOTE(vlad): Type qualifiers.
    TOKEN_MUTABLE,

    TOKEN_EOF,
};
typedef enum Token_Type Token_Type;

struct Token
{
    Token_Type type;
    String_View lexeme;
    Source_Location location;
};
typedef struct Token Token;

struct Keyword
{
    Token_Type type;
    String_View lexeme;
};
typedef struct Keyword Keyword;

struct Lexer
{
    String_View code;

    Index lexeme_start_index;
    Index current_index;

    Index current_line;
    Index current_column;

    array_view(Keyword, keywords);
};
typedef struct Lexer Lexer;

internal Bool get_next_token(struct Compilation_Context* context, Token* token);

internal inline String_View token_type_to_string(const Token_Type type);
