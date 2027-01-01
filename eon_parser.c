#include "eon_parser.h"

#include "eon_compilation_context.h"

// FIXME(vlad): Report syntax errors here.
// FIXME(vlad): Fix the start/end location mess.

internal Bool
parser_fetch_token(Compilation_Context* context)
{
    Parser* parser = &context->parser;

    if (parser->current_token.type != TOKEN_UNDEFINED)
    {
        // NOTE(vlad): Current token was not consumed yet.
        return true;
    }

    for (Index lookahead_token_index = 0;
         lookahead_token_index < LOOKAHEAD_TOKENS_COUNT;
         ++lookahead_token_index)
    {
        ASSERT(parser->lookahead_tokens[lookahead_token_index].type == TOKEN_UNDEFINED);
    }

    if (!get_next_token(context, &parser->current_token))
    {
        return false;
    }

    return true;
}

internal Bool
parser_fetch_lookahead_token(Compilation_Context* context)
{
    Parser* parser = &context->parser;

    if (parser->lookahead_tokens[0].type != TOKEN_UNDEFINED)
    {
        if (parser->lookahead_tokens[1].type != TOKEN_UNDEFINED)
        {
            // NOTE(vlad): Lookahead tokens were not consumed yet.
            return true;
        }

        return get_next_token(context, &(parser->lookahead_tokens[1]));
    }
    else
    {
        return get_next_token(context, &(parser->lookahead_tokens[0]));
    }
}

// TODO(vlad): Remove this and use 'parser_try_to_consume_token_with_type' only?
internal inline void
parser_consume_token(Compilation_Context* context)
{
    Parser* parser = &context->parser;

    parser->previous_token_location = parser->current_token.location;
    parser->current_token = parser->lookahead_tokens[0];
    parser->lookahead_tokens[0] = parser->lookahead_tokens[1];
    parser->lookahead_tokens[1] = (Token){0};
}

internal Bool
parser_ensure_that_current_token_has_type(Compilation_Context* context, const Token_Type expected_type)
{
    Parser* parser = &context->parser;

    ASSERT(parser->current_token.type != TOKEN_UNDEFINED && "Current token is undefined");

    if (parser->current_token.type != expected_type)
    {
        // FIXME(vlad): Move to 'eon_compilation_context.h' or something.
        const String error_message_text = format_string(context->diagnostic_message_texts_arena,
                                                        "Expected {}, found {}",
                                                        token_type_to_string(expected_type),
                                                        token_type_to_string(parser->current_token.type));

        Diagnostic_Message error = {0};
        error.level = MESSAGE_LEVEL_ERROR;
        // TODO(vlad): If current type is an end of file then we need to point to the end of the previous token's location?
        error.location = parser->current_token.location;
        error.text = string_view(error_message_text);

        emit_diagnostic_message(context, &error);

        return false;
    }

    return true;
}

internal Bool
parser_try_to_consume_token_with_type(Compilation_Context* context, const Token_Type expected_type)
{
    if (!parser_ensure_that_current_token_has_type(context, expected_type))
    {
        return false;
    }

    parser_consume_token(context);
    return true;
}

internal Bool
parser_fetch_and_consume_token_with_type(Compilation_Context* context, const Token_Type expected_type)
{
    if (!parser_fetch_token(context))
    {
        return false;
    }

    if (!parser_try_to_consume_token_with_type(context, expected_type))
    {
        return false;
    }

    return true;
}

internal Bool
parse_identifier(Compilation_Context* context, Ast_Identifier* identifier)
{
    if (!parser_fetch_token(context))
    {
        return false;
    }

    if (!parser_ensure_that_current_token_has_type(context, TOKEN_IDENTIFIER))
    {
        return false;
    }

    identifier->token = context->parser.current_token;
    parser_consume_token(context);

    return true;
}

internal Bool parse_function_type(Compilation_Context* context, Ast_Type* type);
internal Bool parse_pointer_type(Compilation_Context* context, Ast_Type* type);

internal Bool
parse_type(Compilation_Context* context, Ast_Type* type)
{
    if (!parser_fetch_token(context))
    {
        return false;
    }

    Parser* parser = &context->parser;

    type->location = parser->current_token.location;

    if (parser->current_token.type == TOKEN_MUTABLE)
    {
        type->is_mutable = true;
        parser_consume_token(context);

        if (!parser_fetch_token(context))
        {
            return false;
        }
    }

    // TODO(vlad): Change to 'parser_try_to_consume_token_with_type'?
    switch (parser->current_token.type)
    {
        case TOKEN_LEFT_PAREN:
        {
            return parse_function_type(context, type);
        } break;

        case TOKEN_STAR:
        {
            return parse_pointer_type(context, type);
        } break;

        case TOKEN_IDENTIFIER:
        case TOKEN_WILDCARD:
        {
            type->kind = AST_TYPE_NAME;
            type->named_type.token = parser->current_token;

            const Source_Location end_location = parser->current_token.location;
            extend_location(&type->location, &end_location);

            parser_consume_token(context);
            return true;
        } break;

        default:
        {
            const String error_message_text = format_string(context->diagnostic_message_texts_arena,
                                                            "Failed to parse type: unexpected token type {} encountered",
                                                            token_type_to_string(parser->current_token.type));

            Diagnostic_Message error = {0};
            error.level = MESSAGE_LEVEL_ERROR;
            error.location = parser->current_token.location;
            error.text = string_view(error_message_text);

            emit_diagnostic_message(context, &error);

            return false;
        };
    }
}

