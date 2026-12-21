#include "eon_compilation_context.h"

#include "eon_cfg.h"
#include "eon_lexical_scopes.h"
#include "eon_types.h"

internal void
create_compilation_context(Compilation_Context* context,
                           struct Arena_Provider* arena_provider,
                           const Source_File* source_file)
{
    context->arena_provider = arena_provider;

    context->scratch_arena = acquire_arena_from_provider(arena_provider, string_view("scratch"), MiB(500), MiB(1));
    context->keywords_arena = acquire_arena_from_provider(arena_provider, string_view("keywords"), MiB(10), MiB(1));

    context->diagnostic_message_texts_arena = acquire_arena_from_provider(arena_provider, string_view("diagnostic-message-texts"), MiB(10), MiB(1));
    context->diagnostic_messages_arena = acquire_arena_from_provider(arena_provider, string_view("diagnostic-messages"), MiB(10), MiB(1));
    context->ast_arena = acquire_arena_from_provider(arena_provider, string_view("ast"), MiB(50), MiB(1));
    context->lexical_scopes_arena = acquire_arena_from_provider(arena_provider, string_view("lexical-scopes"), MiB(10), MiB(1));
    context->symbols_arena = acquire_arena_from_provider(arena_provider, string_view("symbols"), MiB(10), MiB(1));
    context->types_arena = acquire_arena_from_provider(arena_provider, string_view("types"), MiB(10), MiB(1));
    context->parameter_type_ids_arena = acquire_arena_from_provider(arena_provider, string_view("function-parameter-type-ids"), MiB(10), MiB(1));

    context->tac_functions_arena = acquire_arena_from_provider(arena_provider, string_view("tac-functions"), MiB(10), MiB(1));
    context->tac_instructions_arena = acquire_arena_from_provider(arena_provider, string_view("tac-instructions"), MiB(100), MiB(1));
    context->tac_function_labels_arena = acquire_arena_from_provider(arena_provider, string_view("tac-function-labels"), MiB(10), MiB(1));
    context->tac_variables_arena = acquire_arena_from_provider(arena_provider, string_view("tac-variables"), MiB(10), MiB(1));
    context->tac_constants_arena = acquire_arena_from_provider(arena_provider, string_view("tac-constants"), MiB(10), MiB(1));
    context->tac_labels_arena = acquire_arena_from_provider(arena_provider, string_view("tac-labels"), MiB(10), MiB(1));
    context->tac_label_to_cfg_block_map_arena = acquire_arena_from_provider(arena_provider, string_view("tac-label-to-cfg-block-map"), MiB(10), MiB(1));

    context->cfg_blocks_arena = acquire_arena_from_provider(arena_provider, string_view("cfg-blocks"), MiB(10), MiB(1));
    context->phi_node_arguments_arena = acquire_arena_from_provider(arena_provider, string_view("cfg-phi-node-arguments"), MiB(10), MiB(1));

    context->mir_functions_arena = acquire_arena_from_provider(arena_provider, string_view("mir-functions"), MiB(10), MiB(1));
    context->mir_blocks_arena = acquire_arena_from_provider(arena_provider, string_view("mir-blocks"), MiB(10), MiB(1));
    context->mir_edges_arena = acquire_arena_from_provider(arena_provider, string_view("mir-edges"), MiB(10), MiB(1));
    context->mir_instructions_arena = acquire_arena_from_provider(arena_provider, string_view("mir-instructions"), MiB(100), MiB(1));
    context->mir_operands_arena = acquire_arena_from_provider(arena_provider, string_view("mir-operands"), MiB(10), MiB(1));
    context->mir_coalescing_hints_arena = acquire_arena_from_provider(arena_provider, string_view("mir-coalescing-hints"), MiB(10), MiB(1));
    context->mir_block_layouts_arena = acquire_arena_from_provider(arena_provider, string_view("mir-block-layouts"), MiB(10), MiB(1));

    context->binary_code_arena = acquire_arena_from_provider(arena_provider, string_view("binary-code"), MiB(200), MiB(1));
    context->relocations_arena = acquire_arena_from_provider(arena_provider, string_view("relocations"), MiB(10), MiB(1));
    context->object_file_buffer_arena = acquire_arena_from_provider(arena_provider, string_view("object-file-buffer"), MiB(10), MiB(1));

    context->target_architecture = DEFAULT_TARGET_ARCHITECTURE;
    context->calling_convention = DEFAULT_CALLING_CONVENTION;
    context->object_file_type = DEFAULT_OBJECT_FILE_TYPE;

    context->source_file = *source_file;

    {
        Lexer* lexer = &context->lexer;

        lexer->code = context->source_file.code;
        lexer->lexeme_start_index = 0;
        lexer->current_index = 0;
        lexer->current_line = 0;
        lexer->current_column = 0;

        const Keyword keywords[] = {
            { .type = TOKEN_FOR,   .lexeme = string_view("for"), },
            { .type = TOKEN_IF,    .lexeme = string_view("if"), },
            { .type = TOKEN_ELSE,  .lexeme = string_view("else"), },
            { .type = TOKEN_WHILE, .lexeme = string_view("while"), },
            { .type = TOKEN_TRUE,  .lexeme = string_view("true"), },
            { .type = TOKEN_FALSE, .lexeme = string_view("false"), },
            { .type = TOKEN_ARROW, .lexeme = string_view("->"), },
            { .type = TOKEN_RETURN, .lexeme = string_view("return"), },
            { .type = TOKEN_BREAK, .lexeme = string_view("break"), },
            { .type = TOKEN_CONTINUE, .lexeme = string_view("continue"), },
            { .type = TOKEN_WILDCARD, .lexeme = string_view("_"), },
            { .type = TOKEN_FOREIGN, .lexeme = string_view("#foreign"), },

            { .type = TOKEN_MUTABLE, .lexeme = string_view("mutable"), },
            { .type = TOKEN_AS, .lexeme = string_view("as"), },
            { .type = TOKEN_SIZE_OF, .lexeme = string_view("size_of"), },
        };

        lexer->keywords_count = NUMBER_OF_STATIC_ARRAY_ELEMENTS(keywords);
        lexer->keywords = allocate_array(context->keywords_arena, lexer->keywords_count, Keyword);
        for (Index i = 0;
             i < lexer->keywords_count;
             ++i)
        {
            lexer->keywords[i] = keywords[i];
        }
    }
}

