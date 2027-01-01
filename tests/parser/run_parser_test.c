#include <eon_compilation_context.h>
#include <eon_lexer.h>
#include <eon_parser.h>

#include <eon/argument_parser.h>
#include <eon/common.h>
#include <eon/default_arena_provider.h>
#include <eon/diff.h>
#include <eon/memory.h>
#include <eon/string.h>

#include <eon/platform/filesystem.h>
#include <eon/platform/time.h>
#include <eon/platform/entry_point.h>

#include <tests/golden-tests-comparison.h>

#define ENABLE_TIMER 0
#include <eon/tests/timer.h>
#include <eon/tests/diagnostics.h>

struct Configuration
{
    String_View test_directory;
};
typedef struct Configuration Configuration;

struct Builder_Context
{
    Arena* scratch_arena;
    String_Builder* builder;
    const Source_File* source_file;
    Size number_of_padding_spaces;
};
typedef struct Builder_Context Builder_Context;

internal inline void
append_padding(Builder_Context* context)
{
    for (Index i = 0;
         i < context->number_of_padding_spaces;
         ++i)
    {
        append_string(context->builder, " ");
    }
}

#define append_line_without_padding(context, ...)                       \
    do                                                                  \
    {                                                                   \
        append_string((context)->builder, format_string((context)->scratch_arena, __VA_ARGS__)); \
        append_string((context)->builder, "\n");                        \
    }                                                                   \
    while (0)

#define append_line(context, ...)                                       \
    do                                                                  \
    {                                                                   \
        append_padding(context);                                        \
        append_line_without_padding(context, __VA_ARGS__);              \
    }                                                                   \
    while (0)


internal void
append_location(Builder_Context* context, const Source_Location* location)
{
    append_line(context, "location:");
    append_line_without_padding(context, highlight_location_in_source_code(context->scratch_arena,
                                                                           context->source_file,
                                                                           location,
                                                                           context->number_of_padding_spaces + 2));
}

internal inline void
append_token(Builder_Context* context, const Token* token)
{
    context->number_of_padding_spaces += 2;

    append_location(context, &token->location);
    append_line(context, "lexeme: {}", token->lexeme);

    context->number_of_padding_spaces -= 2;
}

internal inline void
append_identifier(Builder_Context* context, const Ast_Identifier* identifier)
{
    append_line(context, "identifier:");
    append_token(context, &identifier->token);
}

internal void
append_ast_type(Builder_Context* context, const Ast_Type* type)
{
    context->number_of_padding_spaces += 2;

    append_location(context, &type->location);

    switch (type->kind)
    {
        case AST_TYPE_UNDEFINED:
        {
            UNREACHABLE();
        } break;

        case AST_TYPE_NAME:
        {
            append_line(context, "kind: named type");
            append_line(context, "is mutable: {}", type->is_mutable ? "yes" : "no");
        } break;

        case AST_TYPE_POINTER:
        {
            append_line(context, "kind: pointer");
            append_line(context, "is mutable: {}", type->is_mutable ? "yes" : "no");

            const Ast_Pointer_Type* pointer_type = &type->pointer;

            append_line(context, "pointee type:");
            append_ast_type(context, pointer_type->pointed_to);
        } break;

        case AST_TYPE_FUNCTION:
        {
            append_line(context, "kind: function");
            append_line(context, "is mutable: {}", type->is_mutable ? "yes" : "no");

            const Ast_Function_Type* function_type = &type->function;

            append_line(context, "number of parameters: {}", function_type->parameters_count);

            for (Index parameter_index = 0;
                 parameter_index < function_type->parameters_count;
                 ++parameter_index)
            {
                const Ast_Function_Parameter* parameter = &function_type->parameters[parameter_index];
                append_line(context, "parameter #{}:", parameter_index + 1);

                context->number_of_padding_spaces += 2;

                append_identifier(context, &parameter->name);

                append_line(context, "type:");
                append_ast_type(context, parameter->type);

                ASSERT(parameter->has_default_value == false);
                append_line(context, "has default argument: {}", parameter->has_default_value ? "yes" : "no");

                context->number_of_padding_spaces -= 2;
            }

            append_line(context, "return type:");
            append_ast_type(context, function_type->return_type);
        } break;

        case AST_TYPE_OMITTED:
        {
            append_line(context, "kind: omitted");
            append_line(context, "is mutable: {}", type->is_mutable ? "yes" : "no");
        } break;
    }

    context->number_of_padding_spaces -= 2;
}