internal Bool
parse_parameter_declaration(Compilation_Context* context, Ast_Function_Parameter* parameter)
{
    if (!parse_identifier(context, &parameter->name))
    {
        return false;
    }

    if (!parser_fetch_and_consume_token_with_type(context, TOKEN_COLON))
    {
        return false;
    }

    parameter->type = allocate(context->ast_arena, Ast_Type);
    parameter->has_default_value = false; // FIXME(vlad): Implement default values for paramters.
    return parse_type(context, parameter->type);
}

internal Bool
parse_parameters_declaration(Compilation_Context* context, Ast_Function_Type* function)
{
    while (true)
    {
        Ast_Function_Parameter parameter = {0};
        if (!parse_parameter_declaration(context, &parameter))
        {
            return false;
        }

        append_array(context->ast_arena,
                     function->parameters,
                     Ast_Function_Parameter,
                     parameter);

        if (!parser_fetch_token(context))
        {
            return false;
        }

        if (context->parser.current_token.type != TOKEN_COMMA)
        {
            return true;
        }

        parser_consume_token(context);
    }
}

internal Bool
parse_function_type_tail(Compilation_Context* context, Ast_Type* type)
{
    Parser* parser = &context->parser;

    if (!parser_fetch_token(context))
    {
        return false;
    }

    if (parser->current_token.type != TOKEN_RIGHT_PAREN)
    {
        if (!parse_parameters_declaration(context, &type->function))
        {
            return false;
        }
    }

    if (!parser_fetch_and_consume_token_with_type(context, TOKEN_RIGHT_PAREN))
    {
        return false;
    }

    // XXX(vlad): Make the return type optional for 'main'?
    if (!parser_fetch_and_consume_token_with_type(context, TOKEN_ARROW))
    {
        return false;
    }

    type->function.return_type = allocate(context->ast_arena, Ast_Type);

    if (!parse_type(context, type->function.return_type))
    {
        return false;
    }

    extend_location(&type->location, &type->function.return_type->location);
    return true;
}

internal Bool
parse_function_type(Compilation_Context* context, Ast_Type* type)
{
    Parser* parser = &context->parser;

    type->kind = AST_TYPE_FUNCTION;

    if (!parser_fetch_token(context))
    {
        return false;
    }

    if (!parser_ensure_that_current_token_has_type(context, TOKEN_LEFT_PAREN))
    {
        return false;
    }

    type->location = parser->current_token.location;
    parser_consume_token(context);

    if (!parse_function_type_tail(context, type))
    {
        return false;
    }

    extend_location(&type->location, &parser->previous_token_location);
    return true;
}

internal Bool
parse_pointer_type(Compilation_Context* context, Ast_Type* type)
{
    type->kind = AST_TYPE_POINTER;

    if (!parser_fetch_and_consume_token_with_type(context, TOKEN_STAR))
    {
        return false;
    }

    type->pointer.pointed_to = allocate(context->ast_arena, Ast_Type);
    if (!parse_type(context, type->pointer.pointed_to))
    {
        return false;
    }

    extend_location(&type->location, &type->pointer.pointed_to->location);
    return true;
}

internal void
start_expression(Parser* parser, Ast_Expression* expression)
{
    ASSERT(parser->current_token.type != TOKEN_UNDEFINED);
    const Source_Location start_location = parser->current_token.location;
    expression->location = start_location;
}

internal void
end_expression(Parser* parser, Ast_Expression* expression)
{
    const Source_Location end_location = parser->previous_token_location;
    extend_location(&expression->location, &end_location);
}

internal Bool parse_expression(Compilation_Context* context, Ast_Expression* expression);

internal Bool
parse_arguments(Compilation_Context* context, Ast_Call* call)
{
    while (true)
    {
        Ast_Expression* argument = allocate(context->ast_arena, Ast_Expression);
        if (!parse_expression(context, argument))
        {
            return false;
        }

        append_array(context->ast_arena, call->arguments, Ast_Expression*, argument);

        if (!parser_fetch_token(context))
        {
            return false;
        }

        if (context->parser.current_token.type != TOKEN_COMMA)
        {
            return true;
        }

        parser_consume_token(context);
    }
}

internal Bool
parse_primary_expression_in_parentheses_tail(Compilation_Context* context, Ast_Expression* expression)
{
    const Source_Location location_with_parens = expression->location;
    if (!parse_expression(context, expression))
    {
        return false;
    }
    expression->location = location_with_parens;
    // TODO(vlad): Should we extend the location here?

    if (!parser_fetch_and_consume_token_with_type(context, TOKEN_RIGHT_PAREN))
    {
        return false;
    }

    return true;
}