internal void
destroy_compilation_context(Compilation_Context* context)
{
    for (Index scope_index = 0;
         scope_index < context->lexical_scopes_count;
         ++scope_index)
    {
        Lexical_Scope* scope = &context->lexical_scopes[scope_index];
        release_arena_to_provider(context->arena_provider, scope->symbol_ids_arena);
    }

    for (Index tac_function_index = 0;
         tac_function_index < context->tac.functions_count;
         ++tac_function_index)
    {
        Tac_Function* tac_function = &context->tac.functions[tac_function_index];

        for (Index block_index = 0;
             block_index < tac_function->cfg_blocks_count;
             ++block_index)
        {
            Cfg_Block* block = &tac_function->cfg_blocks[block_index];
            ASAN_UNPOISON_ARRAY_ELEMENT(tac_function->cfg_blocks, Cfg_Block, block_index);
            free_cfg_block(context, block);
        }
    }

    for (Index mir_function_index = 0;
         mir_function_index < context->mir.functions_count;
         ++mir_function_index)
    {
        MIR_Function* function = &context->mir.functions[mir_function_index];
        release_arena_to_provider(context->arena_provider, function->virtual_registers_arena);
        release_arena_to_provider(context->arena_provider, function->stack_slots_arena);
    }

    release_arena_to_provider(context->arena_provider, context->scratch_arena);
    release_arena_to_provider(context->arena_provider, context->keywords_arena);

    release_arena_to_provider(context->arena_provider, context->diagnostic_message_texts_arena);
    release_arena_to_provider(context->arena_provider, context->diagnostic_messages_arena);
    release_arena_to_provider(context->arena_provider, context->ast_arena);
    release_arena_to_provider(context->arena_provider, context->lexical_scopes_arena);
    release_arena_to_provider(context->arena_provider, context->symbols_arena);
    release_arena_to_provider(context->arena_provider, context->types_arena);
    release_arena_to_provider(context->arena_provider, context->parameter_type_ids_arena);

    release_arena_to_provider(context->arena_provider, context->tac_functions_arena);
    release_arena_to_provider(context->arena_provider, context->tac_instructions_arena);
    release_arena_to_provider(context->arena_provider, context->tac_function_labels_arena);
    release_arena_to_provider(context->arena_provider, context->tac_variables_arena);
    release_arena_to_provider(context->arena_provider, context->tac_constants_arena);
    release_arena_to_provider(context->arena_provider, context->tac_labels_arena);
    release_arena_to_provider(context->arena_provider, context->tac_label_to_cfg_block_map_arena);

    release_arena_to_provider(context->arena_provider, context->cfg_blocks_arena);
    release_arena_to_provider(context->arena_provider, context->phi_node_arguments_arena);

    release_arena_to_provider(context->arena_provider, context->mir_functions_arena);
    release_arena_to_provider(context->arena_provider, context->mir_blocks_arena);
    release_arena_to_provider(context->arena_provider, context->mir_edges_arena);
    release_arena_to_provider(context->arena_provider, context->mir_instructions_arena);
    release_arena_to_provider(context->arena_provider, context->mir_operands_arena);
    release_arena_to_provider(context->arena_provider, context->mir_coalescing_hints_arena);
    release_arena_to_provider(context->arena_provider, context->mir_block_layouts_arena);

    release_arena_to_provider(context->arena_provider, context->binary_code_arena);
    release_arena_to_provider(context->arena_provider, context->relocations_arena);
    release_arena_to_provider(context->arena_provider, context->object_file_buffer_arena);
}