internal inline void
append_string_literal(Builder_Context* context, const Ast_String_Literal* string_literal)
{
    append_line(context, "string literal:");
    context->number_of_padding_spaces += 2;
    append_line(context, "value: {}", string_literal->value);
    append_location(context, &string_literal->token.location);
    context->number_of_padding_spaces -= 2;
}

internal void append_expression(Builder_Context* context, const Ast_Expression* expression);

internal void
append_binary_expression(Builder_Context* context,
                         const Ast_Binary_Expression* binary_expression)
{
    append_line(context, "operator:");

    context->number_of_padding_spaces += 2;

    append_location(context, &binary_expression->operator.location);
    append_line(context, "lexeme: {}", binary_expression->operator.lexeme);

    context->number_of_padding_spaces -= 2;

    append_line(context, "lhs:");
    append_expression(context, binary_expression->lhs);

    append_line(context, "rhs:");
    append_expression(context, binary_expression->rhs);
}

internal void
append_unary_expression(Builder_Context* context,
                        const Ast_Unary_Expression* unary_expression)
{
    append_line(context, "operator:");

    context->number_of_padding_spaces += 2;

    append_location(context, &unary_expression->operator.location);
    append_line(context, "lexeme: {}", unary_expression->operator.lexeme);

    context->number_of_padding_spaces -= 2;

    append_line(context, "operand:");
    append_expression(context, unary_expression->operand);
}

internal void
append_expression(Builder_Context* context, const Ast_Expression* expression)
{
    context->number_of_padding_spaces += 2;

    append_location(context, &expression->location);

    switch (expression->kind)
    {
        case AST_EXPRESSION_UNDEFINED:
        {
            UNREACHABLE();
        } break;

        case AST_EXPRESSION_NUMBER:
        {
            append_line(context, "kind: number");

            const Ast_Number* number = &expression->number;
            append_line(context,
                        "is a floating-point number: {}",
                        number->is_a_floating_point_number ? "yes" : "no");
        } break;

        case AST_EXPRESSION_STRING_LITERAL:
        {
            append_line(context, "kind: string literal");

            const Ast_String_Literal* string_literal = &expression->string_literal;
            append_string_literal(context, string_literal);
        } break;

        case AST_EXPRESSION_IDENTIFIER:
        {
            append_line(context, "kind: identifier");
            append_identifier(context, &expression->identifier);
        } break;

        case AST_EXPRESSION_ADD:
        {
            append_line(context, "kind: add");
            append_binary_expression(context, &expression->binary_expression);
        } break;

        case AST_EXPRESSION_SUBTRACT:
        {
            append_line(context, "kind: subtract");
            append_binary_expression(context, &expression->binary_expression);
        } break;

        case AST_EXPRESSION_MULTIPLY:
        {
            append_line(context, "kind: multiply");
            append_binary_expression(context, &expression->binary_expression);
        } break;

        case AST_EXPRESSION_DIVIDE:
        {
            append_line(context, "kind: divide");
            append_binary_expression(context, &expression->binary_expression);
        } break;

        case AST_EXPRESSION_BITWISE_AND:
        {
            append_line(context, "kind: bitwise and");
            append_binary_expression(context, &expression->binary_expression);
        } break;

        case AST_EXPRESSION_BITWISE_OR:
        {
            append_line(context, "kind: bitwise or");
            append_binary_expression(context, &expression->binary_expression);
        } break;

        case AST_EXPRESSION_EQUAL:
        {
            append_line(context, "kind: equal");
            append_binary_expression(context, &expression->binary_expression);
        } break;

        case AST_EXPRESSION_NOT_EQUAL:
        {
            append_line(context, "kind: not equal");
            append_binary_expression(context, &expression->binary_expression);
        } break;

        case AST_EXPRESSION_LESS:
        {
            append_line(context, "kind: less");
            append_binary_expression(context, &expression->binary_expression);
        } break;

        case AST_EXPRESSION_LESS_OR_EQUAL:
        {
            append_line(context, "kind: less or equal");
            append_binary_expression(context, &expression->binary_expression);
        } break;

        case AST_EXPRESSION_GREATER:
        {
            append_line(context, "kind: greater");
            append_binary_expression(context, &expression->binary_expression);
        } break;

        case AST_EXPRESSION_GREATER_OR_EQUAL:
        {
            append_line(context, "kind: greater or equal");
            append_binary_expression(context, &expression->binary_expression);
        } break;

        case AST_EXPRESSION_NEGATE:
        {
            append_line(context, "kind: negate");
            append_unary_expression(context, &expression->unary_expression);
        } break;

        case AST_EXPRESSION_DEREFERENCE:
        {
            append_line(context, "kind: dereference");
            append_unary_expression(context, &expression->unary_expression);
        } break;

        case AST_EXPRESSION_ADDRESS_OF:
        {
            append_line(context, "kind: address-of expression");
            append_unary_expression(context, &expression->unary_expression);
        } break;

        case AST_EXPRESSION_CAST:
        {
            append_line(context, "kind: cast");

            const Ast_Cast* cast = &expression->cast;

            append_line(context, "casted expression:");
            append_expression(context, cast->casted_expression);

            append_line(context, "resulting type:");
            append_ast_type(context, cast->resulting_type);
        } break;

        case AST_EXPRESSION_SIZE_OF:
        {
            append_line(context, "kind: size-of expression");

            const Ast_Size_Of* size_of_expression = &expression->size_of_expression;

            if (size_of_expression->contains_expression)
            {
                append_line(context, "contains expression: yes");
                append_line(context, "expression:");
                append_expression(context, size_of_expression->expression);
            }
            else
            {
                append_line(context, "contains expression: no");
                append_line(context, "type:");
                append_ast_type(context, size_of_expression->type);
            }
        } break;

        case AST_EXPRESSION_CALL:
        {
            append_line(context, "kind: call");
            const Ast_Call* call = &expression->call;

            append_line(context, "called expression:");
            append_expression(context, call->called_expression);

            append_line(context, "number of arguments: {}", call->arguments_count);
            for (Index argument_index = 0;
                 argument_index < call->arguments_count;
                 ++argument_index)
            {
                const Ast_Expression* argument = call->arguments[argument_index];
                append_line(context, "argument #{}:", argument_index + 1);
                append_expression(context, argument);
            }
        } break;
    }

    context->number_of_padding_spaces -= 2;
}