internal Bool
parse_primary_expression(Compilation_Context* context, Ast_Expression* expression)
{
    Parser* parser = &context->parser;

    if (!parser_fetch_token(context))
    {
        return false;
    }

    switch (parser->current_token.type)
    {
        case TOKEN_NUMBER:
        {
            expression->kind = AST_EXPRESSION_NUMBER;
            expression->number.token = parser->current_token;
            expression->number.is_a_floating_point_number = false;
            expression->location = parser->current_token.location;

            for (Index i = 0;
                 i < expression->number.token.lexeme.length;
                 ++i)
            {
                const char c = expression->number.token.lexeme.data[i];
                if (c == '.')
                {
                    expression->number.is_a_floating_point_number = true;
                    break;
                }
            }

            parser_consume_token(context);
            return true;
        } break;

        case TOKEN_STRING:
        {
            expression->kind = AST_EXPRESSION_STRING_LITERAL;
            expression->string_literal.token = parser->current_token;

            expression->string_literal.value = expression->string_literal.token.lexeme;
            expression->string_literal.value.data += 1;
            expression->string_literal.value.length -= 2;

            parser_consume_token(context);
            return true;
        } break;

        case TOKEN_IDENTIFIER:
        case TOKEN_TRUE:
        case TOKEN_FALSE:
        {
            expression->kind = AST_EXPRESSION_IDENTIFIER;
            expression->identifier.token = parser->current_token;
            parser_consume_token(context);
            return true;
        } break;

        case TOKEN_LEFT_PAREN:
        {
            parser_consume_token(context);

            return parse_primary_expression_in_parentheses_tail(context, expression);
        } break;

        case TOKEN_WILDCARD:
        {
            Diagnostic_Message error = {0};
            error.level = MESSAGE_LEVEL_ERROR;
            error.location = parser->current_token.location;
            error.text = string_view("Wildcard '_' cannot be used in expressions");

            emit_diagnostic_message(context, &error);

            return false;
        } break;

        default:
        {
            const String error_message_text = format_string(context->diagnostic_message_texts_arena,
                                                            "Failed to parse expression: unexpected token type {} encountered",
                                                            token_type_to_string(parser->current_token.type));

            Diagnostic_Message error = {0};
            error.level = MESSAGE_LEVEL_ERROR;
            error.location = parser->current_token.location;
            error.text = string_view(error_message_text);

            emit_diagnostic_message(context, &error);

            return false;
        } break;
    }
}

internal Bool
parse_size_of_expression(Compilation_Context* context, Ast_Expression* expression)
{
    Parser* parser = &context->parser;

    if (!parser_try_to_consume_token_with_type(context, TOKEN_SIZE_OF))
    {
        return false;
    }

    if (!parser_fetch_token(context))
    {
        return false;
    }

    if (parser->current_token.type != TOKEN_LEFT_PAREN)
    {
        Diagnostic_Message error = {0};
        error.level = MESSAGE_LEVEL_ERROR;
        error.location = parser->current_token.location;
        error.text = string_view("Argument of 'size_of' expression must be enclosed in parentheses");

        emit_diagnostic_message(context, &error);
        return false;
    }

    parser_consume_token(context);

    if (!parser_fetch_token(context))
    {
        return false;
    }

    switch (parser->current_token.type)
    {
        case TOKEN_UNDEFINED:
        {
            UNREACHABLE();
        } break;

        case TOKEN_STAR:
        case TOKEN_MUTABLE:
        case TOKEN_WILDCARD:
        {
            Ast_Type* type = allocate(context->ast_arena, Ast_Type);
            if (!parse_type(context, type))
            {
                return false;
            }

            expression->kind = AST_EXPRESSION_SIZE_OF;
            expression->size_of_expression.contains_expression = false;
            expression->size_of_expression.type = type;
        } break;

        case TOKEN_LEFT_PAREN:
        {
            if (!parser_fetch_lookahead_token(context) || !parser_fetch_lookahead_token(context))
            {
                const String_View error_message_text = string_view("Unexpected end of file encountered");

                Diagnostic_Message error = {0};
                error.level = MESSAGE_LEVEL_ERROR;
                error.location = parser->current_token.location;
                error.text = error_message_text;

                emit_diagnostic_message(context, &error);

                return false;
            }

            const Token* first_lookahead_token = &parser->lookahead_tokens[0];
            const Token* second_lookahead_token = &parser->lookahead_tokens[1];

            if ((first_lookahead_token->type == TOKEN_IDENTIFIER && second_lookahead_token->type == TOKEN_COLON)
                || (first_lookahead_token->type == TOKEN_RIGHT_PAREN && second_lookahead_token->type == TOKEN_ARROW))
            {
                Ast_Type* type = allocate(context->ast_arena, Ast_Type);
                if (!parse_function_type(context, type))
                {
                    return false;
                }

                expression->kind = AST_EXPRESSION_SIZE_OF;
                expression->size_of_expression.contains_expression = false;
                expression->size_of_expression.type = type;
            }
            else
            {
                Ast_Expression* inner_expression = allocate(context->ast_arena, Ast_Expression);
                if (!parse_expression(context, inner_expression))
                {
                    return false;
                }

                expression->kind = AST_EXPRESSION_SIZE_OF;
                expression->size_of_expression.contains_expression = true;
                expression->size_of_expression.expression = inner_expression;
            }
        } break;

        default:
        {
            Ast_Expression* inner_expression = allocate(context->ast_arena, Ast_Expression);
            if (!parse_expression(context, inner_expression))
            {
                return false;
            }

            expression->kind = AST_EXPRESSION_SIZE_OF;
            expression->size_of_expression.contains_expression = true;
            expression->size_of_expression.expression = inner_expression;
        } break;
    }

    if (!parser_fetch_and_consume_token_with_type(context, TOKEN_RIGHT_PAREN))
    {
        return false;
    }

    return true;
}

internal Bool
parse_call_expression(Compilation_Context* context, Ast_Expression* expression)
{
    Parser* parser = &context->parser;

    if (!parser_fetch_token(context))
    {
        return false;
    }

    if (parser->current_token.type == TOKEN_SIZE_OF)
    {
        return parse_size_of_expression(context, expression);
    }

    if (!parse_primary_expression(context, expression))
    {
        return false;
    }

    if (!parser_fetch_token(context))
    {
        return false;
    }

    if (parser->current_token.type != TOKEN_LEFT_PAREN)
    {
        return true;
    }

    Ast_Expression* called_expression = allocate(context->ast_arena, Ast_Expression);
    *called_expression = *expression;
    end_expression(parser, called_expression);

    parser_consume_token(context);

    expression->kind = AST_EXPRESSION_CALL;
    expression->call = (Ast_Call){0};

    Ast_Call* call = &expression->call;
    call->called_expression = called_expression;

    if (!parser_fetch_token(context))
    {
        return false;
    }

    if (parser->current_token.type != TOKEN_RIGHT_PAREN)
    {
        if (!parse_arguments(context, call))
        {
            return false;
        }
    }

    if (!parser_fetch_and_consume_token_with_type(context, TOKEN_RIGHT_PAREN))
    {
        return false;
    }

    return true;
}

