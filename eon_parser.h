#pragma once

#include <eon/common.h>
#include <eon/memory.h>
#include <eon/string.h>

#include "eon_lexer.h"

#include "eon_forward_declarations.h"

enum
{
    LOOKAHEAD_TOKENS_COUNT = 2,
};

struct Parser
{
    Token current_token;
    Token lookahead_tokens[LOOKAHEAD_TOKENS_COUNT];

    Source_Location previous_token_location;
};
typedef struct Parser Parser;

maybe_unused internal void parse_ast(struct Compilation_Context* context);