internal void append_ast_code_block(Builder_Context* context, const Ast_Code_Block* code_block);

internal void
append_ast_statement(Builder_Context* context, const Ast_Statement* statement)
{
    context->number_of_padding_spaces += 2;

    append_location(context, &statement->start_location);

    switch (statement->kind)
    {
        case AST_STATEMENT_UNDEFINED:
        {
            UNREACHABLE();
        } break;

        case AST_STATEMENT_VARIABLE_DEFINITION:
        {
            append_line(context, "kind: variable definition");

            const Ast_Variable_Definition* variable = &statement->variable_definition;

            {
                append_line(context, "name:");
                context->number_of_padding_spaces += 2;
                append_identifier(context, &variable->name);
                context->number_of_padding_spaces -= 2;
            }

            append_line(context, "type:");
            append_ast_type(context, variable->type);

            append_line(context, "has initial value: {}", variable->has_initial_value ? "yes" : "no");

            if (variable->has_initial_value)
            {
                append_line(context, "initial value:");
                append_expression(context, &variable->initial_value);
            }
        } break;

        case AST_STATEMENT_ASSIGNMENT:
        {
            append_line(context, "kind: assignment");

            const Ast_Assignment* assignment = &statement->assignment;

            append_line(context, "lhs:");
            append_expression(context, &assignment->lhs);

            append_line(context, "rhs:");
            append_expression(context, &assignment->rhs);
        } break;

        case AST_STATEMENT_RETURN:
        {
            append_line(context, "kind: return");

            const Ast_Return_Statement* return_statement = &statement->return_statement;
            if (return_statement->is_empty)
            {
                append_line(context, "is empty: yes");
                append_line(context, "empty expression:");

                context->number_of_padding_spaces += 2;
                append_location(context, &return_statement->empty_expression_location);
                context->number_of_padding_spaces -= 2;
            }
            else
            {
                append_line(context, "is empty: no");
                append_line(context, "returned expression:");
                append_expression(context, &return_statement->expression);
            }
        } break;

        case AST_STATEMENT_WHILE:
        {
            append_line(context, "kind: while loop");

            const Ast_While_Statement* while_statement = &statement->while_statement;

            append_line(context, "condition:");
            append_expression(context, &while_statement->condition);

            append_line(context, "body:");
            append_ast_code_block(context, &while_statement->body);
        } break;

        case AST_STATEMENT_IF:
        {
            append_line(context, "kind: if statement");

            const Ast_If_Statement* if_statement = &statement->if_statement;

            append_line(context, "then code block:");
            append_ast_code_block(context, &if_statement->then_code_block);

            append_line(context, "else code block:");
            append_ast_code_block(context, &if_statement->else_code_block);
        } break;

        case AST_STATEMENT_CALL:
        {
            append_line(context, "kind: call");

            const Ast_Call_Statement* call_statement = &statement->call_statement;
            append_line(context, "expression:");
            append_expression(context, &call_statement->call_expression);
        } break;

        case AST_STATEMENT_BREAK:
        {
            append_line(context, "kind: break");

            const Ast_Jump* jump = &statement->jump;
            append_line(context, "token:");
            append_token(context, &jump->token);

            ASSERT(jump->destination == NULL);
            append_line(context, "destination: TBD");
        } break;

        case AST_STATEMENT_CONTINUE:
        {
            append_line(context, "kind: continue");

            const Ast_Jump* jump = &statement->jump;
            append_line(context, "token:");
            append_token(context, &jump->token);

            ASSERT(jump->destination == NULL);
            append_line(context, "destination: TBD");
        } break;
    }

    context->number_of_padding_spaces -= 2;
}