internal Bool
parse_postfix_unary_expression(Compilation_Context* context, Ast_Expression* expression)
{
    Parser* parser = &context->parser;

    if (!parse_call_expression(context, expression))
    {
        return false;
    }

    while (true)
    {
        if (!parser_fetch_token(context))
        {
            return false;
        }

        if (parser->current_token.type != TOKEN_STAR
            && parser->current_token.type != TOKEN_AMPERSAND)
        {
            return true;
        }

        if (!parser_fetch_lookahead_token(context))
        {
            return false;
        }

        switch (parser->lookahead_tokens[0].type)
        {
            case TOKEN_IDENTIFIER:
            case TOKEN_NUMBER:
            case TOKEN_STRING:
            case TOKEN_LEFT_PAREN:
            {
                // NOTE: '*' and '&' can't be unary operators if followed by a '(', identifier, or literal.
                return true;
            } break;

            default:
            {
            } break;
        }

        Ast_Expression* operand = allocate(context->ast_arena, Ast_Expression);
        *operand = *expression;

        end_expression(parser, operand);

        const Token operator = parser->current_token;
        parser_consume_token(context);

        if (!parser_fetch_token(context))
        {
            return false;
        }

        end_expression(parser, expression);

        if (operator.type == TOKEN_STAR)
        {
            expression->kind = AST_EXPRESSION_DEREFERENCE;
        }
        else if (operator.type == TOKEN_AMPERSAND)
        {
            expression->kind = AST_EXPRESSION_ADDRESS_OF;
        }
        else
        {
            UNREACHABLE();
        }

        expression->unary_expression.operator = operator;
        expression->unary_expression.operand = operand;
    }
}

internal Bool
parse_prefix_unary_expression(Compilation_Context* context, Ast_Expression* expression)
{
    Parser* parser = &context->parser;

    if (!parser_fetch_token(context))
    {
        return false;
    }

    if (parser->current_token.type == TOKEN_MINUS)
    {
        const Token operator = parser->current_token;
        parser_consume_token(context);

        Ast_Expression* operand = allocate(context->ast_arena, Ast_Expression);

        if (!parser_fetch_token(context))
        {
            return false;
        }

        start_expression(parser, operand);
        if (!parse_prefix_unary_expression(context, operand))
        {
            return false;
        }
        end_expression(parser, operand);

        expression->kind = AST_EXPRESSION_NEGATE;
        expression->unary_expression.operator = operator;
        expression->unary_expression.operand = operand;
        return true;
    }

    if (!parse_postfix_unary_expression(context, expression))
    {
        return false;
    }

    return true;
}

internal Bool
parse_cast_expression(Compilation_Context* context, Ast_Expression* expression)
{
    Parser* parser = &context->parser;

    if (!parse_prefix_unary_expression(context, expression))
    {
        return false;
    }

    while (true)
    {
        if (!parser_fetch_token(context))
        {
            return false;
        }

        if (parser->current_token.type != TOKEN_AS)
        {
            return true;
        }

        end_expression(parser, expression);
        parser_consume_token(context);

        Ast_Type* type = allocate(context->ast_arena, Ast_Type);
        if (!parse_type(context, type))
        {
            return false;
        }

        Ast_Expression* operand = allocate(context->ast_arena, Ast_Expression);
        *operand = *expression;

        expression->kind = AST_EXPRESSION_CAST;

        {
            Ast_Cast* cast = &expression->cast;
            cast->casted_expression = operand;
            cast->resulting_type = type;
        }
    }
}

internal Bool
parse_multiplicative_expression(Compilation_Context* context, Ast_Expression* expression)
{
    Parser* parser = &context->parser;

    // TODO(vlad): Use 'expression' here, otherwise we would overallocate.
    Ast_Expression* lhs = allocate(context->ast_arena, Ast_Expression);

    if (!parser_fetch_token(context))
    {
        return false;
    }

    start_expression(parser, lhs);
    if (!parse_cast_expression(context, lhs))
    {
        return false;
    }
    end_expression(parser, lhs);

    if (!parser_fetch_token(context))
    {
        return false;
    }

    switch (parser->current_token.type)
    {
        case TOKEN_STAR:
        {
            const Token operator = parser->current_token;
            parser_consume_token(context);

            Ast_Expression* rhs = allocate(context->ast_arena, Ast_Expression);
            if (!parse_multiplicative_expression(context, rhs))
            {
                return false;
            }

            expression->kind = AST_EXPRESSION_MULTIPLY;
            expression->binary_expression.operator = operator;
            expression->binary_expression.lhs = lhs;
            expression->binary_expression.rhs = rhs;
            return true;
        } break;

        case TOKEN_SLASH:
        {
            const Token operator = parser->current_token;
            parser_consume_token(context);

            Ast_Expression* rhs = allocate(context->ast_arena, Ast_Expression);
            if (!parse_multiplicative_expression(context, rhs))
            {
                return false;
            }

            expression->kind = AST_EXPRESSION_DIVIDE;
            expression->binary_expression.operator = operator;
            expression->binary_expression.lhs = lhs;
            expression->binary_expression.rhs = rhs;
            return true;
        } break;

        default:
        {
            *expression = *lhs;
            return true;
        }
    }
}