internal Bool
has_compilation_errors(const Compilation_Context* context)
{
    for (Index i = 0;
         i < context->diagnostic_messages_count;
         ++i)
    {
        const Diagnostic_Message* message = &context->diagnostic_messages[i];
        if (message->level == MESSAGE_LEVEL_ERROR)
        {
            return true;
        }
    }

    return false;
}

internal inline Bool
has_diagnostic_messages(const Compilation_Context* context)
{
    return context->diagnostic_messages_count != 0;
}

internal void
emit_diagnostic_message(Compilation_Context* context, const Diagnostic_Message* message)
{
    append_array(context->diagnostic_messages_arena,
                 context->diagnostic_messages,
                 Diagnostic_Message,
                 *message);
}

internal String_View
dump_diagnostic_messages(Arena* messages_arena,
                         Compilation_Context* context,
                         const Message_Level max_level)
{
    Size suitable_messages_count = 0;

    for (Index message_index = 0;
         message_index < context->diagnostic_messages_count;
         ++message_index)
    {
        const Diagnostic_Message* message = &context->diagnostic_messages[message_index];

        if (message->level <= max_level)
        {
            suitable_messages_count += 1;
        }
    }

    if (suitable_messages_count == 0)
    {
        return (String_View){0};
    }

    String* formatted_messages = allocate_uninitialized_array(messages_arena, suitable_messages_count, String);

    Index total_messages_length = suitable_messages_count;

    for (Index message_index = 0, formatted_messages_index = 0;
         message_index < context->diagnostic_messages_count;
         ++message_index)
    {
        const Diagnostic_Message* message = &context->diagnostic_messages[message_index];

        if (message->level > max_level)
        {
            continue;
        }

        const String formatted_message = format_diagnostic_message(messages_arena, context, message);
        formatted_messages[formatted_messages_index++] = formatted_message;

        total_messages_length += formatted_message.length;
    }

    String result = {0};
    result.data = allocate_uninitialized_array(messages_arena, total_messages_length, char);
    result.length = total_messages_length;

    Index result_index = 0;
    for (Index formatted_message_index = 0;
         formatted_message_index < suitable_messages_count;
         ++formatted_message_index)
    {
        const String formatted_message = formatted_messages[formatted_message_index];
        for (Index char_index = 0;
             char_index < formatted_message.length;
             ++char_index)
        {
            result.data[result_index++] = formatted_message.data[char_index];
        }

        result.data[result_index++] = '\n';
    }

    return string_view(result);
}