internal void
append_ast_code_block(Builder_Context* context, const Ast_Code_Block* code_block)
{
    context->number_of_padding_spaces += 2;

    append_line(context, "number of statements: {}", code_block->statements_count);

    for (Index statement_index = 0;
         statement_index < code_block->statements_count;
         ++statement_index)
    {
        const Ast_Statement* statement = &code_block->statements[statement_index];

        append_line(context, "statement #{}:", statement_index + 1);
        append_ast_statement(context, statement);
    }

    context->number_of_padding_spaces -= 2;
}

internal String_View
convert_ast_to_string(Arena* test_arena,
                      Arena* scratch_arena,
                      const Compilation_Context* context)
{
    const Ast* ast = &context->ast;
    const Source_File* source_file = &context->source_file;

    String_Builder builder = {0};
    create_string_builder(&builder, test_arena);

    Builder_Context builder_context = {0};
    builder_context.scratch_arena = scratch_arena;
    builder_context.builder = &builder;
    builder_context.source_file = source_file;

    append_line(&builder_context, "Parsed {} function definitions", ast->function_definitions_count);

    for (Index function_index = 0;
         function_index < ast->function_definitions_count;
         ++function_index)
    {
        const Ast_Function_Definition* function = &ast->function_definitions[function_index];

        append_line(&builder_context, "\nFunction definition:");

        builder_context.number_of_padding_spaces += 2;
        append_identifier(&builder_context, &function->name);

        append_line(&builder_context, "type:");
        append_ast_type(&builder_context, function->type);

        append_line(&builder_context, "body:");
        append_ast_code_block(&builder_context, &function->body);

        builder_context.number_of_padding_spaces -= 2;
    }

    append_line(&builder_context, "\nParsed {} foreign function declarations", ast->foreign_functions_count);

    for (Index function_index = 0;
         function_index < ast->foreign_functions_count;
         ++function_index)
    {
        const Ast_Foreign_Function* function = &ast->foreign_functions[function_index];

        append_line(&builder_context, "\nForeign function declaration:");

        builder_context.number_of_padding_spaces += 2;
        append_identifier(&builder_context, &function->name);

        append_line(&builder_context, "type:");
        append_ast_type(&builder_context, function->type);

        {
            append_line(&builder_context, "library:");

            builder_context.number_of_padding_spaces += 2;
            append_string_literal(&builder_context, &function->library_name);
            builder_context.number_of_padding_spaces -= 2;
        }

        builder_context.number_of_padding_spaces -= 2;
    }

    return string_builder_to_string(&builder);
}