internal Bool
parse_additive_expression(Compilation_Context* context, Ast_Expression* expression)
{
    Parser* parser = &context->parser;

    // TODO(vlad): Use 'expression' here, otherwise we would overallocate.
    Ast_Expression* lhs = allocate(context->ast_arena, Ast_Expression);

    if (!parser_fetch_token(context))
    {
        return false;
    }

    start_expression(parser, lhs);
    if (!parse_multiplicative_expression(context, lhs))
    {
        return false;
    }
    end_expression(parser, lhs);

    if (!parser_fetch_token(context))
    {
        return false;
    }

    switch (parser->current_token.type)
    {
        case TOKEN_PLUS:
        {
            const Token operator = parser->current_token;
            parser_consume_token(context);

            Ast_Expression* rhs = allocate(context->ast_arena, Ast_Expression);
            if (!parse_additive_expression(context, rhs))
            {
                return false;
            }

            expression->kind = AST_EXPRESSION_ADD;
            expression->binary_expression.operator = operator;
            expression->binary_expression.lhs = lhs;
            expression->binary_expression.rhs = rhs;
            return true;
        } break;

        case TOKEN_MINUS:
        {
            const Token operator = parser->current_token;
            parser_consume_token(context);

            Ast_Expression* rhs = allocate(context->ast_arena, Ast_Expression);
            if (!parse_additive_expression(context, rhs))
            {
                return false;
            }

            expression->kind = AST_EXPRESSION_SUBTRACT;
            expression->binary_expression.operator = operator;
            expression->binary_expression.lhs = lhs;
            expression->binary_expression.rhs = rhs;
            return true;
        } break;

        default:
        {
            *expression = *lhs;
            return true;
        }
    }
}

internal Bool
parse_bitwise_and_expression(Compilation_Context* context, Ast_Expression* expression)
{
    Parser* parser = &context->parser;

    Ast_Expression* lhs = allocate(context->ast_arena, Ast_Expression);

    if (!parser_fetch_token(context))
    {
        return false;
    }

    start_expression(parser, lhs);
    if (!parse_additive_expression(context, lhs))
    {
        return false;
    }
    end_expression(parser, lhs);

    if (!parser_fetch_token(context))
    {
        return false;
    }

    if (parser->current_token.type == TOKEN_AMPERSAND)
    {
        const Token operator = parser->current_token;
        parser_consume_token(context);

        Ast_Expression* rhs = allocate(context->ast_arena, Ast_Expression);
        if (!parse_bitwise_and_expression(context, rhs))
        {
            return false;
        }

        expression->kind = AST_EXPRESSION_BITWISE_AND;
        expression->binary_expression.operator = operator;
        expression->binary_expression.lhs = lhs;
        expression->binary_expression.rhs = rhs;
    }
    else
    {
        *expression = *lhs;
    }

    return true;
}

internal Bool
parse_bitwise_or_expression(Compilation_Context* context, Ast_Expression* expression)
{
    Parser* parser = &context->parser;

    Ast_Expression* lhs = allocate(context->ast_arena, Ast_Expression);

    if (!parser_fetch_token(context))
    {
        return false;
    }

    start_expression(parser, lhs);
    if (!parse_bitwise_and_expression(context, lhs))
    {
        return false;
    }
    end_expression(parser, lhs);

    if (!parser_fetch_token(context))
    {
        return false;
    }

    if (parser->current_token.type == TOKEN_VERTICAL_BAR)
    {
        const Token operator = parser->current_token;
        parser_consume_token(context);

        Ast_Expression* rhs = allocate(context->ast_arena, Ast_Expression);
        if (!parse_bitwise_or_expression(context, rhs))
        {
            return false;
        }

        expression->kind = AST_EXPRESSION_BITWISE_OR;
        expression->binary_expression.operator = operator;
        expression->binary_expression.lhs = lhs;
        expression->binary_expression.rhs = rhs;
    }
    else
    {
        *expression = *lhs;
    }

    return true;
}