internal Symbol_Id
create_symbol(Compilation_Context* context)
{
    append_array(context->symbols_arena, context->symbols, Symbol, (Symbol){0});
    return context->symbols_count - 1;
}

internal Symbol_Id
find_symbol_id(Compilation_Context* context,
               Lexical_Scope_Id this_lexical_scope_id,
               const String_View name)
{
    while (this_lexical_scope_id != INVALID_LEXICAL_SCOPE_ID)
    {
        Lexical_Scope* scope = &context->lexical_scopes[this_lexical_scope_id];

        for (Index symbol_id_index = 0;
             symbol_id_index < scope->symbol_ids_count;
             ++symbol_id_index)
        {
            const Symbol_Id current_symbol_id = scope->symbol_ids[symbol_id_index];

            Symbol* current_symbol = &context->symbols[current_symbol_id];
            if (strings_are_equal(current_symbol->name, name))
            {
                return current_symbol_id;
            }
        }

        this_lexical_scope_id = scope->parent_lexical_scope_id;
    }

    return UNDEFINED_SYMBOL_ID;
}

internal inline Symbol*
get_symbol_for_identifier(Compilation_Context* context, const Ast_Identifier* identifier)
{
    return get_symbol_by_id(context, identifier->symbol_id);
}

internal inline Symbol*
get_symbol_by_id(Compilation_Context* context, const Symbol_Id symbol_id)
{
    ASSERT(symbol_id != UNDEFINED_SYMBOL_ID);
    ASSERT(symbol_id != INVALID_SYMBOL_ID);
    ASSERT(0 <= symbol_id && symbol_id < context->symbols_count);

    return &context->symbols[symbol_id];
}

internal Type_Id
create_type(Compilation_Context* context)
{
    append_array(context->types_arena, context->types, Type, (Type){0});

    Type_Id type_id = {0};
    type_id.index = context->types_count - 1;
    return type_id;
}

internal inline Type*
get_exact_type_by_id(Compilation_Context* context, const Type_Id type_id)
{
    ASSERT(0 <= type_id.index && type_id.index < context->types_count);
    return &context->types[type_id.index];
}

internal inline Type*
get_type_by_id(Compilation_Context* context, const Type_Id type_id)
{
    // FIXME(vlad): Do not return builtin types by a pointer to a non-const Type.
    const Type_Id root_type_id = find_root_type_id(context, type_id);
    return get_exact_type_by_id(context, root_type_id);
}

internal Type*
get_type_for_identifier(Compilation_Context* context, const Ast_Identifier* identifier)
{
    const Symbol* symbol = get_symbol_for_identifier(context, identifier);
    return get_type_by_id(context, symbol->type_id);
}

internal inline Bool
type_is_a_root_node(Type* type)
{
    return type_id_is_undefined(type->parent_type_id);
}

internal inline Bool
type_id_is_a_root_node(Compilation_Context* context, const Type_Id type_id)
{
    Type* type = get_exact_type_by_id(context, type_id);
    return type_is_a_root_node(type);
}

internal Type_Id
find_root_type_id(Compilation_Context* context, const Type_Id type_id)
{
    Type* node = get_exact_type_by_id(context, type_id);

    if (!type_is_a_root_node(node))
    {
        // NOTE(vlad): Performing type compression here.
        node->parent_type_id = find_root_type_id(context, node->parent_type_id);
        return node->parent_type_id;
    }

    return type_id;
}

// TODO(vlad): This test would fail for non-unified types like pointers with
//             different type_ids. We should probably fix this.
internal inline Bool
type_ids_are_equal(Compilation_Context* context, const Type_Id lhs, const Type_Id rhs)
{
    const Type_Id lhs_root_type_id = find_root_type_id(context, lhs);
    const Type_Id rhs_root_type_id = find_root_type_id(context, rhs);
    return lhs_root_type_id.index == rhs_root_type_id.index;
}