internal int
eon_main(const String_View* arguments, const Size arguments_count)
{
    Configuration configuration = {0};

    Arena* test_arena = create_arena("test", GiB(2), MiB(1));
    Arena* scratch_arena = create_arena("test-scratch", MiB(500), MiB(1));

    // NOTE(vlad): Parsing arguments.
    {
        Argument_Parser parser = create_argument_parser(test_arena, NULL, 0);

        parse_command_line_arguments(&parser, arguments, arguments_count);

        if (parser.free_arguments_count == 0)
        {
            println("Error: test directory was not provided.");
            return EXIT_FAILURE;
        }
        else if (parser.free_arguments_count > 1)
        {
            print("Error: unknown arguments encountered:");
            for (Index argument_index = 1;
                 argument_index < parser.free_arguments_count;
                 ++argument_index)
            {
                print(" {}", *parser.free_arguments[argument_index]);
            }
            println("");

            return EXIT_FAILURE;
        }

        configuration.test_directory = *parser.free_arguments[0];
    }

    const Timestamp test_start_timestamp = platform_get_current_monotonic_timestamp();
    Bool test_failed = false;

#if OS_WINDOWS
    const char DIRECTORY_SEPARATOR = '\\';
#else
    const char DIRECTORY_SEPARATOR = '/';
#endif

    const String_View main_filename = string_view(format_string(test_arena,
                                                                "{}{}main.eon",
                                                                configuration.test_directory,
                                                                DIRECTORY_SEPARATOR));

    START_TIMER(reading_file);
    const Read_File_Result result = platform_read_entire_text_file(test_arena, main_filename);
    END_TIMER(reading_file, "File read");

    if (result.status != READ_FILE_SUCCESS)
    {
        println("Error: failed to read file {}", main_filename);
        destroy_arena(test_arena);
        return EXIT_FAILURE;
    }

    Source_File source_file = {0};
    source_file.filename = main_filename;
    source_file.code = string_view(result.content);

    Arena_Provider arena_provider = {0};
    Compilation_Context context = {0};

    START_TIMER(context_created);
    create_compilation_context(&context, &arena_provider, &source_file);
    END_TIMER(context_created, "Compilation context created");

    START_TIMER(ast_parsing);
    parse_ast(&context);
    END_TIMER(ast_parsing, "AST parsed");

    // TODO(vlad): Make this a CLI parameter.
    Bool canonize_output = false;

    if (has_diagnostic_messages(&context))
    {
        test_failed = true;
        goto cleanup;
    }

    {
        START_TIMER(comparing_ast_strings);

        const String_View ast_string = convert_ast_to_string(test_arena, scratch_arena, &context);
        const String_View ast_filename = string_view(format_string(test_arena,
                                                                   "{}{}expected-ast",
                                                                   configuration.test_directory,
                                                                   DIRECTORY_SEPARATOR));

        const Bool success = compare_outputs_and_optionally_canonize(context.scratch_arena,
                                                                     string_view("AST"),
                                                                     ast_filename,
                                                                     ast_string,
                                                                     canonize_output);
        test_failed = !success;

        END_TIMER(comparing_ast_strings, "AST compared");
    }

cleanup:
    {
        START_TIMER(comparing_diagnostic_messages);

        const String_View diagnostic_messages = dump_canonized_diagnostic_messages(&context);
        const String_View diagnostics_filename = string_view(format_string(test_arena,
                                                                           "{}{}expected-stdout",
                                                                           configuration.test_directory,
                                                                           DIRECTORY_SEPARATOR));

        const Bool success = compare_outputs_and_optionally_canonize(context.scratch_arena,
                                                                     string_view("Expected stdout"),
                                                                     diagnostics_filename,
                                                                     diagnostic_messages,
                                                                     canonize_output);
        test_failed = !success;

        END_TIMER(comparing_diagnostic_messages, "Expected stdout compared");
    }

    {
        const Timestamp test_end_timestamp = platform_get_current_monotonic_timestamp();
        println("Test took {} mcs to complete", test_end_timestamp - test_start_timestamp);
    }

    return (test_failed ? EXIT_FAILURE : EXIT_SUCCESS);
}

#include <eon/argument_parser.c>
#include <eon/diff.c>
#include <eon/hash_table.c>
#include <eon/io.c>
#include <eon/memory.c>
#include <eon/string.c>

#include <tests/golden-tests-comparison.c>

#include <eon_ast.c>
#include <eon_cfg.c>
#include <eon_compilation_context.c>
#include <eon_diagnostics.c>
#include <eon_lexer.c>
#include <eon_parser.c>
#include <eon_tac.c>
#include <eon_types.c>
#include <eon_machine_ir.c>
#include <eon_lexical_scopes.c>

#include <eon/tests/diagnostics.c>