internal Bool
parse_comparison_expression(Compilation_Context* context, Ast_Expression* expression)
{
    Parser* parser = &context->parser;

    // TODO(vlad): Use 'expression' here, otherwise we would overallocate.
    Ast_Expression* lhs = allocate(context->ast_arena, Ast_Expression);

    if (!parser_fetch_token(context))
    {
        return false;
    }

    start_expression(parser, lhs);
    if (!parse_bitwise_or_expression(context, lhs))
    {
        return false;
    }
    end_expression(parser, lhs);

    if (!parser_fetch_token(context))
    {
        return false;
    }

    switch (parser->current_token.type)
    {
        case TOKEN_EQUAL:
        {
            const Token operator = parser->current_token;
            parser_consume_token(context);

            Ast_Expression* rhs = allocate(context->ast_arena, Ast_Expression);
            if (!parse_comparison_expression(context, rhs))
            {
                return false;
            }

            expression->kind = AST_EXPRESSION_EQUAL;
            expression->binary_expression.operator = operator;
            expression->binary_expression.lhs = lhs;
            expression->binary_expression.rhs = rhs;
            return true;
        } break;

        case TOKEN_NOT_EQUAL:
        {
            const Token operator = parser->current_token;
            parser_consume_token(context);

            Ast_Expression* rhs = allocate(context->ast_arena, Ast_Expression);
            if (!parse_comparison_expression(context, rhs))
            {
                return false;
            }

            expression->kind = AST_EXPRESSION_NOT_EQUAL;
            expression->binary_expression.operator = operator;
            expression->binary_expression.lhs = lhs;
            expression->binary_expression.rhs = rhs;
            return true;
        } break;

        case TOKEN_LESS:
        {
            const Token operator = parser->current_token;
            parser_consume_token(context);

            Ast_Expression* rhs = allocate(context->ast_arena, Ast_Expression);
            if (!parse_comparison_expression(context, rhs))
            {
                return false;
            }

            expression->kind = AST_EXPRESSION_LESS;
            expression->binary_expression.operator = operator;
            expression->binary_expression.lhs = lhs;
            expression->binary_expression.rhs = rhs;
            return true;
        } break;

        case TOKEN_LESS_OR_EQUAL:
        {
            const Token operator = parser->current_token;
            parser_consume_token(context);

            Ast_Expression* rhs = allocate(context->ast_arena, Ast_Expression);
            if (!parse_comparison_expression(context, rhs))
            {
                return false;
            }

            expression->kind = AST_EXPRESSION_LESS_OR_EQUAL;
            expression->binary_expression.operator = operator;
            expression->binary_expression.lhs = lhs;
            expression->binary_expression.rhs = rhs;
            return true;
        } break;

        case TOKEN_GREATER:
        {
            const Token operator = parser->current_token;
            parser_consume_token(context);

            Ast_Expression* rhs = allocate(context->ast_arena, Ast_Expression);
            if (!parse_comparison_expression(context, rhs))
            {
                return false;
            }

            expression->kind = AST_EXPRESSION_GREATER;
            expression->binary_expression.operator = operator;
            expression->binary_expression.lhs = lhs;
            expression->binary_expression.rhs = rhs;
            return true;
        } break;

        case TOKEN_GREATER_OR_EQUAL:
        {
            const Token operator = parser->current_token;
            parser_consume_token(context);

            Ast_Expression* rhs = allocate(context->ast_arena, Ast_Expression);
            if (!parse_comparison_expression(context, rhs))
            {
                return false;
            }

            expression->kind = AST_EXPRESSION_GREATER_OR_EQUAL;
            expression->binary_expression.operator = operator;
            expression->binary_expression.lhs = lhs;
            expression->binary_expression.rhs = rhs;
            return true;
        } break;

        default:
        {
            *expression = *lhs;
            return true;
        }
    }
}

internal Bool
parse_expression(Compilation_Context* context, Ast_Expression* expression)
{
    Parser* parser = &context->parser;

    if (!parser_fetch_token(context))
    {
        return false;
    }

    start_expression(parser, expression);
    const Bool result = parse_comparison_expression(context, expression);
    end_expression(parser, expression);

    return result;
}

// FIXME(vlad): Inline this function in 'parse_code_block'.
internal Bool parse_statement(Compilation_Context* context, Ast_Statement* statement);

internal Bool
parse_optional_variable_assignment(Compilation_Context* context, Ast_Variable_Definition* definition)
{
    if (!parser_fetch_token(context))
    {
        return false;
    }

    if (context->parser.current_token.type == TOKEN_ASSIGN)
    {
        parser_consume_token(context);

        definition->has_initial_value = true;
        if (!parse_expression(context, &definition->initial_value))
        {
            return false;
        }
    }

    return true;
}

internal Bool
parse_variable_definition(Compilation_Context* context,
                          Ast_Identifier* identifier,
                          Ast_Variable_Definition* definition)
{
    definition->name = *identifier;

    if (!parser_fetch_and_consume_token_with_type(context, TOKEN_COLON))
    {
        return false;
    }

    if (!parser_fetch_token(context))
    {
        return false;
    }

    definition->type = allocate(context->ast_arena, Ast_Type);
    if (context->parser.current_token.type != TOKEN_ASSIGN)
    {
        if (!parse_type(context, definition->type))
        {
            return false;
        }
    }
    else
    {
        // FIXME(vlad): Move to 'parse_optional_type()' or something.
        definition->type->kind = AST_TYPE_OMITTED;
        definition->type->location = context->parser.previous_token_location;
    }

    if (!parse_optional_variable_assignment(context, definition))
    {
        return false;
    }

    // TODO(vlad): Move the semicolon parsing to 'parse_statement' or 'parse_expression_statement'
    //             or something more high-level.
    if (!parser_fetch_and_consume_token_with_type(context, TOKEN_SEMICOLON))
    {
        return false;
    }

    return true;
}

internal Bool
parse_assignment(Compilation_Context* context,
                 Ast_Expression* expression,
                 Ast_Assignment* assignment)
{
    assignment->lhs = *expression;

    if (!parser_fetch_and_consume_token_with_type(context, TOKEN_ASSIGN))
    {
        return false;
    }

    if (!parse_expression(context, &assignment->rhs))
    {
        return false;
    }

    // TODO(vlad): Move the semicolon parsing to 'parse_statement' or 'parse_expression_statement'
    //             or something more high-level.
    if (!parser_fetch_and_consume_token_with_type(context, TOKEN_SEMICOLON))
    {
        return false;
    }

    return true;
}

internal Bool
parse_assignment_or_definition_or_call(Compilation_Context* context, Ast_Statement* statement)
{
    Ast_Expression expression = {0};
    if (!parse_expression(context, &expression))
    {
        return false;
    }

    if (!parser_fetch_token(context))
    {
        return false;
    }

    switch (context->parser.current_token.type)
    {
        case TOKEN_COLON:
        {
            if (expression.kind != AST_EXPRESSION_IDENTIFIER)
            {
                Diagnostic_Message error = {0};
                error.level = MESSAGE_LEVEL_ERROR;
                error.location = expression.location;
                error.text = string_view("Expected identifier, found expression.");
                emit_diagnostic_message(context, &error);

                return false;
            }

            Ast_Identifier* identifier = &expression.identifier;

            statement->kind = AST_STATEMENT_VARIABLE_DEFINITION;
            return parse_variable_definition(context, identifier, &statement->variable_definition);
        } break;

        case TOKEN_ASSIGN:
        {
            statement->kind = AST_STATEMENT_ASSIGNMENT;
            return parse_assignment(context, &expression, &statement->assignment);
        } break;

        case TOKEN_SEMICOLON:
        {
            if (expression.kind != AST_EXPRESSION_CALL)
            {
                Diagnostic_Message error = {0};
                error.level = MESSAGE_LEVEL_ERROR;
                error.location = expression.location;
                // TODO(vlad): Change error description to 'Expression result is unused'?
                //             An what if this expression's type is 'void'? We won't know that until the type system
                //             checks.
                error.text = string_view("Standalone expressions are not allowed.");
                emit_diagnostic_message(context, &error);

                return false;
            }

            statement->kind = AST_STATEMENT_CALL;
            statement->call_statement.call_expression = expression;

            ASSERT(parser_fetch_and_consume_token_with_type(context, TOKEN_SEMICOLON));
            return true;
        } break;

        default:
        {
            FAIL("Failed to parse variable definition or assignment");
        } break;
    }
}

internal Bool
parse_return_statement(Compilation_Context* context, Ast_Statement* statement)
{
    Parser* parser = &context->parser;

    statement->kind = AST_STATEMENT_RETURN;
    Ast_Return_Statement* return_statement = &statement->return_statement;

    if (!parser_fetch_and_consume_token_with_type(context, TOKEN_RETURN))
    {
        return false;
    }

    if (!parser_fetch_token(context))
    {
        return false;
    }

    // TODO(vlad): Use 'parser_try_to_consume_token_with_type'? Note that this function
    //             emits an error if token type is not equal to the given one. We don't want
    //             to do that here.
    if (parser->current_token.type == TOKEN_SEMICOLON)
    {
        parser_consume_token(context);
        return_statement->is_empty = true;
        return_statement->empty_expression_location = parser->previous_token_location;
        return true;
    }

    return_statement->is_empty = false;

    if (!parse_expression(context, &return_statement->expression))
    {
        return false;
    }

    if (!parser_fetch_and_consume_token_with_type(context, TOKEN_SEMICOLON))
    {
        return false;
    }

    return true;
}

internal Bool
parse_code_block(Compilation_Context* context, Ast_Code_Block* code_block)
{
    Parser* parser = &context->parser;

    if (!parser_fetch_and_consume_token_with_type(context, TOKEN_LEFT_BRACE))
    {
        return false;
    }

    if (!parser_fetch_token(context))
    {
        return false;
    }

    while (parser->current_token.type != TOKEN_RIGHT_BRACE)
    {
        append_array(context->ast_arena, code_block->statements, Ast_Statement, (Ast_Statement){0});

        Ast_Statement* statement = &code_block->statements[code_block->statements_count - 1];
        if (!parse_statement(context, statement))
        {
            return false;
        }

        if (!parser_fetch_token(context))
        {
            return false;
        }
    }

    if (!parser_fetch_and_consume_token_with_type(context, TOKEN_RIGHT_BRACE))
    {
        return false;
    }

    code_block->end_location = parser->previous_token_location;

    return true;
}

internal Bool
parse_while_statement(Compilation_Context* context, Ast_Statement* statement)
{
    statement->kind = AST_STATEMENT_WHILE;

    Ast_While_Statement* while_statement = &statement->while_statement;

    if (!parser_fetch_and_consume_token_with_type(context, TOKEN_WHILE))
    {
        return false;
    }

    if (!parse_expression(context, &while_statement->condition))
    {
        return false;
    }

    if (!parse_code_block(context, &while_statement->body))
    {
        return false;
    }

    return true;
}

internal Bool
parse_if_statement(Compilation_Context* context, Ast_Statement* statement)
{
    Parser* parser = &context->parser;

    statement->kind = AST_STATEMENT_IF;

    Ast_If_Statement* if_statement = &statement->if_statement;

    if (!parser_fetch_and_consume_token_with_type(context, TOKEN_IF))
    {
        return false;
    }

    if (!parse_expression(context, &if_statement->condition))
    {
        return false;
    }

    if (!parse_code_block(context, &if_statement->then_code_block))
    {
        return false;
    }

    if (!parser_fetch_token(context))
    {
        return false;
    }

    if (parser->current_token.type != TOKEN_ELSE)
    {
        return true;
    }

    if (!parser_fetch_and_consume_token_with_type(context, TOKEN_ELSE))
    {
        return false;
    }

    if (!parser_fetch_token(context))
    {
        return false;
    }

    switch (parser->current_token.type)
    {
        case TOKEN_IF:
        {
            Ast_Code_Block* else_code_block = &if_statement->else_code_block;
            else_code_block->statements = allocate(context->ast_arena, Ast_Statement);
            else_code_block->statements_count = 1;
            else_code_block->statements_capacity = 1;

            Ast_Statement* chained_if_statement = &else_code_block->statements[0];
            chained_if_statement->kind = AST_STATEMENT_IF;

            {
                chained_if_statement->start_location = parser->current_token.location;
                chained_if_statement->start_location.length_in_bytes = 1; // TODO(vlad): Support other encodings.
            }

            if (!parse_if_statement(context, chained_if_statement))
            {
                return false;
            }
        } break;

        case TOKEN_LEFT_BRACE:
        {
            if (!parse_code_block(context, &if_statement->else_code_block))
            {
                return false;
            }
        } break;

        default:
        {
            FAIL("Expected 'if' or code block");
        } break;
    }

    return true;
}

internal Bool
parse_statement(Compilation_Context* context, Ast_Statement* statement)
{
    Parser* parser = &context->parser;

    if (!parser_fetch_token(context))
    {
        return false;
    }

    {
        statement->start_location = parser->current_token.location;
        statement->start_location.length_in_bytes = 1; // TODO(vlad): Support other encodings.
    }

    switch (parser->current_token.type)
    {
        case TOKEN_RETURN:
        {
            return parse_return_statement(context, statement);
        } break;

        case TOKEN_WHILE:
        {
            return parse_while_statement(context, statement);
        } break;

        case TOKEN_IF:
        {
            return parse_if_statement(context, statement);
        } break;

        case TOKEN_BREAK:
        {
            statement->kind = AST_STATEMENT_BREAK;
            statement->jump.token = parser->current_token;

            if (!parser_fetch_and_consume_token_with_type(context, TOKEN_BREAK))
            {
                return false;
            }

            if (!parser_fetch_and_consume_token_with_type(context, TOKEN_SEMICOLON))
            {
                return false;
            }

            return true;
        } break;

        case TOKEN_CONTINUE:
        {
            statement->kind = AST_STATEMENT_CONTINUE;
            statement->jump.token = parser->current_token;

            if (!parser_fetch_and_consume_token_with_type(context, TOKEN_CONTINUE))
            {
                return false;
            }

            if (!parser_fetch_and_consume_token_with_type(context, TOKEN_SEMICOLON))
            {
                return false;
            }

            return true;
        } break;

        default:
        {
            return parse_assignment_or_definition_or_call(context, statement);
        } break;
    }
}

internal Bool
parse_global_statement(Compilation_Context* context)
{
    Parser* parser = &context->parser;
    Ast* ast = &context->ast;

    Ast_Identifier identifier = {0};

    if (!parse_identifier(context, &identifier))
    {
        return false;
    }

    if (!parser_fetch_and_consume_token_with_type(context, TOKEN_COLON))
    {
        return false;
    }

    Ast_Type* type = allocate(context->ast_arena, Ast_Type);

    if (!parse_function_type(context, type))
    {
        return false;
    }

    if (!parser_fetch_and_consume_token_with_type(context, TOKEN_ASSIGN))
    {
        return false;
    }

    if (!parser_fetch_token(context))
    {
        return false;
    }

    switch (parser->current_token.type)
    {
        case TOKEN_LEFT_BRACE:
        {
            // NOTE(vlad): Function definition.
            Ast_Function_Definition function_definition = {0};
            function_definition.name = identifier;
            function_definition.type = type;

            if (!parse_code_block(context, &function_definition.body))
            {
                return false;
            }

            append_array(context->ast_arena,
                         ast->function_definitions,
                         Ast_Function_Definition,
                         function_definition);

            return true;
        } break;

        case TOKEN_FOREIGN:
        {
            // NOTE(vlad): Foreign function declaration.
            parser_consume_token(context);

            Ast_Foreign_Function foreign_function = {0};
            foreign_function.name = identifier;
            foreign_function.type = type;

            if (!parser_fetch_token(context))
            {
                return false;
            }

            if (parser->current_token.type == TOKEN_STRING)
            {
                foreign_function.library_name.token = parser->current_token;

                foreign_function.library_name.value = foreign_function.library_name.token.lexeme;
                foreign_function.library_name.value.data += 1;
                foreign_function.library_name.value.length -= 2;

                parser_consume_token(context);

                if (!parser_fetch_and_consume_token_with_type(context, TOKEN_SEMICOLON))
                {
                    return false;
                }
            }
            else
            {
                const String error_message_text = format_string(context->diagnostic_message_texts_arena,
                                                                "Failed to parse foreign function declaration: expected library name, got {}",
                                                                token_type_to_string(parser->current_token.type));

                Diagnostic_Message error = {0};
                error.level = MESSAGE_LEVEL_ERROR;
                error.location = parser->current_token.location;
                error.text = string_view(error_message_text);

                emit_diagnostic_message(context, &error);

                return false;
            }

            append_array(context->ast_arena,
                         ast->foreign_functions,
                         Ast_Foreign_Function,
                         foreign_function);

            return true;
        } break;

        default:
        {
            const String error_message_text = format_string(context->diagnostic_message_texts_arena,
                                                            "Failed to parse global statement: unexpected token type {} encountered",
                                                            token_type_to_string(parser->current_token.type));

            Diagnostic_Message error = {0};
            error.level = MESSAGE_LEVEL_ERROR;
            error.location = parser->current_token.location;
            error.text = string_view(error_message_text);

            emit_diagnostic_message(context, &error);

            return false;
        };
    }
}

internal void
parse_ast(Compilation_Context* context)
{
    Parser* parser = &context->parser;

    do
    {
        if (!parse_global_statement(context))
        {
            // TODO(vlad): Try to parse other statements.
            return;
        }

        // NOTE(vlad): Prefetching the next token to check if its type is EOF.
        if (!parser_fetch_token(context))
        {
            return;
        }
    }
    while (parser->current_token.type != TOKEN_EOF);
}
