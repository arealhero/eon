#include "eon_unit_test.h"

#include "eon_parser.h"

internal void
test_function_definitions_parsing(Test_Context* test_context)
{
    {
        CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: () -> Bool = {}");

        parse_ast(&context);
        ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

        ASSERT_EQUAL(context.ast.function_definitions_count, 1);
        ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

        const Ast_Function_Definition* definition = &context.ast.function_definitions[0];
        ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "foo");

        const Ast_Type* function_type = definition->type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
        ASSERT_FALSE(function_type->is_mutable);
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location, "() -> Bool");

        ASSERT_EQUAL(function_type->function.parameters_count, 0);

        const Ast_Type* return_type = function_type->function.return_type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
        ASSERT_FALSE(return_type->is_mutable);
        ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "Bool");
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "Bool");

        destroy_compilation_context(&context);
    }

    {
        CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: () -> void = {}");

        parse_ast(&context);
        ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

        ASSERT_EQUAL(context.ast.function_definitions_count, 1);
        ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

        const Ast_Function_Definition* definition = &context.ast.function_definitions[0];
        ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "foo");

        const Ast_Type* function_type = definition->type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
        ASSERT_FALSE(function_type->is_mutable);
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location, "() -> void");

        ASSERT_EQUAL(function_type->function.parameters_count, 0);

        const Ast_Type* return_type = function_type->function.return_type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
        ASSERT_FALSE(return_type->is_mutable);
        ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "void");

        destroy_compilation_context(&context);
    }

    {
        CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: (argument: s32) -> void = {}");

        parse_ast(&context);
        ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

        ASSERT_EQUAL(context.ast.function_definitions_count, 1);
        ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

        const Ast_Function_Definition* definition = &context.ast.function_definitions[0];
        ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "foo");

        const Ast_Type* function_type = definition->type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
        ASSERT_FALSE(function_type->is_mutable);
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location,
                                          "(argument: s32) -> void");

        ASSERT_EQUAL(function_type->function.parameters_count, 1);

        const Ast_Function_Parameter* parameter = &function_type->function.parameters[0];
        ASSERT_STRINGS_ARE_EQUAL(parameter->name.token.lexeme, "argument");

        const Ast_Type* parameter_type = parameter->type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(parameter_type->kind, AST_TYPE_NAME);
        ASSERT_FALSE(parameter_type->is_mutable);
        ASSERT_STRINGS_ARE_EQUAL(parameter_type->named_type.token.lexeme, "s32");
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&parameter_type->location, "s32");

        ASSERT_FALSE(parameter->has_default_value);

        const Ast_Type* return_type = function_type->function.return_type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
        ASSERT_FALSE(return_type->is_mutable);
        ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "void");

        destroy_compilation_context(&context);
    }

    {
        CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: () -> () -> void = {}");

        parse_ast(&context);
        ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

        ASSERT_EQUAL(context.ast.function_definitions_count, 1);
        ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

        const Ast_Function_Definition* definition = &context.ast.function_definitions[0];
        ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "foo");

        const Ast_Type* function_type = definition->type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
        ASSERT_FALSE(function_type->is_mutable);
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location,
                                          "() -> () -> void");

        ASSERT_EQUAL(function_type->function.parameters_count, 0);

        const Ast_Type* return_type = function_type->function.return_type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_FUNCTION);
        ASSERT_FALSE(return_type->is_mutable);
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "() -> void");
        ASSERT_EQUAL(return_type->function.parameters_count, 0);
        ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->function.return_type->kind, AST_TYPE_NAME);
        ASSERT_FALSE(return_type->function.return_type->is_mutable);
        ASSERT_STRINGS_ARE_EQUAL(return_type->function.return_type->named_type.token.lexeme, "void");
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->function.return_type->location,
                                          "void");

        destroy_compilation_context(&context);
    }

    {
        CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: () -> * () -> void = {}");

        parse_ast(&context);
        ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

        ASSERT_EQUAL(context.ast.function_definitions_count, 1);
        ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

        const Ast_Function_Definition* definition = &context.ast.function_definitions[0];
        ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "foo");

        const Ast_Type* function_type = definition->type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
        ASSERT_FALSE(function_type->is_mutable);
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location,
                                          "() -> * () -> void");

        ASSERT_EQUAL(function_type->function.parameters_count, 0);

        const Ast_Type* return_type = function_type->function.return_type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_POINTER);
        ASSERT_FALSE(return_type->is_mutable);
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location,
                                          "* () -> void");
        ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->pointer.pointed_to->kind, AST_TYPE_FUNCTION);
        ASSERT_FALSE(return_type->pointer.pointed_to->is_mutable);
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->pointer.pointed_to->location,
                                          "() -> void");
        ASSERT_EQUAL(return_type->pointer.pointed_to->function.parameters_count, 0);
        ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->pointer.pointed_to->function.return_type->kind, AST_TYPE_NAME);
        ASSERT_FALSE(return_type->pointer.pointed_to->function.return_type->is_mutable);
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->pointer.pointed_to->function.return_type->location,
                                          "void");
        ASSERT_STRINGS_ARE_EQUAL(return_type->pointer.pointed_to->function.return_type->named_type.token.lexeme,
                                 "void");

        destroy_compilation_context(&context);
    }

    {
        CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: (first: s32, second: Some_Type) -> void = {}");

        parse_ast(&context);
        ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

        ASSERT_EQUAL(context.ast.function_definitions_count, 1);
        ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

        const Ast_Function_Definition* definition = &context.ast.function_definitions[0];
        ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "foo");

        const Ast_Type* function_type = definition->type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
        ASSERT_FALSE(function_type->is_mutable);
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location,
                                          "(first: s32, second: Some_Type) -> void");

        ASSERT_EQUAL(function_type->function.parameters_count, 2);

        {
            const Ast_Function_Parameter* first_parameter = &function_type->function.parameters[0];
            ASSERT_STRINGS_ARE_EQUAL(first_parameter->name.token.lexeme, "first");

            const Ast_Type* first_parameter_type = first_parameter->type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(first_parameter_type->kind, AST_TYPE_NAME);
            ASSERT_FALSE(first_parameter_type->is_mutable);
            ASSERT_STRINGS_ARE_EQUAL(first_parameter_type->named_type.token.lexeme, "s32");
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&first_parameter_type->location, "s32");

            ASSERT_FALSE(first_parameter->has_default_value);
        }

        {
            const Ast_Function_Parameter* second_parameter = &function_type->function.parameters[1];
            ASSERT_STRINGS_ARE_EQUAL(second_parameter->name.token.lexeme, "second");

            const Ast_Type* second_parameter_type = second_parameter->type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(second_parameter_type->kind, AST_TYPE_NAME);
            ASSERT_FALSE(second_parameter_type->is_mutable);
            ASSERT_STRINGS_ARE_EQUAL(second_parameter_type->named_type.token.lexeme, "Some_Type");
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&second_parameter_type->location, "Some_Type");

            ASSERT_FALSE(second_parameter->has_default_value);
        }

        const Ast_Type* return_type = function_type->function.return_type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
        ASSERT_FALSE(return_type->is_mutable);
        ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "void");

        destroy_compilation_context(&context);
    }

    // NOTE(vlad): Multiple function definitions.
    {
        CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: () -> void = {}\n"
                                                 "bar: (arg: Type) -> Other_Type = {}");

        parse_ast(&context);
        ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

        ASSERT_EQUAL(context.ast.function_definitions_count, 2);
        ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

        {
            const Ast_Function_Definition* definition = &context.ast.function_definitions[0];
            ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "foo");

            const Ast_Type* function_type = definition->type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
            ASSERT_FALSE(function_type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location, "() -> void");

            ASSERT_EQUAL(function_type->function.parameters_count, 0);

            const Ast_Type* return_type = function_type->function.return_type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
            ASSERT_FALSE(return_type->is_mutable);
            ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "void");
        }

        {
            const Ast_Function_Definition* definition = &context.ast.function_definitions[1];
            ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "bar");

            const Ast_Type* function_type = definition->type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
            ASSERT_FALSE(function_type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location,
                                              "(arg: Type) -> Other_Type");

            ASSERT_EQUAL(function_type->function.parameters_count, 1);

            {
                const Ast_Function_Parameter* parameter = &function_type->function.parameters[0];
                ASSERT_STRINGS_ARE_EQUAL(parameter->name.token.lexeme, "arg");

                ASSERT_ENUM_VALUES_ARE_EQUAL(parameter->type->kind, AST_TYPE_NAME);
                ASSERT_FALSE(parameter->type->is_mutable);
                ASSERT_STRINGS_ARE_EQUAL(parameter->type->named_type.token.lexeme, "Type");
                ASSERT_LOCATION_STRINGS_ARE_EQUAL(&parameter->type->location, "Type");

                ASSERT_FALSE(parameter->has_default_value);
            }

            const Ast_Type* return_type = function_type->function.return_type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
            ASSERT_FALSE(return_type->is_mutable);
            ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "Other_Type");
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "Other_Type");
        }

        destroy_compilation_context(&context);
    }

    {
        CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: () -> f32 = {}");

        parse_ast(&context);
        ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

        ASSERT_EQUAL(context.ast.function_definitions_count, 1);
        ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

        const Ast_Function_Definition* definition = &context.ast.function_definitions[0];
        ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "foo");

        const Ast_Type* function_type = definition->type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
        ASSERT_FALSE(function_type->is_mutable);
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location, "() -> f32");

        ASSERT_EQUAL(function_type->function.parameters_count, 0);

        const Ast_Type* return_type = function_type->function.return_type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
        ASSERT_FALSE(return_type->is_mutable);
        ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "f32");
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "f32");

        destroy_compilation_context(&context);
    }

    // NOTE(vlad): Testing mutable arguments and return types.
    {
        {
            CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: (first: mutable s32, second: Some_Type) -> void = {}");

            parse_ast(&context);
            ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

            ASSERT_EQUAL(context.ast.function_definitions_count, 1);
            ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

            const Ast_Function_Definition* definition = &context.ast.function_definitions[0];
            ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "foo");

            const Ast_Type* function_type = definition->type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
            ASSERT_FALSE(function_type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location,
                                              "(first: mutable s32, second: Some_Type) -> void");

            ASSERT_EQUAL(function_type->function.parameters_count, 2);

            {
                const Ast_Function_Parameter* first_parameter = &function_type->function.parameters[0];
                ASSERT_STRINGS_ARE_EQUAL(first_parameter->name.token.lexeme, "first");

                const Ast_Type* first_parameter_type = first_parameter->type;
                ASSERT_ENUM_VALUES_ARE_EQUAL(first_parameter_type->kind, AST_TYPE_NAME);
                ASSERT_TRUE(first_parameter_type->is_mutable);
                ASSERT_STRINGS_ARE_EQUAL(first_parameter_type->named_type.token.lexeme, "s32");
                ASSERT_LOCATION_STRINGS_ARE_EQUAL(&first_parameter_type->location,
                                                  "mutable s32");

                ASSERT_FALSE(first_parameter->has_default_value);
            }

            {
                const Ast_Function_Parameter* second_parameter = &function_type->function.parameters[1];
                ASSERT_STRINGS_ARE_EQUAL(second_parameter->name.token.lexeme, "second");

                const Ast_Type* second_parameter_type = second_parameter->type;
                ASSERT_ENUM_VALUES_ARE_EQUAL(second_parameter_type->kind, AST_TYPE_NAME);
                ASSERT_FALSE(second_parameter_type->is_mutable);
                ASSERT_STRINGS_ARE_EQUAL(second_parameter_type->named_type.token.lexeme, "Some_Type");
                ASSERT_LOCATION_STRINGS_ARE_EQUAL(&second_parameter_type->location,
                                                  "Some_Type");

                ASSERT_FALSE(second_parameter->has_default_value);
            }

            const Ast_Type* return_type = function_type->function.return_type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
            ASSERT_FALSE(return_type->is_mutable);
            ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location,
                                              "void");

            destroy_compilation_context(&context);
        }

        {
            CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: (first: s32, second: mutable Some_Type) -> void = {}");

            parse_ast(&context);
            ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

            ASSERT_EQUAL(context.ast.function_definitions_count, 1);
            ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

            const Ast_Function_Definition* definition = &context.ast.function_definitions[0];
            ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "foo");

            const Ast_Type* function_type = definition->type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
            ASSERT_FALSE(function_type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location,
                                              "(first: s32, second: mutable Some_Type) -> void");

            ASSERT_EQUAL(function_type->function.parameters_count, 2);

            {
                const Ast_Function_Parameter* first_parameter = &function_type->function.parameters[0];
                ASSERT_STRINGS_ARE_EQUAL(first_parameter->name.token.lexeme, "first");

                const Ast_Type* first_parameter_type = first_parameter->type;
                ASSERT_ENUM_VALUES_ARE_EQUAL(first_parameter_type->kind, AST_TYPE_NAME);
                ASSERT_FALSE(first_parameter_type->is_mutable);
                ASSERT_STRINGS_ARE_EQUAL(first_parameter_type->named_type.token.lexeme, "s32");
                ASSERT_LOCATION_STRINGS_ARE_EQUAL(&first_parameter_type->location, "s32");

                ASSERT_FALSE(first_parameter->has_default_value);
            }

            {
                const Ast_Function_Parameter* second_parameter = &function_type->function.parameters[1];
                ASSERT_STRINGS_ARE_EQUAL(second_parameter->name.token.lexeme, "second");

                const Ast_Type* second_parameter_type = second_parameter->type;
                ASSERT_ENUM_VALUES_ARE_EQUAL(second_parameter_type->kind, AST_TYPE_NAME);
                ASSERT_TRUE(second_parameter_type->is_mutable);
                ASSERT_STRINGS_ARE_EQUAL(second_parameter_type->named_type.token.lexeme, "Some_Type");
                ASSERT_LOCATION_STRINGS_ARE_EQUAL(&second_parameter_type->location,
                                                  "mutable Some_Type");

                ASSERT_FALSE(second_parameter->has_default_value);
            }

            const Ast_Type* return_type = function_type->function.return_type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
            ASSERT_FALSE(return_type->is_mutable);
            ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "void");

            destroy_compilation_context(&context);
        }

        {
            CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: (first: mutable s32, second: mutable Some_Type) -> void = {}");

            parse_ast(&context);
            ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

            ASSERT_EQUAL(context.ast.function_definitions_count, 1);
            ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

            const Ast_Function_Definition* definition = &context.ast.function_definitions[0];
            ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "foo");

            const Ast_Type* function_type = definition->type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
            ASSERT_FALSE(function_type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location,
                                              "(first: mutable s32, second: mutable Some_Type) -> void");

            ASSERT_EQUAL(function_type->function.parameters_count, 2);

            {
                const Ast_Function_Parameter* first_parameter = &function_type->function.parameters[0];
                ASSERT_STRINGS_ARE_EQUAL(first_parameter->name.token.lexeme, "first");

                const Ast_Type* first_parameter_type = first_parameter->type;
                ASSERT_ENUM_VALUES_ARE_EQUAL(first_parameter_type->kind, AST_TYPE_NAME);
                ASSERT_TRUE(first_parameter_type->is_mutable);
                ASSERT_STRINGS_ARE_EQUAL(first_parameter_type->named_type.token.lexeme, "s32");
                ASSERT_LOCATION_STRINGS_ARE_EQUAL(&first_parameter_type->location,
                                                  "mutable s32");

                ASSERT_FALSE(first_parameter->has_default_value);
            }

            {
                const Ast_Function_Parameter* second_parameter = &function_type->function.parameters[1];
                ASSERT_STRINGS_ARE_EQUAL(second_parameter->name.token.lexeme, "second");

                const Ast_Type* second_parameter_type = second_parameter->type;
                ASSERT_ENUM_VALUES_ARE_EQUAL(second_parameter_type->kind, AST_TYPE_NAME);
                ASSERT_TRUE(second_parameter_type->is_mutable);
                ASSERT_STRINGS_ARE_EQUAL(second_parameter_type->named_type.token.lexeme, "Some_Type");
                ASSERT_LOCATION_STRINGS_ARE_EQUAL(&second_parameter_type->location,
                                                  "mutable Some_Type");

                ASSERT_FALSE(second_parameter->has_default_value);
            }

            const Ast_Type* return_type = function_type->function.return_type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
            ASSERT_FALSE(return_type->is_mutable);
            ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location,
                                              "void");

            destroy_compilation_context(&context);
        }

        {
            CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: () -> mutable f32 = {}");

            parse_ast(&context);
            ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

            ASSERT_EQUAL(context.ast.function_definitions_count, 1);
            ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

            const Ast_Function_Definition* definition = &context.ast.function_definitions[0];
            ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "foo");

            const Ast_Type* function_type = definition->type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
            ASSERT_FALSE(function_type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location,
                                              "() -> mutable f32");

            ASSERT_EQUAL(function_type->function.parameters_count, 0);

            const Ast_Type* return_type = function_type->function.return_type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
            ASSERT_TRUE(return_type->is_mutable);
            ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "f32");
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location,
                                              "mutable f32");

            destroy_compilation_context(&context);
        }

        {
            CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: () -> mutable * f32 = {}");

            parse_ast(&context);
            ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

            ASSERT_EQUAL(context.ast.function_definitions_count, 1);
            ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

            const Ast_Function_Definition* definition = &context.ast.function_definitions[0];
            ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "foo");

            const Ast_Type* function_type = definition->type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
            ASSERT_FALSE(function_type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location,
                                              "() -> mutable * f32");

            ASSERT_EQUAL(function_type->function.parameters_count, 0);

            const Ast_Type* return_type = function_type->function.return_type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_POINTER);
            ASSERT_TRUE(return_type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location,
                                              "mutable * f32");
            ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->pointer.pointed_to->kind, AST_TYPE_NAME);
            ASSERT_FALSE(return_type->pointer.pointed_to->is_mutable);
            ASSERT_STRINGS_ARE_EQUAL(return_type->pointer.pointed_to->named_type.token.lexeme, "f32");
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->pointer.pointed_to->location,
                                              "f32");

            destroy_compilation_context(&context);
        }

        {
            CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: () -> * mutable f32 = {}");

            parse_ast(&context);
            ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

            ASSERT_EQUAL(context.ast.function_definitions_count, 1);
            ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

            const Ast_Function_Definition* definition = &context.ast.function_definitions[0];
            ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "foo");

            const Ast_Type* function_type = definition->type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
            ASSERT_FALSE(function_type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location,
                                              "() -> * mutable f32");

            ASSERT_EQUAL(function_type->function.parameters_count, 0);

            const Ast_Type* return_type = function_type->function.return_type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_POINTER);
            ASSERT_FALSE(return_type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location,
                                              "* mutable f32");
            ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->pointer.pointed_to->kind, AST_TYPE_NAME);
            ASSERT_TRUE(return_type->pointer.pointed_to->is_mutable);
            ASSERT_STRINGS_ARE_EQUAL(return_type->pointer.pointed_to->named_type.token.lexeme, "f32");
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->pointer.pointed_to->location,
                                              "mutable f32");

            destroy_compilation_context(&context);
        }

        {
            CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: () -> mutable * mutable f32 = {}");

            parse_ast(&context);
            ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

            ASSERT_EQUAL(context.ast.function_definitions_count, 1);
            ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

            const Ast_Function_Definition* definition = &context.ast.function_definitions[0];
            ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "foo");

            const Ast_Type* function_type = definition->type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
            ASSERT_FALSE(function_type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location,
                                              "() -> mutable * mutable f32");

            ASSERT_EQUAL(function_type->function.parameters_count, 0);

            const Ast_Type* return_type = function_type->function.return_type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_POINTER);
            ASSERT_TRUE(return_type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location,
                                              "mutable * mutable f32");
            ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->pointer.pointed_to->kind, AST_TYPE_NAME);
            ASSERT_TRUE(return_type->pointer.pointed_to->is_mutable);
            ASSERT_STRINGS_ARE_EQUAL(return_type->pointer.pointed_to->named_type.token.lexeme, "f32");
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->pointer.pointed_to->location,
                                              "mutable f32");

            destroy_compilation_context(&context);
        }

        {
            CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: () -> mutable * () -> void = {}");

            parse_ast(&context);
            ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

            ASSERT_EQUAL(context.ast.function_definitions_count, 1);
            ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

            const Ast_Function_Definition* definition = &context.ast.function_definitions[0];
            ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "foo");

            const Ast_Type* function_type = definition->type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
            ASSERT_FALSE(function_type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location,
                                              "() -> mutable * () -> void");

            ASSERT_EQUAL(function_type->function.parameters_count, 0);

            const Ast_Type* return_type = function_type->function.return_type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_POINTER);
            ASSERT_TRUE(return_type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location,
                                              "mutable * () -> void");
            ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->pointer.pointed_to->kind, AST_TYPE_FUNCTION);
            ASSERT_FALSE(return_type->pointer.pointed_to->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->pointer.pointed_to->location,
                                              "() -> void");
            ASSERT_EQUAL(return_type->pointer.pointed_to->function.parameters_count, 0);
            ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->pointer.pointed_to->function.return_type->kind, AST_TYPE_NAME);
            ASSERT_FALSE(return_type->pointer.pointed_to->function.return_type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->pointer.pointed_to->function.return_type->location,
                                              "void");
            ASSERT_STRINGS_ARE_EQUAL(return_type->pointer.pointed_to->function.return_type->named_type.token.lexeme, "void");

            destroy_compilation_context(&context);
        }
    }
}

internal void
test_variable_definitions_parsing(Test_Context* test_context)
{
    // NOTE(vlad): Variable without initialisation.
    {
        CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: () -> void = { variable: s32; }");

        parse_ast(&context);
        ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

        ASSERT_EQUAL(context.ast.function_definitions_count, 1);
        ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

        const Ast_Function_Definition* definition = &context.ast.function_definitions[0];
        ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "foo");

        const Ast_Type* function_type = definition->type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
        ASSERT_FALSE(function_type->is_mutable);
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location,
                                          "() -> void");

        ASSERT_EQUAL(function_type->function.parameters_count, 0);

        const Ast_Type* return_type = function_type->function.return_type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
        ASSERT_FALSE(return_type->is_mutable);
        ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "void");

        ASSERT_EQUAL(definition->body.statements_count, 1);

        const Ast_Statement* statement = &definition->body.statements[0];
        ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_VARIABLE_DEFINITION);
        ASSERT_EQUAL(statement->start_location.line, 0);
        ASSERT_EQUAL(statement->start_location.column, 20);
        ASSERT_STRINGS_ARE_EQUAL(statement->variable_definition.name.token.lexeme, "variable");

        const Ast_Type* variable_type = statement->variable_definition.type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(variable_type->kind, AST_TYPE_NAME);
        ASSERT_FALSE(variable_type->is_mutable);
        ASSERT_STRINGS_ARE_EQUAL(variable_type->named_type.token.lexeme, "s32");
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&variable_type->location, "s32");
        ASSERT_FALSE(statement->variable_definition.has_initial_value);

        destroy_compilation_context(&context);
    }

    // NOTE(vlad): Variable with initialisation.
    {
        CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: () -> void = {\n"
                                                 "    variable: s32 = 123;\n"
                                                 "}");

        parse_ast(&context);
        ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

        ASSERT_EQUAL(context.ast.function_definitions_count, 1);
        ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

        const Ast_Function_Definition* function_definition = &context.ast.function_definitions[0];
        ASSERT_STRINGS_ARE_EQUAL(function_definition->name.token.lexeme, "foo");

        const Ast_Type* function_type = function_definition->type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
        ASSERT_FALSE(function_type->is_mutable);
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location,
                                          "() -> void");

        ASSERT_EQUAL(function_type->function.parameters_count, 0);

        const Ast_Type* return_type = function_type->function.return_type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
        ASSERT_FALSE(return_type->is_mutable);
        ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "void");

        ASSERT_EQUAL(function_definition->body.statements_count, 1);

        const Ast_Statement* statement = &function_definition->body.statements[0];
        ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_VARIABLE_DEFINITION);
        ASSERT_EQUAL(statement->start_location.line, 1);
        ASSERT_EQUAL(statement->start_location.column, 4);

        const Ast_Variable_Definition* definition = &statement->variable_definition;
        ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "variable");
        ASSERT_ENUM_VALUES_ARE_EQUAL(definition->type->kind, AST_TYPE_NAME);
        ASSERT_FALSE(definition->type->is_mutable);
        ASSERT_STRINGS_ARE_EQUAL(definition->type->named_type.token.lexeme, "s32");
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&definition->type->location, "s32");

        ASSERT_TRUE(definition->has_initial_value);
        ASSERT_ENUM_VALUES_ARE_EQUAL(definition->initial_value.kind, AST_EXPRESSION_NUMBER);
        ASSERT_STRINGS_ARE_EQUAL(definition->initial_value.number.token.lexeme, "123");
        ASSERT_FALSE(definition->initial_value.number.is_a_floating_point_number);

        destroy_compilation_context(&context);
    }

    // NOTE(vlad): Variable with inferred type.
    {
        CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: () -> void = {\n"
                                                 "    variable := 123;\n"
                                                 "}");

        parse_ast(&context);
        ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

        ASSERT_EQUAL(context.ast.function_definitions_count, 1);
        ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

        const Ast_Function_Definition* function_definition = &context.ast.function_definitions[0];
        ASSERT_STRINGS_ARE_EQUAL(function_definition->name.token.lexeme, "foo");

        const Ast_Type* function_type = function_definition->type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
        ASSERT_FALSE(function_type->is_mutable);
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location,
                                          "() -> void");

        ASSERT_EQUAL(function_type->function.parameters_count, 0);

        const Ast_Type* return_type = function_type->function.return_type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
        ASSERT_FALSE(return_type->is_mutable);
        ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "void");

        ASSERT_EQUAL(function_definition->body.statements_count, 1);

        const Ast_Statement* statement = &function_definition->body.statements[0];
        ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_VARIABLE_DEFINITION);
        ASSERT_EQUAL(statement->start_location.line, 1);
        ASSERT_EQUAL(statement->start_location.column, 4);

        const Ast_Variable_Definition* definition = &statement->variable_definition;
        ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "variable");
        ASSERT_ENUM_VALUES_ARE_EQUAL(definition->type->kind, AST_TYPE_OMITTED);
        ASSERT_FALSE(definition->type->is_mutable);
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&definition->type->location, ":");

        ASSERT_TRUE(definition->has_initial_value);
        ASSERT_ENUM_VALUES_ARE_EQUAL(definition->initial_value.kind, AST_EXPRESSION_NUMBER);
        ASSERT_STRINGS_ARE_EQUAL(definition->initial_value.number.token.lexeme, "123");
        ASSERT_FALSE(definition->initial_value.number.is_a_floating_point_number);

        destroy_compilation_context(&context);
    }

    // NOTE(vlad): Multiple variable definitions.
    {
        CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: () -> void = {\n"
                                                 "    var1 := 123;\n"
                                                 "    var2: String_View;\n"
                                                 "}");

        parse_ast(&context);
        ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

        ASSERT_EQUAL(context.ast.function_definitions_count, 1);
        ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

        const Ast_Function_Definition* function_definition = &context.ast.function_definitions[0];
        ASSERT_STRINGS_ARE_EQUAL(function_definition->name.token.lexeme, "foo");

        const Ast_Type* function_type = function_definition->type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
        ASSERT_FALSE(function_type->is_mutable);
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location,
                                          "() -> void");

        ASSERT_EQUAL(function_type->function.parameters_count, 0);

        const Ast_Type* return_type = function_type->function.return_type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
        ASSERT_FALSE(return_type->is_mutable);
        ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "void");

        ASSERT_EQUAL(function_definition->body.statements_count, 2);

        {
            const Ast_Statement* statement = &function_definition->body.statements[0];
            ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_VARIABLE_DEFINITION);
            ASSERT_EQUAL(statement->start_location.line, 1);
            ASSERT_EQUAL(statement->start_location.column, 4);

            const Ast_Variable_Definition* definition = &statement->variable_definition;
            ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "var1");
            ASSERT_ENUM_VALUES_ARE_EQUAL(definition->type->kind, AST_TYPE_OMITTED);
            ASSERT_FALSE(definition->type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&definition->type->location, ":");
            ASSERT_TRUE(definition->has_initial_value);
            ASSERT_ENUM_VALUES_ARE_EQUAL(definition->initial_value.kind, AST_EXPRESSION_NUMBER);
            ASSERT_STRINGS_ARE_EQUAL(definition->initial_value.number.token.lexeme, "123");
            ASSERT_FALSE(definition->initial_value.number.is_a_floating_point_number);
        }

        {
            const Ast_Statement* statement = &function_definition->body.statements[1];
            ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_VARIABLE_DEFINITION);
            ASSERT_EQUAL(statement->start_location.line, 2);
            ASSERT_EQUAL(statement->start_location.column, 4);

            const Ast_Variable_Definition* definition = &statement->variable_definition;
            ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "var2");
            ASSERT_ENUM_VALUES_ARE_EQUAL(definition->type->kind, AST_TYPE_NAME);
            ASSERT_FALSE(definition->type->is_mutable);
            ASSERT_STRINGS_ARE_EQUAL(definition->type->named_type.token.lexeme, "String_View");
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&definition->type->location, "String_View");
            ASSERT_FALSE(definition->has_initial_value);
        }

        destroy_compilation_context(&context);
    }

    // NOTE(vlad): String_View initialisation.
    {
        CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: () -> void = {\n"
                                                 "    var: String_View = \"Hello\";\n"
                                                 "}");

        parse_ast(&context);
        ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

        ASSERT_EQUAL(context.ast.function_definitions_count, 1);
        ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

        const Ast_Function_Definition* function_definition = &context.ast.function_definitions[0];
        ASSERT_STRINGS_ARE_EQUAL(function_definition->name.token.lexeme, "foo");

        const Ast_Type* function_type = function_definition->type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
        ASSERT_FALSE(function_type->is_mutable);
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location,
                                          "() -> void");

        ASSERT_EQUAL(function_type->function.parameters_count, 0);

        const Ast_Type* return_type = function_type->function.return_type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
        ASSERT_FALSE(return_type->is_mutable);
        ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "void");

        ASSERT_EQUAL(function_definition->body.statements_count, 1);

        const Ast_Statement* statement = &function_definition->body.statements[0];
        ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_VARIABLE_DEFINITION);
        ASSERT_EQUAL(statement->start_location.line, 1);
        ASSERT_EQUAL(statement->start_location.column, 4);

        const Ast_Variable_Definition* definition = &statement->variable_definition;
        ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "var");
        ASSERT_ENUM_VALUES_ARE_EQUAL(definition->type->kind, AST_TYPE_NAME);
        ASSERT_FALSE(definition->type->is_mutable);
        ASSERT_STRINGS_ARE_EQUAL(definition->type->named_type.token.lexeme, "String_View");
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&definition->type->location, "String_View");
        ASSERT_TRUE(definition->has_initial_value);
        ASSERT_ENUM_VALUES_ARE_EQUAL(definition->initial_value.kind, AST_EXPRESSION_STRING_LITERAL);
        ASSERT_STRINGS_ARE_EQUAL(definition->initial_value.string_literal.value, "Hello");
        ASSERT_STRINGS_ARE_EQUAL(definition->initial_value.string_literal.token.lexeme, "\"Hello\"");

        destroy_compilation_context(&context);
    }

    // NOTE(vlad): Variable initialisation via other variable.
    {
        CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: () -> void = {\n"
                                                 "    var1 := 123;\n"
                                                 "    var2 := var1;\n"
                                                 "}");

        parse_ast(&context);
        ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

        ASSERT_EQUAL(context.ast.function_definitions_count, 1);
        ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

        const Ast_Function_Definition* function_definition = &context.ast.function_definitions[0];
        ASSERT_STRINGS_ARE_EQUAL(function_definition->name.token.lexeme, "foo");

        const Ast_Type* function_type = function_definition->type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
        ASSERT_FALSE(function_type->is_mutable);
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location,
                                          "() -> void");

        ASSERT_EQUAL(function_type->function.parameters_count, 0);

        const Ast_Type* return_type = function_type->function.return_type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
        ASSERT_FALSE(return_type->is_mutable);
        ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "void");

        ASSERT_EQUAL(function_definition->body.statements_count, 2);

        {
            const Ast_Statement* statement = &function_definition->body.statements[0];
            ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_VARIABLE_DEFINITION);
            ASSERT_EQUAL(statement->start_location.line, 1);
            ASSERT_EQUAL(statement->start_location.column, 4);

            const Ast_Variable_Definition* definition = &statement->variable_definition;
            ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "var1");
            ASSERT_ENUM_VALUES_ARE_EQUAL(definition->type->kind, AST_TYPE_OMITTED);
            ASSERT_FALSE(definition->type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&definition->type->location, ":");
            ASSERT_TRUE(definition->has_initial_value);
            ASSERT_ENUM_VALUES_ARE_EQUAL(definition->initial_value.kind, AST_EXPRESSION_NUMBER);
            ASSERT_STRINGS_ARE_EQUAL(definition->initial_value.number.token.lexeme, "123");
            ASSERT_FALSE(definition->initial_value.number.is_a_floating_point_number);
        }

        {
            const Ast_Statement* statement = &function_definition->body.statements[1];
            ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_VARIABLE_DEFINITION);
            ASSERT_EQUAL(statement->start_location.line, 2);
            ASSERT_EQUAL(statement->start_location.column, 4);

            const Ast_Variable_Definition* definition = &statement->variable_definition;
            ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "var2");
            ASSERT_ENUM_VALUES_ARE_EQUAL(definition->type->kind, AST_TYPE_OMITTED);
            ASSERT_FALSE(definition->type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&definition->type->location, ":");
            ASSERT_TRUE(definition->has_initial_value);
            ASSERT_ENUM_VALUES_ARE_EQUAL(definition->initial_value.kind, AST_EXPRESSION_IDENTIFIER);
            ASSERT_STRINGS_ARE_EQUAL(definition->initial_value.identifier.token.lexeme, "var1");
        }

        destroy_compilation_context(&context);
    }

    // NOTE(vlad): Pointer declaration.
    {
        CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: () -> void = {\n"
                                                 "    pointer: * s32;\n"
                                                 "}");

        parse_ast(&context);
        ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

        ASSERT_EQUAL(context.ast.function_definitions_count, 1);
        ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

        const Ast_Function_Definition* function_definition = &context.ast.function_definitions[0];
        ASSERT_STRINGS_ARE_EQUAL(function_definition->name.token.lexeme, "foo");

        const Ast_Type* function_type = function_definition->type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
        ASSERT_FALSE(function_type->is_mutable);
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location, "() -> void");

        ASSERT_EQUAL(function_type->function.parameters_count, 0);

        const Ast_Type* return_type = function_type->function.return_type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
        ASSERT_FALSE(return_type->is_mutable);
        ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "void");

        ASSERT_EQUAL(function_definition->body.statements_count, 1);

        const Ast_Statement* statement = &function_definition->body.statements[0];
        ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_VARIABLE_DEFINITION);
        ASSERT_EQUAL(statement->start_location.line, 1);
        ASSERT_EQUAL(statement->start_location.column, 4);

        const Ast_Variable_Definition* definition = &statement->variable_definition;
        ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "pointer");
        ASSERT_ENUM_VALUES_ARE_EQUAL(definition->type->kind, AST_TYPE_POINTER);
        ASSERT_FALSE(definition->type->is_mutable);
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&definition->type->location, "* s32");

        const Ast_Type* pointed_to_type = definition->type->pointer.pointed_to;
        ASSERT_ENUM_VALUES_ARE_EQUAL(pointed_to_type->kind, AST_TYPE_NAME);
        ASSERT_FALSE(pointed_to_type->is_mutable);
        ASSERT_STRINGS_ARE_EQUAL(pointed_to_type->named_type.token.lexeme, "s32");
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&pointed_to_type->location, "s32");
        ASSERT_FALSE(definition->has_initial_value);

        destroy_compilation_context(&context);
    }

    // NOTE(vlad): Pointer to a pointer declaration.
    {
        CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: () -> void = {\n"
                                                 "    pointer: ** s32;\n"
                                                 "}");

        parse_ast(&context);
        ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

        ASSERT_EQUAL(context.ast.function_definitions_count, 1);
        ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

        const Ast_Function_Definition* function_definition = &context.ast.function_definitions[0];
        ASSERT_STRINGS_ARE_EQUAL(function_definition->name.token.lexeme, "foo");

        const Ast_Type* function_type = function_definition->type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
        ASSERT_FALSE(function_type->is_mutable);
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location, "() -> void");

        ASSERT_EQUAL(function_type->function.parameters_count, 0);

        const Ast_Type* return_type = function_type->function.return_type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
        ASSERT_FALSE(return_type->is_mutable);
        ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "void");

        ASSERT_EQUAL(function_definition->body.statements_count, 1);

        const Ast_Statement* statement = &function_definition->body.statements[0];
        ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_VARIABLE_DEFINITION);
        ASSERT_EQUAL(statement->start_location.line, 1);
        ASSERT_EQUAL(statement->start_location.column, 4);

        const Ast_Variable_Definition* definition = &statement->variable_definition;
        ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "pointer");
        ASSERT_ENUM_VALUES_ARE_EQUAL(definition->type->kind, AST_TYPE_POINTER);
        ASSERT_FALSE(definition->type->is_mutable);
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&definition->type->location, "** s32");
        ASSERT_ENUM_VALUES_ARE_EQUAL(definition->type->pointer.pointed_to->kind, AST_TYPE_POINTER);
        ASSERT_FALSE(definition->type->pointer.pointed_to->is_mutable);
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&definition->type->pointer.pointed_to->location,
                                          "* s32");
        ASSERT_ENUM_VALUES_ARE_EQUAL(definition->type->pointer.pointed_to->pointer.pointed_to->kind, AST_TYPE_NAME);
        ASSERT_FALSE(definition->type->pointer.pointed_to->pointer.pointed_to->is_mutable);
        ASSERT_STRINGS_ARE_EQUAL(definition->type->pointer.pointed_to->pointer.pointed_to->named_type.token.lexeme, "s32");
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&definition->type->pointer.pointed_to->pointer.pointed_to->location,
                                          "s32");
        ASSERT_FALSE(definition->has_initial_value);

        destroy_compilation_context(&context);
    }

    // NOTE(vlad): Testing mutable variables.
    {
        {
            CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: () -> void = {\n"
                                                     "    variable: mutable s32;\n"
                                                     "}");

            parse_ast(&context);
            ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

            ASSERT_EQUAL(context.ast.function_definitions_count, 1);
            ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

            const Ast_Function_Definition* definition = &context.ast.function_definitions[0];
            ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "foo");

            const Ast_Type* function_type = definition->type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
            ASSERT_FALSE(function_type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location, "() -> void");

            ASSERT_EQUAL(function_type->function.parameters_count, 0);

            const Ast_Type* return_type = function_type->function.return_type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
            ASSERT_FALSE(return_type->is_mutable);
            ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "void");

            ASSERT_EQUAL(definition->body.statements_count, 1);

            const Ast_Statement* statement = &definition->body.statements[0];
            ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_VARIABLE_DEFINITION);
            ASSERT_EQUAL(statement->start_location.line, 1);
            ASSERT_EQUAL(statement->start_location.column, 4);

            ASSERT_STRINGS_ARE_EQUAL(statement->variable_definition.name.token.lexeme, "variable");

            const Ast_Type* variable_type = statement->variable_definition.type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(variable_type->kind, AST_TYPE_NAME);
            ASSERT_TRUE(variable_type->is_mutable);
            ASSERT_STRINGS_ARE_EQUAL(variable_type->named_type.token.lexeme, "s32");
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&variable_type->location, "mutable s32");
            ASSERT_FALSE(statement->variable_definition.has_initial_value);

            destroy_compilation_context(&context);
        }

        {
            CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: () -> void = {\n"
                                                     "    pointer: mutable * s32;\n"
                                                     "}");

            parse_ast(&context);
            ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

            ASSERT_EQUAL(context.ast.function_definitions_count, 1);
            ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

            const Ast_Function_Definition* function_definition = &context.ast.function_definitions[0];
            ASSERT_STRINGS_ARE_EQUAL(function_definition->name.token.lexeme, "foo");

            const Ast_Type* function_type = function_definition->type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
            ASSERT_FALSE(function_type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location, "() -> void");

            ASSERT_EQUAL(function_type->function.parameters_count, 0);

            const Ast_Type* return_type = function_type->function.return_type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
            ASSERT_FALSE(return_type->is_mutable);
            ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "void");

            ASSERT_EQUAL(function_definition->body.statements_count, 1);

            const Ast_Statement* statement = &function_definition->body.statements[0];
            ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_VARIABLE_DEFINITION);
            ASSERT_EQUAL(statement->start_location.line, 1);
            ASSERT_EQUAL(statement->start_location.column, 4);

            const Ast_Variable_Definition* definition = &statement->variable_definition;
            ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "pointer");
            ASSERT_ENUM_VALUES_ARE_EQUAL(definition->type->kind, AST_TYPE_POINTER);
            ASSERT_TRUE(definition->type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&definition->type->location,
                                              "mutable * s32");
            ASSERT_ENUM_VALUES_ARE_EQUAL(definition->type->pointer.pointed_to->kind, AST_TYPE_NAME);
            ASSERT_FALSE(definition->type->pointer.pointed_to->is_mutable);
            ASSERT_STRINGS_ARE_EQUAL(definition->type->pointer.pointed_to->named_type.token.lexeme, "s32");
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&definition->type->pointer.pointed_to->location,
                                              "s32");
            ASSERT_FALSE(definition->has_initial_value);

            destroy_compilation_context(&context);
        }

        {
            CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: () -> void = {\n"
                                                     "    pointer: mutable * mutable s32;\n"
                                                     "}");

            parse_ast(&context);
            ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

            ASSERT_EQUAL(context.ast.function_definitions_count, 1);
            ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

            const Ast_Function_Definition* function_definition = &context.ast.function_definitions[0];
            ASSERT_STRINGS_ARE_EQUAL(function_definition->name.token.lexeme, "foo");

            const Ast_Type* function_type = function_definition->type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
            ASSERT_FALSE(function_type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location, "() -> void");

            ASSERT_EQUAL(function_type->function.parameters_count, 0);

            const Ast_Type* return_type = function_type->function.return_type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
            ASSERT_FALSE(return_type->is_mutable);
            ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "void");

            ASSERT_EQUAL(function_definition->body.statements_count, 1);

            const Ast_Statement* statement = &function_definition->body.statements[0];
            ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_VARIABLE_DEFINITION);
            ASSERT_EQUAL(statement->start_location.line, 1);
            ASSERT_EQUAL(statement->start_location.column, 4);

            const Ast_Variable_Definition* definition = &statement->variable_definition;
            ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "pointer");
            ASSERT_ENUM_VALUES_ARE_EQUAL(definition->type->kind, AST_TYPE_POINTER);
            ASSERT_TRUE(definition->type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&definition->type->location,
                                              "mutable * mutable s32");
            ASSERT_ENUM_VALUES_ARE_EQUAL(definition->type->pointer.pointed_to->kind, AST_TYPE_NAME);
            ASSERT_TRUE(definition->type->pointer.pointed_to->is_mutable);
            ASSERT_STRINGS_ARE_EQUAL(definition->type->pointer.pointed_to->named_type.token.lexeme, "s32");
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&definition->type->pointer.pointed_to->location,
                                              "mutable s32");
            ASSERT_FALSE(definition->has_initial_value);

            destroy_compilation_context(&context);
        }

        {
            CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: () -> void = {\n"
                                                     "    variable: mutable _ = 123;\n"
                                                     "}");

            parse_ast(&context);
            ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

            ASSERT_EQUAL(context.ast.function_definitions_count, 1);
            ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

            const Ast_Function_Definition* definition = &context.ast.function_definitions[0];
            ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "foo");

            const Ast_Type* function_type = definition->type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
            ASSERT_FALSE(function_type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location, "() -> void");

            ASSERT_EQUAL(function_type->function.parameters_count, 0);

            const Ast_Type* return_type = function_type->function.return_type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
            ASSERT_FALSE(return_type->is_mutable);
            ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "void");

            ASSERT_EQUAL(definition->body.statements_count, 1);

            const Ast_Statement* statement = &definition->body.statements[0];
            ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_VARIABLE_DEFINITION);
            ASSERT_STRINGS_ARE_EQUAL(statement->variable_definition.name.token.lexeme, "variable");
            ASSERT_EQUAL(statement->start_location.line, 1);
            ASSERT_EQUAL(statement->start_location.column, 4);

            const Ast_Type* variable_type = statement->variable_definition.type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(variable_type->kind, AST_TYPE_NAME);
            ASSERT_TRUE(variable_type->is_mutable);
            ASSERT_STRINGS_ARE_EQUAL(variable_type->named_type.token.lexeme, "_");
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&variable_type->location, "mutable _");

            ASSERT_TRUE(statement->variable_definition.has_initial_value);
            ASSERT_ENUM_VALUES_ARE_EQUAL(statement->variable_definition.initial_value.kind, AST_EXPRESSION_NUMBER);
            ASSERT_STRINGS_ARE_EQUAL(statement->variable_definition.initial_value.number.token.lexeme, "123");
            ASSERT_FALSE(statement->variable_definition.initial_value.number.is_a_floating_point_number);

            destroy_compilation_context(&context);
        }
    }
}

internal void
test_return_statement_parsing(Test_Context* test_context)
{
    // NOTE(vlad): Empty return statement.
    {
        CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: () -> void = {\n"
                                                 "    return;\n"
                                                 "}");

        parse_ast(&context);
        ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

        ASSERT_EQUAL(context.ast.function_definitions_count, 1);
        ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

        const Ast_Function_Definition* definition = &context.ast.function_definitions[0];
        ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "foo");

        const Ast_Type* function_type = definition->type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
        ASSERT_FALSE(function_type->is_mutable);
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location, "() -> void");

        ASSERT_EQUAL(function_type->function.parameters_count, 0);

        const Ast_Type* return_type = function_type->function.return_type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
        ASSERT_FALSE(return_type->is_mutable);
        ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "void");

        ASSERT_EQUAL(definition->body.statements_count, 1);

        const Ast_Statement* statement = &definition->body.statements[0];
        ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_RETURN);
        ASSERT_TRUE(statement->return_statement.is_empty);
        ASSERT_EQUAL(statement->start_location.line, 1);
        ASSERT_EQUAL(statement->start_location.column, 4);

        destroy_compilation_context(&context);
    }

    // NOTE(vlad): Simple return statement with a number constant.
    {
        CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: () -> s32 = {\n"
                                                 "    return 123;\n"
                                                 "}");

        parse_ast(&context);
        ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

        ASSERT_EQUAL(context.ast.function_definitions_count, 1);
        ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

        const Ast_Function_Definition* definition = &context.ast.function_definitions[0];
        ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "foo");

        const Ast_Type* function_type = definition->type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
        ASSERT_FALSE(function_type->is_mutable);
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location, "() -> s32");

        ASSERT_EQUAL(function_type->function.parameters_count, 0);

        const Ast_Type* return_type = function_type->function.return_type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
        ASSERT_FALSE(return_type->is_mutable);
        ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "s32");
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "s32");

        ASSERT_EQUAL(definition->body.statements_count, 1);

        const Ast_Statement* statement = &definition->body.statements[0];
        ASSERT_EQUAL(statement->start_location.line, 1);
        ASSERT_EQUAL(statement->start_location.column, 4);

        ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_RETURN);
        ASSERT_FALSE(statement->return_statement.is_empty);
        ASSERT_ENUM_VALUES_ARE_EQUAL(statement->return_statement.expression.kind, AST_EXPRESSION_NUMBER);
        ASSERT_STRINGS_ARE_EQUAL(statement->return_statement.expression.number.token.lexeme,
                                 "123");
        ASSERT_FALSE(statement->return_statement.expression.number.is_a_floating_point_number);

        destroy_compilation_context(&context);
    }
}

internal void
test_if_statement_parsing(Test_Context* test_context)
{
    // NOTE(vlad): If without else.
    {
        CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: () -> void = {\n"
                                                 "    if true { return; }\n"
                                                 "}");

        parse_ast(&context);
        ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

        ASSERT_EQUAL(context.ast.function_definitions_count, 1);
        ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

        const Ast_Function_Definition* definition = &context.ast.function_definitions[0];
        ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "foo");

        const Ast_Type* function_type = definition->type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
        ASSERT_FALSE(function_type->is_mutable);
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location, "() -> void");

        ASSERT_EQUAL(function_type->function.parameters_count, 0);

        const Ast_Type* return_type = function_type->function.return_type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
        ASSERT_FALSE(return_type->is_mutable);
        ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "void");

        ASSERT_EQUAL(definition->body.statements_count, 1);

        const Ast_Statement* statement = &definition->body.statements[0];
        ASSERT_EQUAL(statement->start_location.line, 1);
        ASSERT_EQUAL(statement->start_location.column, 4);

        ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_IF);
        const Ast_If_Statement* if_statement = &statement->if_statement;
        ASSERT_ENUM_VALUES_ARE_EQUAL(if_statement->condition.kind, AST_EXPRESSION_IDENTIFIER);
        ASSERT_ENUM_VALUES_ARE_EQUAL(if_statement->condition.identifier.token.type, TOKEN_TRUE);

        const Ast_Code_Block* then_code_block = &if_statement->if_statements;
        ASSERT_EQUAL(then_code_block->statements_count, 1);
        {
            const Ast_Statement* substatement = &then_code_block->statements[0];
            ASSERT_EQUAL(substatement->start_location.line, 1);
            ASSERT_EQUAL(substatement->start_location.column, 14);

            ASSERT_ENUM_VALUES_ARE_EQUAL(substatement->kind, AST_STATEMENT_RETURN);
            ASSERT_TRUE(substatement->return_statement.is_empty);
        }

        const Ast_Code_Block* else_code_block = &if_statement->else_statements;
        ASSERT_EQUAL(else_code_block->statements_count, 0);

        destroy_compilation_context(&context);
    }

    // NOTE(vlad): If with else.
    {
        CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: () -> void = {\n"
                                                 "    if true { return; }\n"
                                                 "    else { a := 1; }\n"
                                                 "}");

        parse_ast(&context);
        ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

        ASSERT_EQUAL(context.ast.function_definitions_count, 1);
        ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

        const Ast_Function_Definition* definition = &context.ast.function_definitions[0];
        ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "foo");

        const Ast_Type* function_type = definition->type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
        ASSERT_FALSE(function_type->is_mutable);
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location, "() -> void");

        ASSERT_EQUAL(function_type->function.parameters_count, 0);

        const Ast_Type* return_type = function_type->function.return_type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
        ASSERT_FALSE(return_type->is_mutable);
        ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "void");

        ASSERT_EQUAL(definition->body.statements_count, 1);

        const Ast_Statement* statement = &definition->body.statements[0];
        ASSERT_EQUAL(statement->start_location.line, 1);
        ASSERT_EQUAL(statement->start_location.column, 4);

        ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_IF);
        const Ast_If_Statement* if_statement = &statement->if_statement;
        ASSERT_ENUM_VALUES_ARE_EQUAL(if_statement->condition.kind, AST_EXPRESSION_IDENTIFIER);
        ASSERT_ENUM_VALUES_ARE_EQUAL(if_statement->condition.identifier.token.type, TOKEN_TRUE);

        const Ast_Code_Block* then_code_block = &if_statement->if_statements;
        ASSERT_EQUAL(then_code_block->statements_count, 1);

        {
            const Ast_Statement* substatement = &then_code_block->statements[0];
            ASSERT_EQUAL(substatement->start_location.line, 1);
            ASSERT_EQUAL(substatement->start_location.column, 14);

            ASSERT_ENUM_VALUES_ARE_EQUAL(substatement->kind, AST_STATEMENT_RETURN);
            ASSERT_TRUE(substatement->return_statement.is_empty);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&substatement->return_statement.empty_expression_location, ";");
        }

        const Ast_Code_Block* else_code_block = &if_statement->else_statements;
        ASSERT_EQUAL(else_code_block->statements_count, 1);

        {
            const Ast_Statement* substatement = &else_code_block->statements[0];
            ASSERT_EQUAL(substatement->start_location.line, 2);
            ASSERT_EQUAL(substatement->start_location.column, 11);

            ASSERT_ENUM_VALUES_ARE_EQUAL(substatement->kind, AST_STATEMENT_VARIABLE_DEFINITION);

            const Ast_Variable_Definition* variable_definition = &substatement->variable_definition;

            ASSERT_STRINGS_ARE_EQUAL(variable_definition->name.token.lexeme, "a");
            ASSERT_ENUM_VALUES_ARE_EQUAL(variable_definition->type->kind, AST_TYPE_OMITTED);
            ASSERT_FALSE(variable_definition->type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&variable_definition->type->location, ":");
            ASSERT_TRUE(variable_definition->has_initial_value);
            ASSERT_ENUM_VALUES_ARE_EQUAL(variable_definition->initial_value.kind, AST_EXPRESSION_NUMBER);
            ASSERT_STRINGS_ARE_EQUAL(variable_definition->initial_value.number.token.lexeme, "1");
            ASSERT_FALSE(variable_definition->initial_value.number.is_a_floating_point_number);
        }

        destroy_compilation_context(&context);
    }

    // NOTE(vlad): Testing chained if statements.
    {
        CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: () -> void = {\n"
                                                 "    if 1 { return 1; }\n"
                                                 "    else if 2 { return 2; }\n"
                                                 "    else { return 3; }\n"
                                                 "}");

        parse_ast(&context);
        ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

        ASSERT_EQUAL(context.ast.function_definitions_count, 1);
        ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

        const Ast_Function_Definition* definition = &context.ast.function_definitions[0];
        ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "foo");

        const Ast_Type* function_type = definition->type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
        ASSERT_FALSE(function_type->is_mutable);
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location, "() -> void");

        ASSERT_EQUAL(function_type->function.parameters_count, 0);

        const Ast_Type* return_type = function_type->function.return_type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
        ASSERT_FALSE(return_type->is_mutable);
        ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "void");

        ASSERT_EQUAL(definition->body.statements_count, 1);

        const Ast_Statement* statement = &definition->body.statements[0];
        ASSERT_EQUAL(statement->start_location.line, 1);
        ASSERT_EQUAL(statement->start_location.column, 4);

        ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_IF);

        const Ast_If_Statement* if_statement = &statement->if_statement;
        ASSERT_ENUM_VALUES_ARE_EQUAL(if_statement->condition.kind, AST_EXPRESSION_NUMBER);
        ASSERT_STRINGS_ARE_EQUAL(if_statement->condition.number.token.lexeme, "1");
        ASSERT_FALSE(if_statement->condition.number.is_a_floating_point_number);

        const Ast_Code_Block* then_code_block = &if_statement->if_statements;
        ASSERT_EQUAL(then_code_block->statements_count, 1);
        ASSERT_EQUAL(then_code_block->statements[0].start_location.line, 1);
        ASSERT_EQUAL(then_code_block->statements[0].start_location.column, 11);
        ASSERT_ENUM_VALUES_ARE_EQUAL(then_code_block->statements[0].kind, AST_STATEMENT_RETURN);

        const Ast_Return_Statement* first_return = &then_code_block->statements[0].return_statement;
        ASSERT_FALSE(first_return->is_empty);
        ASSERT_ENUM_VALUES_ARE_EQUAL(first_return->expression.kind, AST_EXPRESSION_NUMBER);
        ASSERT_STRINGS_ARE_EQUAL(first_return->expression.number.token.lexeme, "1");
        ASSERT_FALSE(first_return->expression.number.is_a_floating_point_number);

        const Ast_Code_Block* else_code_block = &if_statement->else_statements;
        ASSERT_EQUAL(else_code_block->statements_count, 1);
        ASSERT_EQUAL(else_code_block->statements[0].start_location.line, 2);
        ASSERT_EQUAL(else_code_block->statements[0].start_location.column, 9);
        ASSERT_ENUM_VALUES_ARE_EQUAL(else_code_block->statements[0].kind, AST_STATEMENT_IF);

        const Ast_If_Statement* else_if_statement = &else_code_block->statements[0].if_statement;
        ASSERT_ENUM_VALUES_ARE_EQUAL(else_if_statement->condition.kind, AST_EXPRESSION_NUMBER);
        ASSERT_STRINGS_ARE_EQUAL(else_if_statement->condition.number.token.lexeme, "2");
        ASSERT_FALSE(else_if_statement->condition.number.is_a_floating_point_number);

        const Ast_Code_Block* else_if_true_code_block = &else_if_statement->if_statements;
        ASSERT_EQUAL(else_if_true_code_block->statements_count, 1);
        ASSERT_EQUAL(else_if_true_code_block->statements[0].start_location.line, 2);
        ASSERT_EQUAL(else_if_true_code_block->statements[0].start_location.column, 16);
        ASSERT_ENUM_VALUES_ARE_EQUAL(else_if_true_code_block->statements[0].kind, AST_STATEMENT_RETURN);

        const Ast_Return_Statement* second_return = &else_if_true_code_block->statements[0].return_statement;
        ASSERT_FALSE(second_return->is_empty);
        ASSERT_ENUM_VALUES_ARE_EQUAL(second_return->expression.kind, AST_EXPRESSION_NUMBER);
        ASSERT_STRINGS_ARE_EQUAL(second_return->expression.number.token.lexeme, "2");
        ASSERT_FALSE(second_return->expression.number.is_a_floating_point_number);

        const Ast_Code_Block* else_if_false_code_block = &else_if_statement->else_statements;
        ASSERT_EQUAL(else_if_false_code_block->statements_count, 1);
        ASSERT_EQUAL(else_if_false_code_block->statements[0].start_location.line, 3);
        ASSERT_EQUAL(else_if_false_code_block->statements[0].start_location.column, 11);
        ASSERT_ENUM_VALUES_ARE_EQUAL(else_if_false_code_block->statements[0].kind, AST_STATEMENT_RETURN);

        const Ast_Return_Statement* third_return = &else_if_false_code_block->statements[0].return_statement;
        ASSERT_FALSE(third_return->is_empty);
        ASSERT_ENUM_VALUES_ARE_EQUAL(third_return->expression.kind, AST_EXPRESSION_NUMBER);
        ASSERT_STRINGS_ARE_EQUAL(third_return->expression.number.token.lexeme, "3");
        ASSERT_FALSE(third_return->expression.number.is_a_floating_point_number);

        destroy_compilation_context(&context);
    }
}

internal void
test_expressions(Test_Context* test_context)
{
    {
        CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: () -> void = {\n"
                                                 "    var1 := 0;\n"
                                                 "    var2 := (var1);\n"
                                                 "}");

        parse_ast(&context);
        ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

        ASSERT_EQUAL(context.ast.function_definitions_count, 1);
        ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

        const Ast_Function_Definition* function_definition = &context.ast.function_definitions[0];
        ASSERT_STRINGS_ARE_EQUAL(function_definition->name.token.lexeme, "foo");

        const Ast_Type* function_type = function_definition->type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
        ASSERT_FALSE(function_type->is_mutable);
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location, "() -> void");

        ASSERT_EQUAL(function_type->function.parameters_count, 0);

        const Ast_Type* return_type = function_type->function.return_type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
        ASSERT_FALSE(return_type->is_mutable);
        ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "void");

        ASSERT_EQUAL(function_definition->body.statements_count, 2);

        {
            const Ast_Statement* statement = &function_definition->body.statements[0];
            ASSERT_EQUAL(statement->start_location.line, 1);
            ASSERT_EQUAL(statement->start_location.column, 4);

            ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_VARIABLE_DEFINITION);

            const Ast_Variable_Definition* definition = &statement->variable_definition;
            ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "var1");
            ASSERT_ENUM_VALUES_ARE_EQUAL(definition->type->kind, AST_TYPE_OMITTED);
            ASSERT_FALSE(definition->type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&definition->type->location, ":");

            ASSERT_TRUE(definition->has_initial_value);
            ASSERT_ENUM_VALUES_ARE_EQUAL(definition->initial_value.kind, AST_EXPRESSION_NUMBER);
            ASSERT_STRINGS_ARE_EQUAL(definition->initial_value.number.token.lexeme, "0");
            ASSERT_FALSE(definition->initial_value.number.is_a_floating_point_number);

            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&definition->initial_value.location, "0");
        }

        {
            const Ast_Statement* statement = &function_definition->body.statements[1];
            ASSERT_EQUAL(statement->start_location.line, 2);
            ASSERT_EQUAL(statement->start_location.column, 4);

            ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_VARIABLE_DEFINITION);

            const Ast_Variable_Definition* definition = &statement->variable_definition;
            ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "var2");
            ASSERT_ENUM_VALUES_ARE_EQUAL(definition->type->kind, AST_TYPE_OMITTED);
            ASSERT_FALSE(definition->type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&definition->type->location, ":");

            ASSERT_TRUE(definition->has_initial_value);
            ASSERT_ENUM_VALUES_ARE_EQUAL(definition->initial_value.kind, AST_EXPRESSION_IDENTIFIER);
            ASSERT_STRINGS_ARE_EQUAL(definition->initial_value.identifier.token.lexeme, "var1");
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&definition->initial_value.location, "(var1)");
        }

        destroy_compilation_context(&context);
    }

    // NOTE(vlad): Testing binary expressions.
    {
        struct Binary_Expression_Test_Info
        {
            String_View source_code;
            String_View expected_operand_lexeme;
            String_View expected_operator_lexeme;
            Bool operand_is_a_floating_point_number;
        };
        typedef struct Binary_Expression_Test_Info Binary_Expression_Test_Info;

#define DECLARE_BINARY_OPERATION_TEST_INFO(operand, operation, is_a_floating_point_number) \
        (Binary_Expression_Test_Info){                                  \
            .source_code = string_view("foo: () -> void = {\n"          \
                                       "    var := " operand " " operation " " operand ";\n" \
                                       "}"),                            \
            .expected_operand_lexeme = string_view(operand),            \
            .expected_operator_lexeme = string_view(operation),         \
            .operand_is_a_floating_point_number = is_a_floating_point_number, \
        }

        const Binary_Expression_Test_Info test_infos[] = {
            DECLARE_BINARY_OPERATION_TEST_INFO("2", "+", false),
            DECLARE_BINARY_OPERATION_TEST_INFO("2", "-", false),
            DECLARE_BINARY_OPERATION_TEST_INFO("2", "*", false),
            DECLARE_BINARY_OPERATION_TEST_INFO("2", "/", false),

            DECLARE_BINARY_OPERATION_TEST_INFO("2.0", "+", true),
            DECLARE_BINARY_OPERATION_TEST_INFO("2.0", "-", true),
            DECLARE_BINARY_OPERATION_TEST_INFO("2.0", "*", true),
            DECLARE_BINARY_OPERATION_TEST_INFO("2.0", "/", true),

            DECLARE_BINARY_OPERATION_TEST_INFO("1", "==", false),
            DECLARE_BINARY_OPERATION_TEST_INFO("1", "!=", false),
            DECLARE_BINARY_OPERATION_TEST_INFO("1", "<", false),
            DECLARE_BINARY_OPERATION_TEST_INFO("1", "<=", false),
            DECLARE_BINARY_OPERATION_TEST_INFO("1", ">", false),
            DECLARE_BINARY_OPERATION_TEST_INFO("1", ">=", false),
        };
#undef DECLARE_BINARY_OPERATION_TEST_INFO

        for (Index i = 0;
             i < NUMBER_OF_STATIC_ARRAY_ELEMENTS(test_infos);
             ++i)
        {
            Binary_Expression_Test_Info test_info = test_infos[i];

            CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE(test_info.source_code);

            parse_ast(&context);
            ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

            ASSERT_EQUAL(context.ast.function_definitions_count, 1);
            ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

            const Ast_Function_Definition* function_definition = &context.ast.function_definitions[0];
            ASSERT_STRINGS_ARE_EQUAL(function_definition->name.token.lexeme, "foo");

            const Ast_Type* function_type = function_definition->type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
            ASSERT_FALSE(function_type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location, "() -> void");

            ASSERT_EQUAL(function_type->function.parameters_count, 0);

            const Ast_Type* return_type = function_type->function.return_type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
            ASSERT_FALSE(return_type->is_mutable);
            ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "void");

            ASSERT_EQUAL(function_definition->body.statements_count, 1);

            const Ast_Statement* statement = &function_definition->body.statements[0];
            ASSERT_EQUAL(statement->start_location.line, 1);
            ASSERT_EQUAL(statement->start_location.column, 4);

            ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_VARIABLE_DEFINITION);

            const Ast_Variable_Definition* definition = &statement->variable_definition;
            ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "var");
            ASSERT_ENUM_VALUES_ARE_EQUAL(definition->type->kind, AST_TYPE_OMITTED);
            ASSERT_FALSE(definition->type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&definition->type->location, ":");

            ASSERT_TRUE(definition->has_initial_value);

            switch (definition->initial_value.kind)
            {
                case AST_EXPRESSION_ADD:
                case AST_EXPRESSION_SUBTRACT:
                case AST_EXPRESSION_MULTIPLY:
                case AST_EXPRESSION_DIVIDE:

                case AST_EXPRESSION_EQUAL:
                case AST_EXPRESSION_NOT_EQUAL:
                case AST_EXPRESSION_LESS:
                case AST_EXPRESSION_LESS_OR_EQUAL:
                case AST_EXPRESSION_GREATER:
                case AST_EXPRESSION_GREATER_OR_EQUAL:
                {
                    // NOTE(vlad): OK.
                } break;

                default:
                {
                    UNREACHABLE();
                } break;
            }

            ASSERT_STRINGS_ARE_EQUAL(definition->initial_value.binary_expression.operator.lexeme,
                                     test_info.expected_operator_lexeme);

            ASSERT_ENUM_VALUES_ARE_EQUAL(definition->initial_value.binary_expression.lhs->kind, AST_EXPRESSION_NUMBER);
            ASSERT_STRINGS_ARE_EQUAL(definition->initial_value.binary_expression.lhs->number.token.lexeme,
                                     test_info.expected_operand_lexeme);
            ASSERT_EQUAL(definition->initial_value.binary_expression.lhs->number.is_a_floating_point_number,
                         test_info.operand_is_a_floating_point_number);

            ASSERT_ENUM_VALUES_ARE_EQUAL(definition->initial_value.binary_expression.rhs->kind, AST_EXPRESSION_NUMBER);
            ASSERT_STRINGS_ARE_EQUAL(definition->initial_value.binary_expression.rhs->number.token.lexeme,
                                     test_info.expected_operand_lexeme);
            ASSERT_EQUAL(definition->initial_value.binary_expression.rhs->number.is_a_floating_point_number,
                         test_info.operand_is_a_floating_point_number);

            {
                const String expected_location_string = format_string(test_context->arena,
                                                                      "{} {} {}",
                                                                      test_info.expected_operand_lexeme,
                                                                      test_info.expected_operator_lexeme,
                                                                      test_info.expected_operand_lexeme);
                ASSERT_LOCATION_STRINGS_ARE_EQUAL(&definition->initial_value.location, expected_location_string);
            }

            destroy_compilation_context(&context);
        }
    }

    // NOTE(vlad): Testing function call without arguments.
    {
        CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: () -> s32 = { return 123; }\n"
                                                 "bar: () -> void = {\n"
                                                 "    var := foo();\n"
                                                 "}");

        parse_ast(&context);
        ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

        ASSERT_EQUAL(context.ast.function_definitions_count, 2);
        ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

        {
            const Ast_Function_Definition* function_definition = &context.ast.function_definitions[0];
            ASSERT_STRINGS_ARE_EQUAL(function_definition->name.token.lexeme, "foo");

            const Ast_Type* function_type = function_definition->type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
            ASSERT_FALSE(function_type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location, "() -> s32");

            ASSERT_EQUAL(function_type->function.parameters_count, 0);

            const Ast_Type* return_type = function_type->function.return_type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
            ASSERT_FALSE(return_type->is_mutable);
            ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "s32");
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "s32");

            ASSERT_EQUAL(function_definition->body.statements_count, 1);

            const Ast_Statement* statement = &function_definition->body.statements[0];
            ASSERT_EQUAL(statement->start_location.line, 0);
            ASSERT_EQUAL(statement->start_location.column, 19);

            ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_RETURN);
            ASSERT_FALSE(statement->return_statement.is_empty);
            ASSERT_ENUM_VALUES_ARE_EQUAL(statement->return_statement.expression.kind, AST_EXPRESSION_NUMBER);
            ASSERT_STRINGS_ARE_EQUAL(statement->return_statement.expression.number.token.lexeme,
                                     "123");
            ASSERT_FALSE(statement->return_statement.expression.number.is_a_floating_point_number);

            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&statement->return_statement.expression.location, "123");
        }

        {
            const Ast_Function_Definition* function_definition = &context.ast.function_definitions[1];
            ASSERT_STRINGS_ARE_EQUAL(function_definition->name.token.lexeme, "bar");

            const Ast_Type* function_type = function_definition->type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
            ASSERT_FALSE(function_type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location, "() -> void");

            ASSERT_EQUAL(function_type->function.parameters_count, 0);

            const Ast_Type* return_type = function_type->function.return_type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
            ASSERT_FALSE(return_type->is_mutable);
            ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "void");

            ASSERT_EQUAL(function_definition->body.statements_count, 1);

            const Ast_Statement* statement = &function_definition->body.statements[0];
            ASSERT_EQUAL(statement->start_location.line, 2);
            ASSERT_EQUAL(statement->start_location.column, 4);

            ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_VARIABLE_DEFINITION);

            const Ast_Variable_Definition* definition = &statement->variable_definition;
            ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "var");
            ASSERT_ENUM_VALUES_ARE_EQUAL(definition->type->kind, AST_TYPE_OMITTED);
            ASSERT_FALSE(definition->type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&definition->type->location, ":");
            ASSERT_TRUE(definition->has_initial_value);
            ASSERT_ENUM_VALUES_ARE_EQUAL(definition->initial_value.kind, AST_EXPRESSION_CALL);

            const Ast_Call* call = &definition->initial_value.call;
            const Ast_Expression* called_expression = call->called_expression;
            ASSERT_ENUM_VALUES_ARE_EQUAL(called_expression->kind, AST_EXPRESSION_IDENTIFIER);
            ASSERT_STRINGS_ARE_EQUAL(called_expression->identifier.token.lexeme, "foo");
            ASSERT_EQUAL(call->arguments_count, 0);
        }

        destroy_compilation_context(&context);
    }

    // NOTE(vlad): Testing function call with simple arguments.
    {
        CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: (first: s32, second: s32) -> s32 = { return first + second; }\n"
                                                 "bar: () -> void = {\n"
                                                 "    var := foo(10, 20);\n"
                                                 "}");

        parse_ast(&context);
        ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

        ASSERT_EQUAL(context.ast.function_definitions_count, 2);
        ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

        {
            const Ast_Function_Definition* function_definition = &context.ast.function_definitions[1];
            ASSERT_STRINGS_ARE_EQUAL(function_definition->name.token.lexeme, "bar");

            const Ast_Type* function_type = function_definition->type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
            ASSERT_FALSE(function_type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location, "() -> void");

            ASSERT_EQUAL(function_type->function.parameters_count, 0);

            const Ast_Type* return_type = function_type->function.return_type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
            ASSERT_FALSE(return_type->is_mutable);
            ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "void");

            ASSERT_EQUAL(function_definition->body.statements_count, 1);

            const Ast_Statement* statement = &function_definition->body.statements[0];
            ASSERT_EQUAL(statement->start_location.line, 2);
            ASSERT_EQUAL(statement->start_location.column, 4);

            ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_VARIABLE_DEFINITION);

            const Ast_Variable_Definition* definition = &statement->variable_definition;
            ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "var");
            ASSERT_ENUM_VALUES_ARE_EQUAL(definition->type->kind, AST_TYPE_OMITTED);
            ASSERT_FALSE(definition->type->is_mutable);
            ASSERT_TRUE(definition->has_initial_value);
            ASSERT_ENUM_VALUES_ARE_EQUAL(definition->initial_value.kind, AST_EXPRESSION_CALL);

            const Ast_Call* call = &definition->initial_value.call;
            const Ast_Expression* called_expression = call->called_expression;
            ASSERT_ENUM_VALUES_ARE_EQUAL(called_expression->kind, AST_EXPRESSION_IDENTIFIER);
            ASSERT_STRINGS_ARE_EQUAL(called_expression->identifier.token.lexeme, "foo");
            ASSERT_EQUAL(call->arguments_count, 2);

            {
                const Ast_Expression* first_argument = call->arguments[0];
                ASSERT_ENUM_VALUES_ARE_EQUAL(first_argument->kind, AST_EXPRESSION_NUMBER);
                ASSERT_STRINGS_ARE_EQUAL(first_argument->number.token.lexeme, "10");
                ASSERT_FALSE(first_argument->number.is_a_floating_point_number);
            }

            {
                const Ast_Expression* second_argument = call->arguments[1];
                ASSERT_ENUM_VALUES_ARE_EQUAL(second_argument->kind, AST_EXPRESSION_NUMBER);
                ASSERT_STRINGS_ARE_EQUAL(second_argument->number.token.lexeme, "20");
                ASSERT_FALSE(second_argument->number.is_a_floating_point_number);
            }

            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&definition->initial_value.location, "foo(10, 20)");
        }

        destroy_compilation_context(&context);
    }

    // NOTE(vlad): Testing function call with non-trivial arguments.
    {
        CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: () -> void = {\n"
                                                 "    var := bar(10 + something * 30, baz(10, 20));\n"
                                                 "}");

        parse_ast(&context);
        ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

        ASSERT_EQUAL(context.ast.function_definitions_count, 1);
        ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

        {
            const Ast_Function_Definition* function_definition = &context.ast.function_definitions[0];
            ASSERT_STRINGS_ARE_EQUAL(function_definition->name.token.lexeme, "foo");

            const Ast_Type* function_type = function_definition->type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
            ASSERT_FALSE(function_type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location, "() -> void");

            ASSERT_EQUAL(function_type->function.parameters_count, 0);

            const Ast_Type* return_type = function_type->function.return_type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
            ASSERT_FALSE(return_type->is_mutable);
            ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "void");

            ASSERT_EQUAL(function_definition->body.statements_count, 1);

            const Ast_Statement* statement = &function_definition->body.statements[0];
            ASSERT_EQUAL(statement->start_location.line, 1);
            ASSERT_EQUAL(statement->start_location.column, 4);

            ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_VARIABLE_DEFINITION);

            const Ast_Variable_Definition* definition = &statement->variable_definition;
            ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "var");
            ASSERT_ENUM_VALUES_ARE_EQUAL(definition->type->kind, AST_TYPE_OMITTED);
            ASSERT_FALSE(definition->type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&definition->type->location, ":");
            ASSERT_TRUE(definition->has_initial_value);
            ASSERT_ENUM_VALUES_ARE_EQUAL(definition->initial_value.kind, AST_EXPRESSION_CALL);

            const Ast_Call* call = &definition->initial_value.call;
            const Ast_Expression* called_expression = call->called_expression;
            ASSERT_ENUM_VALUES_ARE_EQUAL(called_expression->kind, AST_EXPRESSION_IDENTIFIER);
            ASSERT_STRINGS_ARE_EQUAL(called_expression->identifier.token.lexeme, "bar");
            ASSERT_EQUAL(call->arguments_count, 2);

            {
                const Ast_Expression* first_argument = call->arguments[0];
                ASSERT_ENUM_VALUES_ARE_EQUAL(first_argument->kind, AST_EXPRESSION_ADD);

                ASSERT_STRINGS_ARE_EQUAL(first_argument->binary_expression.operator.lexeme, "+");

                {
                    const Ast_Expression* lhs = first_argument->binary_expression.lhs;
                    ASSERT_ENUM_VALUES_ARE_EQUAL(lhs->kind, AST_EXPRESSION_NUMBER);
                    ASSERT_STRINGS_ARE_EQUAL(lhs->number.token.lexeme, "10");
                    ASSERT_FALSE(lhs->number.is_a_floating_point_number);
                }

                {
                    const Ast_Expression* rhs = first_argument->binary_expression.rhs;
                    ASSERT_ENUM_VALUES_ARE_EQUAL(rhs->kind, AST_EXPRESSION_MULTIPLY);
                    ASSERT_STRINGS_ARE_EQUAL(rhs->binary_expression.operator.lexeme, "*");

                    ASSERT_ENUM_VALUES_ARE_EQUAL(rhs->binary_expression.lhs->kind, AST_EXPRESSION_IDENTIFIER);
                    ASSERT_STRINGS_ARE_EQUAL(rhs->binary_expression.lhs->identifier.token.lexeme, "something");

                    ASSERT_ENUM_VALUES_ARE_EQUAL(rhs->binary_expression.rhs->kind, AST_EXPRESSION_NUMBER);
                    ASSERT_STRINGS_ARE_EQUAL(rhs->binary_expression.rhs->number.token.lexeme, "30");
                    ASSERT_FALSE(rhs->binary_expression.rhs->number.is_a_floating_point_number);
                }
            }

            {
                const Ast_Expression* second_argument = call->arguments[1];
                ASSERT_ENUM_VALUES_ARE_EQUAL(second_argument->kind, AST_EXPRESSION_CALL);

                const Ast_Call* nested_call = &second_argument->call;
                const Ast_Expression* nested_called_expression = nested_call->called_expression;
                ASSERT_ENUM_VALUES_ARE_EQUAL(nested_called_expression->kind, AST_EXPRESSION_IDENTIFIER);
                ASSERT_STRINGS_ARE_EQUAL(nested_called_expression->identifier.token.lexeme, "baz");

                ASSERT_EQUAL(nested_call->arguments_count, 2);

                ASSERT_ENUM_VALUES_ARE_EQUAL(nested_call->arguments[0]->kind, AST_EXPRESSION_NUMBER);
                ASSERT_STRINGS_ARE_EQUAL(nested_call->arguments[0]->number.token.lexeme, "10");
                ASSERT_FALSE(nested_call->arguments[0]->number.is_a_floating_point_number);

                ASSERT_ENUM_VALUES_ARE_EQUAL(nested_call->arguments[1]->kind, AST_EXPRESSION_NUMBER);
                ASSERT_STRINGS_ARE_EQUAL(nested_call->arguments[1]->number.token.lexeme, "20");
                ASSERT_FALSE(nested_call->arguments[1]->number.is_a_floating_point_number);
            }

            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&definition->initial_value.location,
                                              "bar(10 + something * 30, baz(10, 20))");
        }

        destroy_compilation_context(&context);
    }

    // NOTE(vlad): Testing unary expressions.
    {
        {
            CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: () -> void = {\n"
                                                     "    var := -1;\n"
                                                     "}");

            parse_ast(&context);
            ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

            ASSERT_EQUAL(context.ast.function_definitions_count, 1);
            ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

            const Ast_Function_Definition* function_definition = &context.ast.function_definitions[0];
            ASSERT_STRINGS_ARE_EQUAL(function_definition->name.token.lexeme, "foo");

            const Ast_Type* function_type = function_definition->type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
            ASSERT_FALSE(function_type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location, "() -> void");

            ASSERT_EQUAL(function_type->function.parameters_count, 0);

            const Ast_Type* return_type = function_type->function.return_type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
            ASSERT_FALSE(return_type->is_mutable);
            ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "void");

            ASSERT_EQUAL(function_definition->body.statements_count, 1);

            const Ast_Statement* statement = &function_definition->body.statements[0];
            ASSERT_EQUAL(statement->start_location.line, 1);
            ASSERT_EQUAL(statement->start_location.column, 4);

            ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_VARIABLE_DEFINITION);

            const Ast_Variable_Definition* definition = &statement->variable_definition;
            ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "var");
            ASSERT_ENUM_VALUES_ARE_EQUAL(definition->type->kind, AST_TYPE_OMITTED);
            ASSERT_FALSE(definition->type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&definition->type->location, ":");

            ASSERT_TRUE(definition->has_initial_value);
            ASSERT_ENUM_VALUES_ARE_EQUAL(definition->initial_value.kind, AST_EXPRESSION_NEGATE);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&definition->initial_value.location, "-1");

            const Ast_Unary_Expression* unary_expression = &definition->initial_value.unary_expression;

            ASSERT_STRINGS_ARE_EQUAL(unary_expression->operator.lexeme, "-");

            ASSERT_ENUM_VALUES_ARE_EQUAL(unary_expression->operand->kind, AST_EXPRESSION_NUMBER);
            ASSERT_STRINGS_ARE_EQUAL(unary_expression->operand->number.token.lexeme, "1");
            ASSERT_FALSE(unary_expression->operand->number.is_a_floating_point_number);

            destroy_compilation_context(&context);
        }

        {
            CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: (arg: * s32) -> void = {\n"
                                                     "    var := arg* * 2;\n"
                                                     "}");

            parse_ast(&context);
            ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

            ASSERT_EQUAL(context.ast.function_definitions_count, 1);
            ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

            const Ast_Function_Definition* function_definition = &context.ast.function_definitions[0];
            ASSERT_STRINGS_ARE_EQUAL(function_definition->name.token.lexeme, "foo");

            const Ast_Type* function_type = function_definition->type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
            ASSERT_FALSE(function_type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location,
                                              "(arg: * s32) -> void");

            ASSERT_EQUAL(function_type->function.parameters_count, 1);

            {
                const Ast_Function_Parameter* parameter = &function_type->function.parameters[0];
                ASSERT_STRINGS_ARE_EQUAL(parameter->name.token.lexeme, "arg");
                ASSERT_ENUM_VALUES_ARE_EQUAL(parameter->type->kind, AST_TYPE_POINTER);
                ASSERT_FALSE(parameter->type->is_mutable);
                ASSERT_LOCATION_STRINGS_ARE_EQUAL(&parameter->type->location, "* s32");
                ASSERT_ENUM_VALUES_ARE_EQUAL(parameter->type->pointer.pointed_to->kind, AST_TYPE_NAME);
                ASSERT_FALSE(parameter->type->pointer.pointed_to->is_mutable);
                ASSERT_STRINGS_ARE_EQUAL(parameter->type->pointer.pointed_to->named_type.token.lexeme, "s32");
                ASSERT_LOCATION_STRINGS_ARE_EQUAL(&parameter->type->pointer.pointed_to->location,
                                                  "s32");
            }

            const Ast_Type* return_type = function_type->function.return_type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
            ASSERT_FALSE(return_type->is_mutable);
            ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "void");

            ASSERT_EQUAL(function_definition->body.statements_count, 1);

            const Ast_Statement* statement = &function_definition->body.statements[0];
            ASSERT_EQUAL(statement->start_location.line, 1);
            ASSERT_EQUAL(statement->start_location.column, 4);

            ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_VARIABLE_DEFINITION);

            const Ast_Variable_Definition* definition = &statement->variable_definition;
            ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "var");
            ASSERT_ENUM_VALUES_ARE_EQUAL(definition->type->kind, AST_TYPE_OMITTED);
            ASSERT_FALSE(definition->type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&definition->type->location, ":");
            ASSERT_TRUE(definition->has_initial_value);
            ASSERT_ENUM_VALUES_ARE_EQUAL(definition->initial_value.kind, AST_EXPRESSION_MULTIPLY);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&definition->initial_value.location, "arg* * 2");

            {
                const Ast_Binary_Expression* binary_expression = &definition->initial_value.binary_expression;

                ASSERT_STRINGS_ARE_EQUAL(binary_expression->operator.lexeme, "*");

                const Ast_Expression* lhs = binary_expression->lhs;
                ASSERT_ENUM_VALUES_ARE_EQUAL(lhs->kind, AST_EXPRESSION_DEREFERENCE);
                ASSERT_STRINGS_ARE_EQUAL(lhs->unary_expression.operator.lexeme, "*");
                ASSERT_LOCATION_STRINGS_ARE_EQUAL(&lhs->location, "arg*");

                ASSERT_ENUM_VALUES_ARE_EQUAL(lhs->unary_expression.operand->kind, AST_EXPRESSION_IDENTIFIER);
                ASSERT_LOCATION_STRINGS_ARE_EQUAL(&lhs->unary_expression.operand->location, "arg");

                ASSERT_STRINGS_ARE_EQUAL(lhs->unary_expression.operand->identifier.token.lexeme, "arg");
                ASSERT_LOCATION_STRINGS_ARE_EQUAL(&lhs->unary_expression.operand->identifier.token.location, "arg");

                const Ast_Expression* rhs = binary_expression->rhs;
                ASSERT_ENUM_VALUES_ARE_EQUAL(rhs->kind, AST_EXPRESSION_NUMBER);
                ASSERT_LOCATION_STRINGS_ARE_EQUAL(&rhs->location, "2");
                ASSERT_FALSE(rhs->number.is_a_floating_point_number);

                ASSERT_STRINGS_ARE_EQUAL(rhs->number.token.lexeme, "2");
                ASSERT_LOCATION_STRINGS_ARE_EQUAL(&rhs->number.token.location, "2");
            }

            destroy_compilation_context(&context);
        }

        {
            CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: (arg: * s32) -> void = {\n"
                                                     "    var := arg* + 2;\n"
                                                     "}");

            parse_ast(&context);
            ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

            ASSERT_EQUAL(context.ast.function_definitions_count, 1);
            ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

            const Ast_Function_Definition* function_definition = &context.ast.function_definitions[0];
            ASSERT_STRINGS_ARE_EQUAL(function_definition->name.token.lexeme, "foo");

            const Ast_Type* function_type = function_definition->type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
            ASSERT_FALSE(function_type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location,
                                              "(arg: * s32) -> void");

            ASSERT_EQUAL(function_type->function.parameters_count, 1);

            {
                const Ast_Function_Parameter* parameter = &function_type->function.parameters[0];
                ASSERT_STRINGS_ARE_EQUAL(parameter->name.token.lexeme, "arg");
                ASSERT_ENUM_VALUES_ARE_EQUAL(parameter->type->kind, AST_TYPE_POINTER);
                ASSERT_FALSE(parameter->type->is_mutable);
                ASSERT_LOCATION_STRINGS_ARE_EQUAL(&parameter->type->location, "* s32");
                ASSERT_ENUM_VALUES_ARE_EQUAL(parameter->type->pointer.pointed_to->kind, AST_TYPE_NAME);
                ASSERT_FALSE(parameter->type->pointer.pointed_to->is_mutable);
                ASSERT_STRINGS_ARE_EQUAL(parameter->type->pointer.pointed_to->named_type.token.lexeme, "s32");
                ASSERT_LOCATION_STRINGS_ARE_EQUAL(&parameter->type->pointer.pointed_to->location,
                                                  "s32");
            }

            const Ast_Type* return_type = function_type->function.return_type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
            ASSERT_FALSE(return_type->is_mutable);
            ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "void");

            ASSERT_EQUAL(function_definition->body.statements_count, 1);

            const Ast_Statement* statement = &function_definition->body.statements[0];
            ASSERT_EQUAL(statement->start_location.line, 1);
            ASSERT_EQUAL(statement->start_location.column, 4);

            ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_VARIABLE_DEFINITION);

            const Ast_Variable_Definition* definition = &statement->variable_definition;
            ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "var");
            ASSERT_ENUM_VALUES_ARE_EQUAL(definition->type->kind, AST_TYPE_OMITTED);
            ASSERT_FALSE(definition->type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&definition->type->location, ":");
            ASSERT_TRUE(definition->has_initial_value);
            ASSERT_ENUM_VALUES_ARE_EQUAL(definition->initial_value.kind, AST_EXPRESSION_ADD);

            {
                const Ast_Binary_Expression* binary_expression = &definition->initial_value.binary_expression;

                ASSERT_STRINGS_ARE_EQUAL(binary_expression->operator.lexeme, "+");

                const Ast_Expression* lhs = binary_expression->lhs;
                ASSERT_ENUM_VALUES_ARE_EQUAL(lhs->kind, AST_EXPRESSION_DEREFERENCE);
                ASSERT_STRINGS_ARE_EQUAL(lhs->unary_expression.operator.lexeme, "*");
                ASSERT_ENUM_VALUES_ARE_EQUAL(lhs->unary_expression.operand->kind, AST_EXPRESSION_IDENTIFIER);
                ASSERT_STRINGS_ARE_EQUAL(lhs->unary_expression.operand->identifier.token.lexeme, "arg");

                const Ast_Expression* rhs = binary_expression->rhs;
                ASSERT_ENUM_VALUES_ARE_EQUAL(rhs->kind, AST_EXPRESSION_NUMBER);
                ASSERT_STRINGS_ARE_EQUAL(rhs->number.token.lexeme, "2");
                ASSERT_FALSE(rhs->number.is_a_floating_point_number);
            }

            destroy_compilation_context(&context);
        }

        {
            CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: (arg: * * s32) -> void = {\n"
                                                     "    var := arg** * 2;\n"
                                                     "}");

            parse_ast(&context);
            ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

            ASSERT_EQUAL(context.ast.function_definitions_count, 1);
            ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

            const Ast_Function_Definition* function_definition = &context.ast.function_definitions[0];
            ASSERT_STRINGS_ARE_EQUAL(function_definition->name.token.lexeme, "foo");

            const Ast_Type* function_type = function_definition->type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
            ASSERT_FALSE(function_type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location,
                                              "(arg: * * s32) -> void");

            ASSERT_EQUAL(function_type->function.parameters_count, 1);

            {
                const Ast_Function_Parameter* parameter = &function_type->function.parameters[0];
                ASSERT_STRINGS_ARE_EQUAL(parameter->name.token.lexeme, "arg");
                ASSERT_ENUM_VALUES_ARE_EQUAL(parameter->type->kind, AST_TYPE_POINTER);
                ASSERT_FALSE(parameter->type->is_mutable);
                ASSERT_LOCATION_STRINGS_ARE_EQUAL(&parameter->type->location,
                                                  "* * s32");
                ASSERT_ENUM_VALUES_ARE_EQUAL(parameter->type->pointer.pointed_to->kind, AST_TYPE_POINTER);
                ASSERT_FALSE(parameter->type->pointer.pointed_to->is_mutable);
                ASSERT_LOCATION_STRINGS_ARE_EQUAL(&parameter->type->pointer.pointed_to->location,
                                                  "* s32");
                ASSERT_ENUM_VALUES_ARE_EQUAL(parameter->type->pointer.pointed_to->pointer.pointed_to->kind, AST_TYPE_NAME);
                ASSERT_FALSE(parameter->type->pointer.pointed_to->pointer.pointed_to->is_mutable);
                ASSERT_LOCATION_STRINGS_ARE_EQUAL(&parameter->type->pointer.pointed_to->pointer.pointed_to->location,
                                                  "s32");
                ASSERT_STRINGS_ARE_EQUAL(parameter->type->pointer.pointed_to->pointer.pointed_to->named_type.token.lexeme, "s32");
            }

            const Ast_Type* return_type = function_type->function.return_type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
            ASSERT_FALSE(return_type->is_mutable);
            ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "void");

            ASSERT_EQUAL(function_definition->body.statements_count, 1);

            const Ast_Statement* statement = &function_definition->body.statements[0];
            ASSERT_EQUAL(statement->start_location.line, 1);
            ASSERT_EQUAL(statement->start_location.column, 4);

            ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_VARIABLE_DEFINITION);

            const Ast_Variable_Definition* definition = &statement->variable_definition;
            ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "var");
            ASSERT_ENUM_VALUES_ARE_EQUAL(definition->type->kind, AST_TYPE_OMITTED);
            ASSERT_FALSE(definition->type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&definition->type->location, ":");
            ASSERT_TRUE(definition->has_initial_value);
            ASSERT_ENUM_VALUES_ARE_EQUAL(definition->initial_value.kind, AST_EXPRESSION_MULTIPLY);

            {
                const Ast_Binary_Expression* binary_expression = &definition->initial_value.binary_expression;

                ASSERT_STRINGS_ARE_EQUAL(binary_expression->operator.lexeme, "*");

                const Ast_Expression* lhs = binary_expression->lhs;
                ASSERT_ENUM_VALUES_ARE_EQUAL(lhs->kind, AST_EXPRESSION_DEREFERENCE);
                {
                    const Ast_Unary_Expression* first_dereference = &lhs->unary_expression;
                    ASSERT_STRINGS_ARE_EQUAL(first_dereference->operator.lexeme, "*");
                    ASSERT_ENUM_VALUES_ARE_EQUAL(first_dereference->operand->kind, AST_EXPRESSION_DEREFERENCE);

                    const Ast_Unary_Expression* second_dereference = &first_dereference->operand->unary_expression;
                    ASSERT_STRINGS_ARE_EQUAL(second_dereference->operator.lexeme, "*");
                    ASSERT_ENUM_VALUES_ARE_EQUAL(second_dereference->operand->kind, AST_EXPRESSION_IDENTIFIER);
                    ASSERT_STRINGS_ARE_EQUAL(second_dereference->operand->identifier.token.lexeme, "arg");
                }

                const Ast_Expression* rhs = binary_expression->rhs;
                ASSERT_ENUM_VALUES_ARE_EQUAL(rhs->kind, AST_EXPRESSION_NUMBER);
                ASSERT_STRINGS_ARE_EQUAL(rhs->number.token.lexeme, "2");
                ASSERT_FALSE(rhs->number.is_a_floating_point_number);
            }

            destroy_compilation_context(&context);
        }

        // NOTE(vlad): Dereference and multiplication without delimiting spaces.
        {
            CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: (arg: * * s32) -> void = {\n"
                                                     "    var := arg***2;\n"
                                                     "}");

            parse_ast(&context);
            ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

            ASSERT_EQUAL(context.ast.function_definitions_count, 1);
            ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

            const Ast_Function_Definition* function_definition = &context.ast.function_definitions[0];
            ASSERT_STRINGS_ARE_EQUAL(function_definition->name.token.lexeme, "foo");

            const Ast_Type* function_type = function_definition->type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
            ASSERT_FALSE(function_type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location,
                                              "(arg: * * s32) -> void");

            ASSERT_EQUAL(function_type->function.parameters_count, 1);

            {
                const Ast_Function_Parameter* parameter = &function_type->function.parameters[0];
                ASSERT_STRINGS_ARE_EQUAL(parameter->name.token.lexeme, "arg");
                ASSERT_ENUM_VALUES_ARE_EQUAL(parameter->type->kind, AST_TYPE_POINTER);
                ASSERT_FALSE(parameter->type->is_mutable);
                ASSERT_LOCATION_STRINGS_ARE_EQUAL(&parameter->type->location,
                                                  "* * s32");
                ASSERT_ENUM_VALUES_ARE_EQUAL(parameter->type->pointer.pointed_to->kind, AST_TYPE_POINTER);
                ASSERT_FALSE(parameter->type->pointer.pointed_to->is_mutable);
                ASSERT_LOCATION_STRINGS_ARE_EQUAL(&parameter->type->pointer.pointed_to->location,
                                                  "* s32");
                ASSERT_ENUM_VALUES_ARE_EQUAL(parameter->type->pointer.pointed_to->pointer.pointed_to->kind, AST_TYPE_NAME);
                ASSERT_FALSE(parameter->type->pointer.pointed_to->pointer.pointed_to->is_mutable);
                ASSERT_LOCATION_STRINGS_ARE_EQUAL(&parameter->type->pointer.pointed_to->pointer.pointed_to->location,
                                                  "s32");
                ASSERT_STRINGS_ARE_EQUAL(parameter->type->pointer.pointed_to->pointer.pointed_to->named_type.token.lexeme, "s32");
            }

            const Ast_Type* return_type = function_type->function.return_type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
            ASSERT_FALSE(return_type->is_mutable);
            ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "void");

            ASSERT_EQUAL(function_definition->body.statements_count, 1);

            const Ast_Statement* statement = &function_definition->body.statements[0];
            ASSERT_EQUAL(statement->start_location.line, 1);
            ASSERT_EQUAL(statement->start_location.column, 4);

            ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_VARIABLE_DEFINITION);

            const Ast_Variable_Definition* definition = &statement->variable_definition;
            ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "var");
            ASSERT_ENUM_VALUES_ARE_EQUAL(definition->type->kind, AST_TYPE_OMITTED);
            ASSERT_FALSE(definition->type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&definition->type->location, ":");
            ASSERT_TRUE(definition->has_initial_value);
            ASSERT_ENUM_VALUES_ARE_EQUAL(definition->initial_value.kind, AST_EXPRESSION_MULTIPLY);

            {
                const Ast_Binary_Expression* binary_expression = &definition->initial_value.binary_expression;

                ASSERT_STRINGS_ARE_EQUAL(binary_expression->operator.lexeme, "*");

                const Ast_Expression* lhs = binary_expression->lhs;
                ASSERT_ENUM_VALUES_ARE_EQUAL(lhs->kind, AST_EXPRESSION_DEREFERENCE);
                {
                    const Ast_Unary_Expression* first_dereference = &lhs->unary_expression;
                    ASSERT_STRINGS_ARE_EQUAL(first_dereference->operator.lexeme, "*");
                    ASSERT_ENUM_VALUES_ARE_EQUAL(first_dereference->operand->kind, AST_EXPRESSION_DEREFERENCE);

                    const Ast_Unary_Expression* second_dereference = &first_dereference->operand->unary_expression;
                    ASSERT_STRINGS_ARE_EQUAL(second_dereference->operator.lexeme, "*");
                    ASSERT_ENUM_VALUES_ARE_EQUAL(second_dereference->operand->kind, AST_EXPRESSION_IDENTIFIER);
                    ASSERT_STRINGS_ARE_EQUAL(second_dereference->operand->identifier.token.lexeme, "arg");
                }

                const Ast_Expression* rhs = binary_expression->rhs;
                ASSERT_ENUM_VALUES_ARE_EQUAL(rhs->kind, AST_EXPRESSION_NUMBER);
                ASSERT_STRINGS_ARE_EQUAL(rhs->number.token.lexeme, "2");
                ASSERT_FALSE(rhs->number.is_a_floating_point_number);
            }

            destroy_compilation_context(&context);
        }

        {
            CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: (arg: s32) -> void = {\n"
                                                     "    var := arg&;\n"
                                                     "}");

            parse_ast(&context);
            ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

            ASSERT_EQUAL(context.ast.function_definitions_count, 1);
            ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

            const Ast_Function_Definition* function_definition = &context.ast.function_definitions[0];
            ASSERT_STRINGS_ARE_EQUAL(function_definition->name.token.lexeme, "foo");

            const Ast_Type* function_type = function_definition->type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
            ASSERT_FALSE(function_type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location,
                                              "(arg: s32) -> void");

            ASSERT_EQUAL(function_type->function.parameters_count, 1);

            {
                const Ast_Function_Parameter* parameter = &function_type->function.parameters[0];
                ASSERT_STRINGS_ARE_EQUAL(parameter->name.token.lexeme, "arg");
                ASSERT_ENUM_VALUES_ARE_EQUAL(parameter->type->kind, AST_TYPE_NAME);
                ASSERT_FALSE(parameter->type->is_mutable);
                ASSERT_LOCATION_STRINGS_ARE_EQUAL(&parameter->type->location, "s32");
                ASSERT_STRINGS_ARE_EQUAL(parameter->type->named_type.token.lexeme, "s32");
            }

            const Ast_Type* return_type = function_type->function.return_type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
            ASSERT_FALSE(return_type->is_mutable);
            ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "void");

            ASSERT_EQUAL(function_definition->body.statements_count, 1);

            const Ast_Statement* statement = &function_definition->body.statements[0];
            ASSERT_EQUAL(statement->start_location.line, 1);
            ASSERT_EQUAL(statement->start_location.column, 4);

            ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_VARIABLE_DEFINITION);

            const Ast_Variable_Definition* definition = &statement->variable_definition;
            ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "var");
            ASSERT_ENUM_VALUES_ARE_EQUAL(definition->type->kind, AST_TYPE_OMITTED);
            ASSERT_FALSE(definition->type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&definition->type->location, ":");
            ASSERT_TRUE(definition->has_initial_value);
            ASSERT_ENUM_VALUES_ARE_EQUAL(definition->initial_value.kind, AST_EXPRESSION_ADDRESS_OF);

            const Ast_Unary_Expression* unary_expression = &definition->initial_value.unary_expression;
            ASSERT_STRINGS_ARE_EQUAL(unary_expression->operator.lexeme, "&");
            ASSERT_ENUM_VALUES_ARE_EQUAL(unary_expression->operand->kind, AST_EXPRESSION_IDENTIFIER);
            ASSERT_STRINGS_ARE_EQUAL(unary_expression->operand->identifier.token.lexeme, "arg");

            destroy_compilation_context(&context);
        }

        {
            CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: (arg: s32) -> void = {\n"
                                                     "    var := arg&* * 2;\n"
                                                     "}");

            parse_ast(&context);
            ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

            ASSERT_EQUAL(context.ast.function_definitions_count, 1);
            ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

            const Ast_Function_Definition* function_definition = &context.ast.function_definitions[0];
            ASSERT_STRINGS_ARE_EQUAL(function_definition->name.token.lexeme, "foo");

            const Ast_Type* function_type = function_definition->type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
            ASSERT_FALSE(function_type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location,
                                              "(arg: s32) -> void");

            ASSERT_EQUAL(function_type->function.parameters_count, 1);

            {
                const Ast_Function_Parameter* parameter = &function_type->function.parameters[0];
                ASSERT_STRINGS_ARE_EQUAL(parameter->name.token.lexeme, "arg");
                ASSERT_ENUM_VALUES_ARE_EQUAL(parameter->type->kind, AST_TYPE_NAME);
                ASSERT_FALSE(parameter->type->is_mutable);
                ASSERT_LOCATION_STRINGS_ARE_EQUAL(&parameter->type->location, "s32");
                ASSERT_STRINGS_ARE_EQUAL(parameter->type->named_type.token.lexeme, "s32");
            }

            const Ast_Type* return_type = function_type->function.return_type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
            ASSERT_FALSE(return_type->is_mutable);
            ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "void");

            ASSERT_EQUAL(function_definition->body.statements_count, 1);

            const Ast_Statement* statement = &function_definition->body.statements[0];
            ASSERT_EQUAL(statement->start_location.line, 1);
            ASSERT_EQUAL(statement->start_location.column, 4);

            ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_VARIABLE_DEFINITION);

            const Ast_Variable_Definition* definition = &statement->variable_definition;
            ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "var");
            ASSERT_ENUM_VALUES_ARE_EQUAL(definition->type->kind, AST_TYPE_OMITTED);
            ASSERT_FALSE(definition->type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&definition->type->location, ":");
            ASSERT_TRUE(definition->has_initial_value);
            ASSERT_ENUM_VALUES_ARE_EQUAL(definition->initial_value.kind, AST_EXPRESSION_MULTIPLY);

            {
                const Ast_Binary_Expression* binary_expression = &definition->initial_value.binary_expression;

                ASSERT_STRINGS_ARE_EQUAL(binary_expression->operator.lexeme, "*");

                const Ast_Expression* lhs = binary_expression->lhs;
                ASSERT_ENUM_VALUES_ARE_EQUAL(lhs->kind, AST_EXPRESSION_DEREFERENCE);
                {
                    const Ast_Unary_Expression* dereference = &lhs->unary_expression;
                    ASSERT_STRINGS_ARE_EQUAL(dereference->operator.lexeme, "*");
                    ASSERT_ENUM_VALUES_ARE_EQUAL(dereference->operand->kind, AST_EXPRESSION_ADDRESS_OF);

                    const Ast_Unary_Expression* address_of = &dereference->operand->unary_expression;
                    ASSERT_STRINGS_ARE_EQUAL(address_of->operator.lexeme, "&");
                    ASSERT_ENUM_VALUES_ARE_EQUAL(address_of->operand->kind, AST_EXPRESSION_IDENTIFIER);
                    ASSERT_STRINGS_ARE_EQUAL(address_of->operand->identifier.token.lexeme, "arg");
                }

                const Ast_Expression* rhs = binary_expression->rhs;
                ASSERT_ENUM_VALUES_ARE_EQUAL(rhs->kind, AST_EXPRESSION_NUMBER);
                ASSERT_STRINGS_ARE_EQUAL(rhs->number.token.lexeme, "2");
                ASSERT_FALSE(rhs->number.is_a_floating_point_number);
            }

            destroy_compilation_context(&context);
        }
    }

    // NOTE(vlad): Testing casts.
    {
        {
            CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: () -> void = {\n"
                                                     "    var := -1 as s8;\n"
                                                     "}");

            parse_ast(&context);
            ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

            ASSERT_EQUAL(context.ast.function_definitions_count, 1);
            ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

            const Ast_Function_Definition* function_definition = &context.ast.function_definitions[0];
            ASSERT_STRINGS_ARE_EQUAL(function_definition->name.token.lexeme, "foo");

            const Ast_Type* function_type = function_definition->type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
            ASSERT_FALSE(function_type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location,
                                              "() -> void");

            ASSERT_EQUAL(function_type->function.parameters_count, 0);

            const Ast_Type* return_type = function_type->function.return_type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
            ASSERT_FALSE(return_type->is_mutable);
            ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "void");

            ASSERT_EQUAL(function_definition->body.statements_count, 1);

            const Ast_Statement* statement = &function_definition->body.statements[0];
            ASSERT_EQUAL(statement->start_location.line, 1);
            ASSERT_EQUAL(statement->start_location.column, 4);

            ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_VARIABLE_DEFINITION);

            const Ast_Variable_Definition* definition = &statement->variable_definition;
            ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "var");
            ASSERT_ENUM_VALUES_ARE_EQUAL(definition->type->kind, AST_TYPE_OMITTED);
            ASSERT_FALSE(definition->type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&definition->type->location, ":");
            ASSERT_TRUE(definition->has_initial_value);
            ASSERT_ENUM_VALUES_ARE_EQUAL(definition->initial_value.kind, AST_EXPRESSION_CAST);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&definition->initial_value.location, "-1 as s8");

            {
                const Ast_Cast* cast = &definition->initial_value.cast;

                const Ast_Expression* casted_expression = cast->casted_expression;
                ASSERT_ENUM_VALUES_ARE_EQUAL(casted_expression->kind, AST_EXPRESSION_NEGATE);
                ASSERT_LOCATION_STRINGS_ARE_EQUAL(&casted_expression->location, "-1");

                {
                    const Ast_Unary_Expression* negate_expression = &casted_expression->unary_expression;
                    const Ast_Expression* operand = negate_expression->operand;

                    ASSERT_ENUM_VALUES_ARE_EQUAL(operand->kind, AST_EXPRESSION_NUMBER);
                    ASSERT_LOCATION_STRINGS_ARE_EQUAL(&operand->location, "1");
                    ASSERT_FALSE(operand->number.is_a_floating_point_number);
                }

                const Ast_Type* resulting_type = cast->resulting_type;
                ASSERT_LOCATION_STRINGS_ARE_EQUAL(&resulting_type->location, "s8");
            }

            destroy_compilation_context(&context);
        }

        {
            CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: (arg: s32) -> void = {\n"
                                                     "    var := arg as s64;\n"
                                                     "}");

            parse_ast(&context);
            ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

            ASSERT_EQUAL(context.ast.function_definitions_count, 1);
            ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

            const Ast_Function_Definition* function_definition = &context.ast.function_definitions[0];
            ASSERT_STRINGS_ARE_EQUAL(function_definition->name.token.lexeme, "foo");

            const Ast_Type* function_type = function_definition->type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
            ASSERT_FALSE(function_type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location,
                                              "(arg: s32) -> void");

            ASSERT_EQUAL(function_type->function.parameters_count, 1);

            {
                const Ast_Function_Parameter* parameter = &function_type->function.parameters[0];
                ASSERT_STRINGS_ARE_EQUAL(parameter->name.token.lexeme, "arg");
                ASSERT_ENUM_VALUES_ARE_EQUAL(parameter->type->kind, AST_TYPE_NAME);
                ASSERT_FALSE(parameter->type->is_mutable);
                ASSERT_LOCATION_STRINGS_ARE_EQUAL(&parameter->type->location, "s32");
            }

            const Ast_Type* return_type = function_type->function.return_type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
            ASSERT_FALSE(return_type->is_mutable);
            ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "void");

            ASSERT_EQUAL(function_definition->body.statements_count, 1);

            const Ast_Statement* statement = &function_definition->body.statements[0];
            ASSERT_EQUAL(statement->start_location.line, 1);
            ASSERT_EQUAL(statement->start_location.column, 4);

            ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_VARIABLE_DEFINITION);

            const Ast_Variable_Definition* definition = &statement->variable_definition;
            ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "var");
            ASSERT_ENUM_VALUES_ARE_EQUAL(definition->type->kind, AST_TYPE_OMITTED);
            ASSERT_FALSE(definition->type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&definition->type->location, ":");
            ASSERT_TRUE(definition->has_initial_value);
            ASSERT_ENUM_VALUES_ARE_EQUAL(definition->initial_value.kind, AST_EXPRESSION_CAST);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&definition->initial_value.location, "arg as s64");

            {
                const Ast_Cast* cast = &definition->initial_value.cast;

                const Ast_Expression* casted_expression = cast->casted_expression;
                ASSERT_ENUM_VALUES_ARE_EQUAL(casted_expression->kind, AST_EXPRESSION_IDENTIFIER);
                ASSERT_LOCATION_STRINGS_ARE_EQUAL(&casted_expression->location, "arg");
                ASSERT_STRINGS_ARE_EQUAL(casted_expression->identifier.token.lexeme, "arg");

                const Ast_Type* resulting_type = cast->resulting_type;
                ASSERT_ENUM_VALUES_ARE_EQUAL(resulting_type->kind, AST_TYPE_NAME);
                ASSERT_FALSE(resulting_type->is_mutable);
                ASSERT_STRINGS_ARE_EQUAL(resulting_type->named_type.token.lexeme, "s64");
                ASSERT_LOCATION_STRINGS_ARE_EQUAL(&resulting_type->location, "s64");
            }

            destroy_compilation_context(&context);
        }

        {
            CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: (arg: u64) -> void = {\n"
                                                     "    var := arg as * () -> void;\n"
                                                     "}");

            parse_ast(&context);
            ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

            ASSERT_EQUAL(context.ast.function_definitions_count, 1);
            ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

            const Ast_Function_Definition* function_definition = &context.ast.function_definitions[0];
            ASSERT_STRINGS_ARE_EQUAL(function_definition->name.token.lexeme, "foo");

            const Ast_Type* function_type = function_definition->type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
            ASSERT_FALSE(function_type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location,
                                              "(arg: u64) -> void");

            ASSERT_EQUAL(function_type->function.parameters_count, 1);

            {
                const Ast_Function_Parameter* parameter = &function_type->function.parameters[0];
                ASSERT_STRINGS_ARE_EQUAL(parameter->name.token.lexeme, "arg");
                ASSERT_ENUM_VALUES_ARE_EQUAL(parameter->type->kind, AST_TYPE_NAME);
                ASSERT_FALSE(parameter->type->is_mutable);
                ASSERT_LOCATION_STRINGS_ARE_EQUAL(&parameter->type->location, "u64");
            }

            const Ast_Type* return_type = function_type->function.return_type;
            ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
            ASSERT_FALSE(return_type->is_mutable);
            ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "void");

            ASSERT_EQUAL(function_definition->body.statements_count, 1);

            const Ast_Statement* statement = &function_definition->body.statements[0];
            ASSERT_EQUAL(statement->start_location.line, 1);
            ASSERT_EQUAL(statement->start_location.column, 4);

            ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_VARIABLE_DEFINITION);

            const Ast_Variable_Definition* definition = &statement->variable_definition;
            ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "var");
            ASSERT_ENUM_VALUES_ARE_EQUAL(definition->type->kind, AST_TYPE_OMITTED);
            ASSERT_FALSE(definition->type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&definition->type->location, ":");
            ASSERT_TRUE(definition->has_initial_value);
            ASSERT_ENUM_VALUES_ARE_EQUAL(definition->initial_value.kind, AST_EXPRESSION_CAST);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&definition->initial_value.location, "arg as * () -> void");

            {
                const Ast_Cast* cast = &definition->initial_value.cast;

                const Ast_Expression* casted_expression = cast->casted_expression;
                ASSERT_ENUM_VALUES_ARE_EQUAL(casted_expression->kind, AST_EXPRESSION_IDENTIFIER);
                ASSERT_LOCATION_STRINGS_ARE_EQUAL(&casted_expression->location, "arg");
                ASSERT_STRINGS_ARE_EQUAL(casted_expression->identifier.token.lexeme, "arg");

                const Ast_Type* resulting_type = cast->resulting_type;
                ASSERT_LOCATION_STRINGS_ARE_EQUAL(&resulting_type->location, "* () -> void");
            }

            destroy_compilation_context(&context);
        }

        // {
        //     CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: (arg: * s32) -> void = {\n"
        //                                              "    var := arg* as s64;\n"
        //                                              "}");

        //     parse_ast(&context);
        //     ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

        //     ASSERT_EQUAL(context.ast.function_definitions_count, 1);
        //     ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

        //     const Ast_Function_Definition* function_definition = &context.ast.function_definitions[0];
        //     ASSERT_STRINGS_ARE_EQUAL(function_definition->name.token.lexeme, "foo");

        //     const Ast_Type* function_type = function_definition->type;
        //     ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
        //     ASSERT_FALSE(function_type->is_mutable);
        //     ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location,
        //                                       "(arg: * s32) -> void");

        //     ASSERT_EQUAL(function_type->function.parameters_count, 1);

        //     {
        //         const Ast_Function_Parameter* parameter = &function_type->function.parameters[0];
        //         ASSERT_STRINGS_ARE_EQUAL(parameter->name.token.lexeme, "arg");
        //         ASSERT_ENUM_VALUES_ARE_EQUAL(parameter->type->kind, AST_TYPE_POINTER);
        //         ASSERT_FALSE(parameter->type->is_mutable);
        //         ASSERT_LOCATION_STRINGS_ARE_EQUAL(&parameter->type->location, "* s32");
        //         ASSERT_ENUM_VALUES_ARE_EQUAL(parameter->type->pointer.pointed_to->kind, AST_TYPE_NAME);
        //         ASSERT_FALSE(parameter->type->pointer.pointed_to->is_mutable);
        //         ASSERT_STRINGS_ARE_EQUAL(parameter->type->pointer.pointed_to->named_type.token.lexeme, "s32");
        //         ASSERT_LOCATION_STRINGS_ARE_EQUAL(&parameter->type->pointer.pointed_to->location,
        //                                           "s32");
        //     }

        //     const Ast_Type* return_type = function_type->function.return_type;
        //     ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
        //     ASSERT_FALSE(return_type->is_mutable);
        //     ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
        //     ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "void");

        //     ASSERT_EQUAL(function_definition->body.statements_count, 1);

        //     const Ast_Statement* statement = &function_definition->body.statements[0];
        //     ASSERT_EQUAL(statement->start_location.line, 1);
        //     ASSERT_EQUAL(statement->start_location.column, 4);

        //     ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_VARIABLE_DEFINITION);

        //     const Ast_Variable_Definition* definition = &statement->variable_definition;
        //     ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "var");
        //     ASSERT_ENUM_VALUES_ARE_EQUAL(definition->type->kind, AST_TYPE_OMITTED);
        //     ASSERT_FALSE(definition->type->is_mutable);
        //     ASSERT_LOCATION_STRINGS_ARE_EQUAL(&definition->type->location, ":");
        //     ASSERT_TRUE(definition->has_initial_value);
        //     ASSERT_ENUM_VALUES_ARE_EQUAL(definition->initial_value.kind, AST_EXPRESSION_MULTIPLY);
        //     ASSERT_LOCATION_STRINGS_ARE_EQUAL(&definition->initial_value.location, "arg* * 2");

        //     {
        //         const Ast_Binary_Expression* binary_expression = &definition->initial_value.binary_expression;

        //         ASSERT_STRINGS_ARE_EQUAL(binary_expression->operator.lexeme, "*");

        //         const Ast_Expression* lhs = binary_expression->lhs;
        //         ASSERT_ENUM_VALUES_ARE_EQUAL(lhs->kind, AST_EXPRESSION_DEREFERENCE);
        //         ASSERT_STRINGS_ARE_EQUAL(lhs->unary_expression.operator.lexeme, "*");
        //         ASSERT_LOCATION_STRINGS_ARE_EQUAL(&lhs->location, "arg*");

        //         ASSERT_ENUM_VALUES_ARE_EQUAL(lhs->unary_expression.operand->kind, AST_EXPRESSION_IDENTIFIER);
        //         ASSERT_LOCATION_STRINGS_ARE_EQUAL(&lhs->unary_expression.operand->location, "arg");

        //         ASSERT_STRINGS_ARE_EQUAL(lhs->unary_expression.operand->identifier.token.lexeme, "arg");
        //         ASSERT_LOCATION_STRINGS_ARE_EQUAL(&lhs->unary_expression.operand->identifier.token.location, "arg");

        //         const Ast_Expression* rhs = binary_expression->rhs;
        //         ASSERT_ENUM_VALUES_ARE_EQUAL(rhs->kind, AST_EXPRESSION_NUMBER);
        //         ASSERT_LOCATION_STRINGS_ARE_EQUAL(&rhs->location, "2");
        //         ASSERT_FALSE(rhs->number.is_a_floating_point_number);

        //         ASSERT_STRINGS_ARE_EQUAL(rhs->number.token.lexeme, "2");
        //         ASSERT_LOCATION_STRINGS_ARE_EQUAL(&rhs->number.token.location, "2");
        //     }

        //     destroy_compilation_context(&context);
        // }
    }
}

internal void
test_operator_precedence(Test_Context* test_context)
{
    {
        CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: () -> void = {\n"
                                                 "    var := 1 + 2 * 3;\n"
                                                 "}");

        parse_ast(&context);
        ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

        ASSERT_EQUAL(context.ast.function_definitions_count, 1);
        ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

        const Ast_Function_Definition* function_definition = &context.ast.function_definitions[0];
        ASSERT_STRINGS_ARE_EQUAL(function_definition->name.token.lexeme, "foo");

        const Ast_Type* function_type = function_definition->type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
        ASSERT_FALSE(function_type->is_mutable);
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location,
                                          "() -> void");

        ASSERT_EQUAL(function_type->function.parameters_count, 0);

        const Ast_Type* return_type = function_type->function.return_type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
        ASSERT_FALSE(return_type->is_mutable);
        ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "void");

        ASSERT_EQUAL(function_definition->body.statements_count, 1);

        const Ast_Statement* statement = &function_definition->body.statements[0];
        ASSERT_EQUAL(statement->start_location.line, 1);
        ASSERT_EQUAL(statement->start_location.column, 4);

        ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_VARIABLE_DEFINITION);

        const Ast_Variable_Definition* definition = &statement->variable_definition;
        ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "var");
        ASSERT_ENUM_VALUES_ARE_EQUAL(definition->type->kind, AST_TYPE_OMITTED);
        ASSERT_FALSE(definition->type->is_mutable);
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&definition->type->location, ":");
        ASSERT_TRUE(definition->has_initial_value);
        ASSERT_ENUM_VALUES_ARE_EQUAL(definition->initial_value.kind, AST_EXPRESSION_ADD);
        ASSERT_STRINGS_ARE_EQUAL(definition->initial_value.binary_expression.operator.lexeme, "+");

        {
            const Ast_Expression* lhs = definition->initial_value.binary_expression.lhs;
            ASSERT_ENUM_VALUES_ARE_EQUAL(lhs->kind, AST_EXPRESSION_NUMBER);
            ASSERT_STRINGS_ARE_EQUAL(lhs->number.token.lexeme, "1");
            ASSERT_FALSE(lhs->number.is_a_floating_point_number);
        }

        {
            const Ast_Expression* rhs = definition->initial_value.binary_expression.rhs;
            ASSERT_ENUM_VALUES_ARE_EQUAL(rhs->kind, AST_EXPRESSION_MULTIPLY);
            ASSERT_STRINGS_ARE_EQUAL(rhs->binary_expression.operator.lexeme, "*");

            ASSERT_ENUM_VALUES_ARE_EQUAL(rhs->binary_expression.lhs->kind, AST_EXPRESSION_NUMBER);
            ASSERT_STRINGS_ARE_EQUAL(rhs->binary_expression.lhs->number.token.lexeme, "2");
            ASSERT_FALSE(rhs->binary_expression.lhs->number.is_a_floating_point_number);

            ASSERT_ENUM_VALUES_ARE_EQUAL(rhs->binary_expression.rhs->kind, AST_EXPRESSION_NUMBER);
            ASSERT_STRINGS_ARE_EQUAL(rhs->binary_expression.rhs->number.token.lexeme, "3");
            ASSERT_FALSE(rhs->binary_expression.rhs->number.is_a_floating_point_number);
        }

        destroy_compilation_context(&context);
    }

    {
        CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: () -> void = {\n"
                                                 "    var := (1 + 2) * 3;\n"
                                                 "}");

        parse_ast(&context);
        ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

        ASSERT_EQUAL(context.ast.function_definitions_count, 1);
        ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

        const Ast_Function_Definition* function_definition = &context.ast.function_definitions[0];
        ASSERT_STRINGS_ARE_EQUAL(function_definition->name.token.lexeme, "foo");

        const Ast_Type* function_type = function_definition->type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
        ASSERT_FALSE(function_type->is_mutable);
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location,
                                          "() -> void");

        ASSERT_EQUAL(function_type->function.parameters_count, 0);

        const Ast_Type* return_type = function_type->function.return_type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
        ASSERT_FALSE(return_type->is_mutable);
        ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "void");

        ASSERT_EQUAL(function_definition->body.statements_count, 1);

        const Ast_Statement* statement = &function_definition->body.statements[0];
        ASSERT_EQUAL(statement->start_location.line, 1);
        ASSERT_EQUAL(statement->start_location.column, 4);

        ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_VARIABLE_DEFINITION);

        const Ast_Variable_Definition* definition = &statement->variable_definition;
        ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "var");
        ASSERT_ENUM_VALUES_ARE_EQUAL(definition->type->kind, AST_TYPE_OMITTED);
        ASSERT_FALSE(definition->type->is_mutable);
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&definition->type->location, ":");
        ASSERT_TRUE(definition->has_initial_value);

        ASSERT_ENUM_VALUES_ARE_EQUAL(definition->initial_value.kind, AST_EXPRESSION_MULTIPLY);
        ASSERT_STRINGS_ARE_EQUAL(definition->initial_value.binary_expression.operator.lexeme, "*");

        {
            const Ast_Expression* lhs = definition->initial_value.binary_expression.lhs;
            ASSERT_ENUM_VALUES_ARE_EQUAL(lhs->kind, AST_EXPRESSION_ADD);
            ASSERT_STRINGS_ARE_EQUAL(lhs->binary_expression.operator.lexeme, "+");

            ASSERT_ENUM_VALUES_ARE_EQUAL(lhs->binary_expression.lhs->kind, AST_EXPRESSION_NUMBER);
            ASSERT_STRINGS_ARE_EQUAL(lhs->binary_expression.lhs->number.token.lexeme, "1");
            ASSERT_FALSE(lhs->binary_expression.lhs->number.is_a_floating_point_number);

            ASSERT_ENUM_VALUES_ARE_EQUAL(lhs->binary_expression.rhs->kind, AST_EXPRESSION_NUMBER);
            ASSERT_STRINGS_ARE_EQUAL(lhs->binary_expression.rhs->number.token.lexeme, "2");
            ASSERT_FALSE(lhs->binary_expression.rhs->number.is_a_floating_point_number);
        }

        {
            const Ast_Expression* rhs = definition->initial_value.binary_expression.rhs;
            ASSERT_ENUM_VALUES_ARE_EQUAL(rhs->kind, AST_EXPRESSION_NUMBER);
            ASSERT_STRINGS_ARE_EQUAL(rhs->number.token.lexeme, "3");
            ASSERT_FALSE(rhs->number.is_a_floating_point_number);
        }

        destroy_compilation_context(&context);
    }

    {
        CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: () -> void = {\n"
                                                 "    var := 3 + bar();\n"
                                                 "}");

        parse_ast(&context);
        ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

        ASSERT_EQUAL(context.ast.function_definitions_count, 1);
        ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

        const Ast_Function_Definition* function_definition = &context.ast.function_definitions[0];
        ASSERT_STRINGS_ARE_EQUAL(function_definition->name.token.lexeme, "foo");

        const Ast_Type* function_type = function_definition->type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
        ASSERT_FALSE(function_type->is_mutable);
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location,
                                          "() -> void");

        ASSERT_EQUAL(function_type->function.parameters_count, 0);

        const Ast_Type* return_type = function_type->function.return_type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
        ASSERT_FALSE(return_type->is_mutable);
        ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "void");

        ASSERT_EQUAL(function_definition->body.statements_count, 1);

        const Ast_Statement* statement = &function_definition->body.statements[0];
        ASSERT_EQUAL(statement->start_location.line, 1);
        ASSERT_EQUAL(statement->start_location.column, 4);

        ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_VARIABLE_DEFINITION);

        const Ast_Variable_Definition* definition = &statement->variable_definition;
        ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "var");
        ASSERT_ENUM_VALUES_ARE_EQUAL(definition->type->kind, AST_TYPE_OMITTED);
        ASSERT_FALSE(definition->type->is_mutable);
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&definition->type->location, ":");
        ASSERT_TRUE(definition->has_initial_value);
        ASSERT_ENUM_VALUES_ARE_EQUAL(definition->initial_value.kind, AST_EXPRESSION_ADD);
        ASSERT_STRINGS_ARE_EQUAL(definition->initial_value.binary_expression.operator.lexeme, "+");

        {
            const Ast_Expression* lhs = definition->initial_value.binary_expression.lhs;
            ASSERT_ENUM_VALUES_ARE_EQUAL(lhs->kind, AST_EXPRESSION_NUMBER);
            ASSERT_STRINGS_ARE_EQUAL(lhs->number.token.lexeme, "3");
            ASSERT_FALSE(lhs->number.is_a_floating_point_number);
        }

        {
            const Ast_Expression* rhs = definition->initial_value.binary_expression.rhs;
            ASSERT_ENUM_VALUES_ARE_EQUAL(rhs->kind, AST_EXPRESSION_CALL);

            const Ast_Call* call = &rhs->call;
            const Ast_Expression* called_expression = call->called_expression;
            ASSERT_ENUM_VALUES_ARE_EQUAL(called_expression->kind, AST_EXPRESSION_IDENTIFIER);
            ASSERT_STRINGS_ARE_EQUAL(called_expression->identifier.token.lexeme, "bar");
            ASSERT_EQUAL(call->arguments_count, 0);
        }

        destroy_compilation_context(&context);
    }
}

internal void
test_assignments(Test_Context* test_context)
{
    {
        CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: () -> void = {\n"
                                                 "    var := 1;\n"
                                                 "    var = 2;\n"
                                                 "}");

        parse_ast(&context);
        ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

        ASSERT_EQUAL(context.ast.function_definitions_count, 1);
        ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

        const Ast_Function_Definition* function_definition = &context.ast.function_definitions[0];
        ASSERT_STRINGS_ARE_EQUAL(function_definition->name.token.lexeme, "foo");

        const Ast_Type* function_type = function_definition->type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
        ASSERT_FALSE(function_type->is_mutable);
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location,
                                          "() -> void");

        ASSERT_EQUAL(function_type->function.parameters_count, 0);

        const Ast_Type* return_type = function_type->function.return_type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
        ASSERT_FALSE(return_type->is_mutable);
        ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "void");

        ASSERT_EQUAL(function_definition->body.statements_count, 2);

        {
            const Ast_Statement* statement = &function_definition->body.statements[0];
            ASSERT_EQUAL(statement->start_location.line, 1);
            ASSERT_EQUAL(statement->start_location.column, 4);

            ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_VARIABLE_DEFINITION);

            const Ast_Variable_Definition* definition = &statement->variable_definition;
            ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "var");
            ASSERT_ENUM_VALUES_ARE_EQUAL(definition->type->kind, AST_TYPE_OMITTED);
            ASSERT_FALSE(definition->type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&definition->type->location, ":");
            ASSERT_TRUE(definition->has_initial_value);
            ASSERT_ENUM_VALUES_ARE_EQUAL(definition->initial_value.kind, AST_EXPRESSION_NUMBER);
            ASSERT_STRINGS_ARE_EQUAL(definition->initial_value.number.token.lexeme, "1");
            ASSERT_FALSE(definition->initial_value.number.is_a_floating_point_number);
        }

        {
            const Ast_Statement* statement = &function_definition->body.statements[1];
            ASSERT_EQUAL(statement->start_location.line, 2);
            ASSERT_EQUAL(statement->start_location.column, 4);

            ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_ASSIGNMENT);

            const Ast_Assignment* assignment = &statement->assignment;

            ASSERT_ENUM_VALUES_ARE_EQUAL(assignment->lhs.kind, AST_EXPRESSION_IDENTIFIER);
            ASSERT_STRINGS_ARE_EQUAL(assignment->lhs.identifier.token.lexeme, "var");

            ASSERT_ENUM_VALUES_ARE_EQUAL(assignment->rhs.kind, AST_EXPRESSION_NUMBER);
            ASSERT_STRINGS_ARE_EQUAL(assignment->rhs.number.token.lexeme, "2");
            ASSERT_FALSE(assignment->rhs.number.is_a_floating_point_number);
        }

        destroy_compilation_context(&context);
    }

    {
        CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: () -> void = {\n"
                                                 "    var := 1;\n"
                                                 "    var = var + 1;\n"
                                                 "}");

        parse_ast(&context);
        ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

        ASSERT_EQUAL(context.ast.function_definitions_count, 1);
        ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

        const Ast_Function_Definition* function_definition = &context.ast.function_definitions[0];
        ASSERT_STRINGS_ARE_EQUAL(function_definition->name.token.lexeme, "foo");

        const Ast_Type* function_type = function_definition->type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
        ASSERT_FALSE(function_type->is_mutable);
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location,
                                          "() -> void");

        ASSERT_EQUAL(function_type->function.parameters_count, 0);

        const Ast_Type* return_type = function_type->function.return_type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
        ASSERT_FALSE(return_type->is_mutable);
        ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "void");

        ASSERT_EQUAL(function_definition->body.statements_count, 2);

        {
            const Ast_Statement* statement = &function_definition->body.statements[0];
            ASSERT_EQUAL(statement->start_location.line, 1);
            ASSERT_EQUAL(statement->start_location.column, 4);

            ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_VARIABLE_DEFINITION);

            const Ast_Variable_Definition* definition = &statement->variable_definition;
            ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "var");
            ASSERT_ENUM_VALUES_ARE_EQUAL(definition->type->kind, AST_TYPE_OMITTED);
            ASSERT_FALSE(definition->type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&definition->type->location, ":");
            ASSERT_TRUE(definition->has_initial_value);
            ASSERT_ENUM_VALUES_ARE_EQUAL(definition->initial_value.kind, AST_EXPRESSION_NUMBER);
            ASSERT_STRINGS_ARE_EQUAL(definition->initial_value.number.token.lexeme, "1");
            ASSERT_FALSE(definition->initial_value.number.is_a_floating_point_number);
        }

        {
            const Ast_Statement* statement = &function_definition->body.statements[1];
            ASSERT_EQUAL(statement->start_location.line, 2);
            ASSERT_EQUAL(statement->start_location.column, 4);

            ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_ASSIGNMENT);

            const Ast_Assignment* assignment = &statement->assignment;

            ASSERT_ENUM_VALUES_ARE_EQUAL(assignment->lhs.kind, AST_EXPRESSION_IDENTIFIER);
            ASSERT_STRINGS_ARE_EQUAL(assignment->lhs.identifier.token.lexeme, "var");

            ASSERT_ENUM_VALUES_ARE_EQUAL(assignment->rhs.kind, AST_EXPRESSION_ADD);
            ASSERT_STRINGS_ARE_EQUAL(assignment->rhs.binary_expression.operator.lexeme, "+");

            {
                const Ast_Expression* lhs = assignment->rhs.binary_expression.lhs;
                ASSERT_ENUM_VALUES_ARE_EQUAL(lhs->kind, AST_EXPRESSION_IDENTIFIER);
                ASSERT_STRINGS_ARE_EQUAL(lhs->identifier.token.lexeme, "var");
            }

            {
                const Ast_Expression* rhs = assignment->rhs.binary_expression.rhs;
                ASSERT_ENUM_VALUES_ARE_EQUAL(rhs->kind, AST_EXPRESSION_NUMBER);
                ASSERT_STRINGS_ARE_EQUAL(rhs->number.token.lexeme, "1");
                ASSERT_FALSE(rhs->number.is_a_floating_point_number);
            }
        }

        destroy_compilation_context(&context);
    }

    {
        CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: (parameter: * mutable s32) -> void = {\n"
                                                 "    parameter* = 10;\n"
                                                 "}");

        parse_ast(&context);
        ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

        ASSERT_EQUAL(context.ast.function_definitions_count, 1);
        ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

        const Ast_Function_Definition* function_definition = &context.ast.function_definitions[0];
        ASSERT_STRINGS_ARE_EQUAL(function_definition->name.token.lexeme, "foo");

        const Ast_Type* function_type = function_definition->type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
        ASSERT_FALSE(function_type->is_mutable);
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location,
                                          "(parameter: * mutable s32) -> void");

        ASSERT_EQUAL(function_type->function.parameters_count, 1);

        const Ast_Function_Parameter* parameter = &function_type->function.parameters[0];
        ASSERT_STRINGS_ARE_EQUAL(parameter->name.token.lexeme, "parameter");

        const Ast_Type* parameter_type = parameter->type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(parameter_type->kind, AST_TYPE_POINTER);
        ASSERT_FALSE(parameter_type->is_mutable);
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&parameter_type->location,
                                          "* mutable s32");
        ASSERT_ENUM_VALUES_ARE_EQUAL(parameter_type->pointer.pointed_to->kind, AST_TYPE_NAME);
        ASSERT_TRUE(parameter_type->pointer.pointed_to->is_mutable);
        ASSERT_STRINGS_ARE_EQUAL(parameter_type->pointer.pointed_to->named_type.token.lexeme, "s32");
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&parameter_type->pointer.pointed_to->location,
                                          "mutable s32");

        ASSERT_FALSE(parameter->has_default_value);

        const Ast_Type* return_type = function_type->function.return_type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
        ASSERT_FALSE(return_type->is_mutable);
        ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "void");

        ASSERT_EQUAL(function_definition->body.statements_count, 1);

        {
            const Ast_Statement* statement = &function_definition->body.statements[0];
            ASSERT_EQUAL(statement->start_location.line, 1);
            ASSERT_EQUAL(statement->start_location.column, 4);

            ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_ASSIGNMENT);

            const Ast_Assignment* assignment = &statement->assignment;

            {
                ASSERT_ENUM_VALUES_ARE_EQUAL(assignment->lhs.kind, AST_EXPRESSION_DEREFERENCE);
                ASSERT_LOCATION_STRINGS_ARE_EQUAL(&assignment->lhs.location, "parameter*");

                const Ast_Unary_Expression* dereference = &assignment->lhs.unary_expression;
                ASSERT_STRINGS_ARE_EQUAL(dereference->operator.lexeme, "*");

                ASSERT_ENUM_VALUES_ARE_EQUAL(dereference->operand->kind, AST_EXPRESSION_IDENTIFIER);
                ASSERT_LOCATION_STRINGS_ARE_EQUAL(&dereference->operand->location, "parameter");

                ASSERT_STRINGS_ARE_EQUAL(dereference->operand->identifier.token.lexeme, "parameter");
                ASSERT_LOCATION_STRINGS_ARE_EQUAL(&dereference->operand->identifier.token.location, "parameter");
            }

            {
                ASSERT_ENUM_VALUES_ARE_EQUAL(assignment->rhs.kind, AST_EXPRESSION_NUMBER);
                ASSERT_LOCATION_STRINGS_ARE_EQUAL(&assignment->rhs.location, "10");

                const Ast_Number* number = &assignment->rhs.number;
                ASSERT_STRINGS_ARE_EQUAL(number->token.lexeme, "10");
                ASSERT_FALSE(number->is_a_floating_point_number);
            }
        }

        destroy_compilation_context(&context);
    }

    // NOTE(vlad): We will test if LHS of an assignment is actually a lvalue later (during semantic passes).
    //             From the parser's perspective, this is a valid assignment statement.
    {
        CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: () -> void = {\n"
                                                 "    10 = 10;\n"
                                                 "}");

        parse_ast(&context);
        ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

        ASSERT_EQUAL(context.ast.function_definitions_count, 1);
        ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

        const Ast_Function_Definition* function_definition = &context.ast.function_definitions[0];
        ASSERT_STRINGS_ARE_EQUAL(function_definition->name.token.lexeme, "foo");

        const Ast_Type* function_type = function_definition->type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
        ASSERT_FALSE(function_type->is_mutable);
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location,
                                          "() -> void");

        ASSERT_EQUAL(function_type->function.parameters_count, 0);

        const Ast_Type* return_type = function_type->function.return_type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
        ASSERT_FALSE(return_type->is_mutable);
        ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "void");

        ASSERT_EQUAL(function_definition->body.statements_count, 1);

        {
            const Ast_Statement* statement = &function_definition->body.statements[0];
            ASSERT_EQUAL(statement->start_location.line, 1);
            ASSERT_EQUAL(statement->start_location.column, 4);

            ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_ASSIGNMENT);

            const Ast_Assignment* assignment = &statement->assignment;

            {
                ASSERT_ENUM_VALUES_ARE_EQUAL(assignment->lhs.kind, AST_EXPRESSION_NUMBER);
                ASSERT_LOCATION_STRINGS_ARE_EQUAL(&assignment->lhs.location, "10");

                const Ast_Number* number = &assignment->lhs.number;
                ASSERT_STRINGS_ARE_EQUAL(number->token.lexeme, "10");
                ASSERT_FALSE(number->is_a_floating_point_number);
            }

            {
                ASSERT_ENUM_VALUES_ARE_EQUAL(assignment->rhs.kind, AST_EXPRESSION_NUMBER);
                ASSERT_LOCATION_STRINGS_ARE_EQUAL(&assignment->rhs.location, "10");

                const Ast_Number* number = &assignment->rhs.number;
                ASSERT_STRINGS_ARE_EQUAL(number->token.lexeme, "10");
                ASSERT_FALSE(number->is_a_floating_point_number);
            }
        }

        destroy_compilation_context(&context);
    }
}

internal void
test_while_statements(Test_Context* test_context)
{
    {
        CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: () -> void = {\n"
                                                 "    var := 10;\n"
                                                 "    while var != 0\n"
                                                 "    {\n"
                                                 "        var = var - 1;\n"
                                                 "    }"
                                                 "}");

        parse_ast(&context);
        ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

        ASSERT_EQUAL(context.ast.function_definitions_count, 1);
        ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

        const Ast_Function_Definition* function_definition = &context.ast.function_definitions[0];
        ASSERT_STRINGS_ARE_EQUAL(function_definition->name.token.lexeme, "foo");

        const Ast_Type* function_type = function_definition->type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
        ASSERT_FALSE(function_type->is_mutable);
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location,
                                          "() -> void");

        ASSERT_EQUAL(function_type->function.parameters_count, 0);

        const Ast_Type* return_type = function_type->function.return_type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
        ASSERT_FALSE(return_type->is_mutable);
        ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "void");

        ASSERT_EQUAL(function_definition->body.statements_count, 2);

        {
            const Ast_Statement* statement = &function_definition->body.statements[0];
            ASSERT_EQUAL(statement->start_location.line, 1);
            ASSERT_EQUAL(statement->start_location.column, 4);

            ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_VARIABLE_DEFINITION);

            const Ast_Variable_Definition* definition = &statement->variable_definition;
            ASSERT_STRINGS_ARE_EQUAL(definition->name.token.lexeme, "var");
            ASSERT_ENUM_VALUES_ARE_EQUAL(definition->type->kind, AST_TYPE_OMITTED);
            ASSERT_FALSE(definition->type->is_mutable);
            ASSERT_LOCATION_STRINGS_ARE_EQUAL(&definition->type->location, ":");
            ASSERT_TRUE(definition->has_initial_value);
            ASSERT_ENUM_VALUES_ARE_EQUAL(definition->initial_value.kind, AST_EXPRESSION_NUMBER);
            ASSERT_STRINGS_ARE_EQUAL(definition->initial_value.number.token.lexeme, "10");
            ASSERT_FALSE(definition->initial_value.number.is_a_floating_point_number);
        }

        {
            const Ast_Statement* statement = &function_definition->body.statements[1];
            ASSERT_EQUAL(statement->start_location.line, 2);
            ASSERT_EQUAL(statement->start_location.column, 4);

            ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_WHILE);

            const Ast_While_Statement* while_statement = &statement->while_statement;

            const Ast_Expression* condition = &while_statement->condition;
            ASSERT_ENUM_VALUES_ARE_EQUAL(condition->kind, AST_EXPRESSION_NOT_EQUAL);
            ASSERT_STRINGS_ARE_EQUAL(condition->binary_expression.operator.lexeme, "!=");

            ASSERT_ENUM_VALUES_ARE_EQUAL(condition->binary_expression.lhs->kind, AST_EXPRESSION_IDENTIFIER);
            ASSERT_STRINGS_ARE_EQUAL(condition->binary_expression.lhs->identifier.token.lexeme, "var");

            ASSERT_ENUM_VALUES_ARE_EQUAL(condition->binary_expression.rhs->kind, AST_EXPRESSION_NUMBER);
            ASSERT_STRINGS_ARE_EQUAL(condition->binary_expression.rhs->number.token.lexeme, "0");
            ASSERT_FALSE(condition->binary_expression.rhs->number.is_a_floating_point_number);

            ASSERT_EQUAL(while_statement->body.statements_count, 1);

            const Ast_Statement* inner_statement = &while_statement->body.statements[0];
            ASSERT_EQUAL(inner_statement->start_location.line, 4);
            ASSERT_EQUAL(inner_statement->start_location.column, 8);

            ASSERT_ENUM_VALUES_ARE_EQUAL(inner_statement->kind, AST_STATEMENT_ASSIGNMENT);

            const Ast_Assignment* assignment = &inner_statement->assignment;

            ASSERT_ENUM_VALUES_ARE_EQUAL(assignment->lhs.kind, AST_EXPRESSION_IDENTIFIER);
            ASSERT_STRINGS_ARE_EQUAL(assignment->lhs.identifier.token.lexeme, "var");

            ASSERT_ENUM_VALUES_ARE_EQUAL(assignment->rhs.kind, AST_EXPRESSION_SUBTRACT);
            ASSERT_ENUM_VALUES_ARE_EQUAL(assignment->rhs.binary_expression.lhs->kind, AST_EXPRESSION_IDENTIFIER);
            ASSERT_STRINGS_ARE_EQUAL(assignment->rhs.binary_expression.lhs->identifier.token.lexeme, "var");

            ASSERT_ENUM_VALUES_ARE_EQUAL(assignment->rhs.binary_expression.rhs->kind, AST_EXPRESSION_NUMBER);
            ASSERT_STRINGS_ARE_EQUAL(assignment->rhs.binary_expression.rhs->number.token.lexeme, "1");
            ASSERT_FALSE(assignment->rhs.binary_expression.rhs->number.is_a_floating_point_number);
        }

        destroy_compilation_context(&context);
    }

    {
        CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: () -> void = {\n"
                                                 "    while 1 != 2\n"
                                                 "    {\n"
                                                 "        break;\n"
                                                 "    }"
                                                 "}");

        parse_ast(&context);
        ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

        ASSERT_EQUAL(context.ast.function_definitions_count, 1);
        ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

        const Ast_Function_Definition* function_definition = &context.ast.function_definitions[0];
        ASSERT_STRINGS_ARE_EQUAL(function_definition->name.token.lexeme, "foo");

        const Ast_Type* function_type = function_definition->type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
        ASSERT_FALSE(function_type->is_mutable);
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location,
                                          "() -> void");

        ASSERT_EQUAL(function_type->function.parameters_count, 0);

        const Ast_Type* return_type = function_type->function.return_type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
        ASSERT_FALSE(return_type->is_mutable);
        ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "void");

        ASSERT_EQUAL(function_definition->body.statements_count, 1);

        {
            const Ast_Statement* statement = &function_definition->body.statements[0];
            ASSERT_EQUAL(statement->start_location.line, 1);
            ASSERT_EQUAL(statement->start_location.column, 4);

            ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_WHILE);

            const Ast_While_Statement* while_statement = &statement->while_statement;

            const Ast_Expression* condition = &while_statement->condition;
            ASSERT_ENUM_VALUES_ARE_EQUAL(condition->kind, AST_EXPRESSION_NOT_EQUAL);
            ASSERT_STRINGS_ARE_EQUAL(condition->binary_expression.operator.lexeme, "!=");

            ASSERT_ENUM_VALUES_ARE_EQUAL(condition->binary_expression.lhs->kind, AST_EXPRESSION_NUMBER);
            ASSERT_STRINGS_ARE_EQUAL(condition->binary_expression.lhs->number.token.lexeme, "1");
            ASSERT_FALSE(condition->binary_expression.lhs->number.is_a_floating_point_number);

            ASSERT_ENUM_VALUES_ARE_EQUAL(condition->binary_expression.rhs->kind, AST_EXPRESSION_NUMBER);
            ASSERT_STRINGS_ARE_EQUAL(condition->binary_expression.rhs->number.token.lexeme, "2");
            ASSERT_FALSE(condition->binary_expression.rhs->number.is_a_floating_point_number);

            ASSERT_EQUAL(while_statement->body.statements_count, 1);

            const Ast_Statement* inner_statement = &while_statement->body.statements[0];
            ASSERT_EQUAL(inner_statement->start_location.line, 3);
            ASSERT_EQUAL(inner_statement->start_location.column, 8);

            ASSERT_ENUM_VALUES_ARE_EQUAL(inner_statement->kind, AST_STATEMENT_BREAK);
            ASSERT_STRINGS_ARE_EQUAL(inner_statement->jump.token.lexeme, "break");
            ASSERT_POINTERS_ARE_EQUAL(inner_statement->jump.destination, NULL);
        }

        destroy_compilation_context(&context);
    }

    {
        CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: () -> void = {\n"
                                                 "    while 1 != 2\n"
                                                 "    {\n"
                                                 "        continue;\n"
                                                 "    }"
                                                 "}");

        parse_ast(&context);
        ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

        ASSERT_EQUAL(context.ast.function_definitions_count, 1);
        ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

        const Ast_Function_Definition* function_definition = &context.ast.function_definitions[0];
        ASSERT_STRINGS_ARE_EQUAL(function_definition->name.token.lexeme, "foo");

        const Ast_Type* function_type = function_definition->type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
        ASSERT_FALSE(function_type->is_mutable);
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location,
                                          "() -> void");

        ASSERT_EQUAL(function_type->function.parameters_count, 0);

        const Ast_Type* return_type = function_type->function.return_type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
        ASSERT_FALSE(return_type->is_mutable);
        ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "void");

        ASSERT_EQUAL(function_definition->body.statements_count, 1);

        {
            const Ast_Statement* statement = &function_definition->body.statements[0];
            ASSERT_EQUAL(statement->start_location.line, 1);
            ASSERT_EQUAL(statement->start_location.column, 4);

            ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_WHILE);

            const Ast_While_Statement* while_statement = &statement->while_statement;

            const Ast_Expression* condition = &while_statement->condition;
            ASSERT_ENUM_VALUES_ARE_EQUAL(condition->kind, AST_EXPRESSION_NOT_EQUAL);
            ASSERT_STRINGS_ARE_EQUAL(condition->binary_expression.operator.lexeme, "!=");

            ASSERT_ENUM_VALUES_ARE_EQUAL(condition->binary_expression.lhs->kind, AST_EXPRESSION_NUMBER);
            ASSERT_STRINGS_ARE_EQUAL(condition->binary_expression.lhs->number.token.lexeme, "1");
            ASSERT_FALSE(condition->binary_expression.lhs->number.is_a_floating_point_number);

            ASSERT_ENUM_VALUES_ARE_EQUAL(condition->binary_expression.rhs->kind, AST_EXPRESSION_NUMBER);
            ASSERT_STRINGS_ARE_EQUAL(condition->binary_expression.rhs->number.token.lexeme, "2");
            ASSERT_FALSE(condition->binary_expression.rhs->number.is_a_floating_point_number);

            ASSERT_EQUAL(while_statement->body.statements_count, 1);

            const Ast_Statement* inner_statement = &while_statement->body.statements[0];
            ASSERT_EQUAL(inner_statement->start_location.line, 3);
            ASSERT_EQUAL(inner_statement->start_location.column, 8);

            ASSERT_ENUM_VALUES_ARE_EQUAL(inner_statement->kind, AST_STATEMENT_CONTINUE);
            ASSERT_STRINGS_ARE_EQUAL(inner_statement->jump.token.lexeme, "continue");
            ASSERT_POINTERS_ARE_EQUAL(inner_statement->jump.destination, NULL);
        }

        destroy_compilation_context(&context);
    }

    {
        CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: () -> void = {\n"
                                                 "    while 1 != 2\n"
                                                 "    {\n"
                                                 "        break;\n"
                                                 "        break;\n"
                                                 "        break;\n"
                                                 "        break;\n"
                                                 "    }"
                                                 "}");

        parse_ast(&context);
        ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

        ASSERT_EQUAL(context.ast.function_definitions_count, 1);
        ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

        const Ast_Function_Definition* function_definition = &context.ast.function_definitions[0];
        ASSERT_STRINGS_ARE_EQUAL(function_definition->name.token.lexeme, "foo");

        const Ast_Type* function_type = function_definition->type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
        ASSERT_FALSE(function_type->is_mutable);
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location,
                                          "() -> void");

        ASSERT_EQUAL(function_type->function.parameters_count, 0);

        const Ast_Type* return_type = function_type->function.return_type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
        ASSERT_FALSE(return_type->is_mutable);
        ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "void");

        ASSERT_EQUAL(function_definition->body.statements_count, 1);

        {
            const Ast_Statement* statement = &function_definition->body.statements[0];
            ASSERT_EQUAL(statement->start_location.line, 1);
            ASSERT_EQUAL(statement->start_location.column, 4);

            ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_WHILE);

            const Ast_While_Statement* while_statement = &statement->while_statement;

            const Ast_Expression* condition = &while_statement->condition;
            ASSERT_ENUM_VALUES_ARE_EQUAL(condition->kind, AST_EXPRESSION_NOT_EQUAL);
            ASSERT_STRINGS_ARE_EQUAL(condition->binary_expression.operator.lexeme, "!=");

            ASSERT_ENUM_VALUES_ARE_EQUAL(condition->binary_expression.lhs->kind, AST_EXPRESSION_NUMBER);
            ASSERT_STRINGS_ARE_EQUAL(condition->binary_expression.lhs->number.token.lexeme, "1");
            ASSERT_FALSE(condition->binary_expression.lhs->number.is_a_floating_point_number);

            ASSERT_ENUM_VALUES_ARE_EQUAL(condition->binary_expression.rhs->kind, AST_EXPRESSION_NUMBER);
            ASSERT_STRINGS_ARE_EQUAL(condition->binary_expression.rhs->number.token.lexeme, "2");
            ASSERT_FALSE(condition->binary_expression.rhs->number.is_a_floating_point_number);

            ASSERT_EQUAL(while_statement->body.statements_count, 4);

            {
                const Ast_Statement* inner_statement = &while_statement->body.statements[0];
                ASSERT_EQUAL(inner_statement->start_location.line, 3);
                ASSERT_EQUAL(inner_statement->start_location.column, 8);

                ASSERT_ENUM_VALUES_ARE_EQUAL(inner_statement->kind, AST_STATEMENT_BREAK);
                ASSERT_STRINGS_ARE_EQUAL(inner_statement->jump.token.lexeme, "break");
                ASSERT_POINTERS_ARE_EQUAL(inner_statement->jump.destination, NULL);
            }

            {
                const Ast_Statement* inner_statement = &while_statement->body.statements[1];
                ASSERT_EQUAL(inner_statement->start_location.line, 4);
                ASSERT_EQUAL(inner_statement->start_location.column, 8);

                ASSERT_ENUM_VALUES_ARE_EQUAL(inner_statement->kind, AST_STATEMENT_BREAK);
                ASSERT_STRINGS_ARE_EQUAL(inner_statement->jump.token.lexeme, "break");
                ASSERT_POINTERS_ARE_EQUAL(inner_statement->jump.destination, NULL);
            }

            {
                const Ast_Statement* inner_statement = &while_statement->body.statements[2];
                ASSERT_EQUAL(inner_statement->start_location.line, 5);
                ASSERT_EQUAL(inner_statement->start_location.column, 8);

                ASSERT_ENUM_VALUES_ARE_EQUAL(inner_statement->kind, AST_STATEMENT_BREAK);
                ASSERT_STRINGS_ARE_EQUAL(inner_statement->jump.token.lexeme, "break");
                ASSERT_POINTERS_ARE_EQUAL(inner_statement->jump.destination, NULL);
            }

            {
                const Ast_Statement* inner_statement = &while_statement->body.statements[3];
                ASSERT_EQUAL(inner_statement->start_location.line, 6);
                ASSERT_EQUAL(inner_statement->start_location.column, 8);

                ASSERT_ENUM_VALUES_ARE_EQUAL(inner_statement->kind, AST_STATEMENT_BREAK);
                ASSERT_STRINGS_ARE_EQUAL(inner_statement->jump.token.lexeme, "break");
                ASSERT_POINTERS_ARE_EQUAL(inner_statement->jump.destination, NULL);
            }
        }

        destroy_compilation_context(&context);
    }
    {

        CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: () -> s32 = {\n"
                                                 "    while 1 != 2\n"
                                                 "    {\n"
                                                 "        break;\n"
                                                 "        break;\n"
                                                 "        break;\n"
                                                 "        break;\n"
                                                 "    }\n"
                                                 "    return 10;\n"
                                                 "}");

        parse_ast(&context);
        ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

        ASSERT_EQUAL(context.ast.function_definitions_count, 1);
        ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

        const Ast_Function_Definition* function_definition = &context.ast.function_definitions[0];
        ASSERT_STRINGS_ARE_EQUAL(function_definition->name.token.lexeme, "foo");

        const Ast_Type* function_type = function_definition->type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
        ASSERT_FALSE(function_type->is_mutable);
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location, "() -> s32");

        ASSERT_EQUAL(function_type->function.parameters_count, 0);

        const Ast_Type* return_type = function_type->function.return_type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
        ASSERT_FALSE(return_type->is_mutable);
        ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "s32");
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "s32");

        ASSERT_EQUAL(function_definition->body.statements_count, 2);

        {
            const Ast_Statement* statement = &function_definition->body.statements[0];
            ASSERT_EQUAL(statement->start_location.line, 1);
            ASSERT_EQUAL(statement->start_location.column, 4);

            ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_WHILE);

            const Ast_While_Statement* while_statement = &statement->while_statement;

            const Ast_Expression* condition = &while_statement->condition;
            ASSERT_ENUM_VALUES_ARE_EQUAL(condition->kind, AST_EXPRESSION_NOT_EQUAL);
            ASSERT_STRINGS_ARE_EQUAL(condition->binary_expression.operator.lexeme, "!=");

            ASSERT_ENUM_VALUES_ARE_EQUAL(condition->binary_expression.lhs->kind, AST_EXPRESSION_NUMBER);
            ASSERT_STRINGS_ARE_EQUAL(condition->binary_expression.lhs->number.token.lexeme, "1");
            ASSERT_FALSE(condition->binary_expression.lhs->number.is_a_floating_point_number);

            ASSERT_ENUM_VALUES_ARE_EQUAL(condition->binary_expression.rhs->kind, AST_EXPRESSION_NUMBER);
            ASSERT_STRINGS_ARE_EQUAL(condition->binary_expression.rhs->number.token.lexeme, "2");
            ASSERT_FALSE(condition->binary_expression.rhs->number.is_a_floating_point_number);

            ASSERT_EQUAL(while_statement->body.statements_count, 4);

            {
                const Ast_Statement* inner_statement = &while_statement->body.statements[0];
                ASSERT_EQUAL(inner_statement->start_location.line, 3);
                ASSERT_EQUAL(inner_statement->start_location.column, 8);

                ASSERT_ENUM_VALUES_ARE_EQUAL(inner_statement->kind, AST_STATEMENT_BREAK);
                ASSERT_STRINGS_ARE_EQUAL(inner_statement->jump.token.lexeme, "break");
                ASSERT_POINTERS_ARE_EQUAL(inner_statement->jump.destination, NULL);
            }

            {
                const Ast_Statement* inner_statement = &while_statement->body.statements[1];
                ASSERT_EQUAL(inner_statement->start_location.line, 4);
                ASSERT_EQUAL(inner_statement->start_location.column, 8);

                ASSERT_ENUM_VALUES_ARE_EQUAL(inner_statement->kind, AST_STATEMENT_BREAK);
                ASSERT_STRINGS_ARE_EQUAL(inner_statement->jump.token.lexeme, "break");
                ASSERT_POINTERS_ARE_EQUAL(inner_statement->jump.destination, NULL);
            }

            {
                const Ast_Statement* inner_statement = &while_statement->body.statements[2];
                ASSERT_EQUAL(inner_statement->start_location.line, 5);
                ASSERT_EQUAL(inner_statement->start_location.column, 8);

                ASSERT_ENUM_VALUES_ARE_EQUAL(inner_statement->kind, AST_STATEMENT_BREAK);
                ASSERT_STRINGS_ARE_EQUAL(inner_statement->jump.token.lexeme, "break");
                ASSERT_POINTERS_ARE_EQUAL(inner_statement->jump.destination, NULL);
            }

            {
                const Ast_Statement* inner_statement = &while_statement->body.statements[3];
                ASSERT_EQUAL(inner_statement->start_location.line, 6);
                ASSERT_EQUAL(inner_statement->start_location.column, 8);

                ASSERT_ENUM_VALUES_ARE_EQUAL(inner_statement->kind, AST_STATEMENT_BREAK);
                ASSERT_STRINGS_ARE_EQUAL(inner_statement->jump.token.lexeme, "break");
                ASSERT_POINTERS_ARE_EQUAL(inner_statement->jump.destination, NULL);
            }
        }

        {
            const Ast_Statement* statement = &function_definition->body.statements[1];
            ASSERT_EQUAL(statement->start_location.line, 8);
            ASSERT_EQUAL(statement->start_location.column, 4);

            ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_RETURN);
            ASSERT_FALSE(statement->return_statement.is_empty);
            ASSERT_ENUM_VALUES_ARE_EQUAL(statement->return_statement.expression.kind, AST_EXPRESSION_NUMBER);
            ASSERT_STRINGS_ARE_EQUAL(statement->return_statement.expression.number.token.lexeme, "10");
            ASSERT_FALSE(statement->return_statement.expression.number.is_a_floating_point_number);
        }

        destroy_compilation_context(&context);
    }
}

internal void
test_call_statements(Test_Context* test_context)
{
    {
        CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: () -> void = {\n"
                                                 "    bar(10);\n"
                                                 "}");

        parse_ast(&context);
        ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

        ASSERT_EQUAL(context.ast.function_definitions_count, 1);
        ASSERT_EQUAL(context.ast.foreign_functions_count, 0);

        const Ast_Function_Definition* function_definition = &context.ast.function_definitions[0];
        ASSERT_STRINGS_ARE_EQUAL(function_definition->name.token.lexeme, "foo");

        const Ast_Type* function_type = function_definition->type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
        ASSERT_FALSE(function_type->is_mutable);
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location,
                                          "() -> void");

        ASSERT_EQUAL(function_type->function.parameters_count, 0);

        const Ast_Type* return_type = function_type->function.return_type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
        ASSERT_FALSE(return_type->is_mutable);
        ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "void");

        ASSERT_EQUAL(function_definition->body.statements_count, 1);

        {
            const Ast_Statement* statement = &function_definition->body.statements[0];
            ASSERT_EQUAL(statement->start_location.line, 1);
            ASSERT_EQUAL(statement->start_location.column, 4);

            ASSERT_ENUM_VALUES_ARE_EQUAL(statement->kind, AST_STATEMENT_CALL);

            const Ast_Call_Statement* call_statement = &statement->call_statement;
            const Ast_Expression* call_expression = &call_statement->call_expression;
            ASSERT_ENUM_VALUES_ARE_EQUAL(call_expression->kind, AST_EXPRESSION_CALL);
            const Ast_Call* call = &call_expression->call;

            const Ast_Expression* called_expression = call->called_expression;
            ASSERT_ENUM_VALUES_ARE_EQUAL(called_expression->kind, AST_EXPRESSION_IDENTIFIER);
            ASSERT_STRINGS_ARE_EQUAL(called_expression->identifier.token.lexeme, "bar");
            ASSERT_EQUAL(call->arguments_count, 1);

            {
                const Ast_Expression* argument = call->arguments[0];
                ASSERT_ENUM_VALUES_ARE_EQUAL(argument->kind, AST_EXPRESSION_NUMBER);
                ASSERT_STRINGS_ARE_EQUAL(argument->number.token.lexeme, "10");
                ASSERT_FALSE(argument->number.is_a_floating_point_number);
            }
        }

        destroy_compilation_context(&context);
    }
}

internal void
test_foreign_function_interface(Test_Context* test_context)
{
    {
        CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: () -> void = #foreign \"lib\";");

        parse_ast(&context);
        ASSERT_THAT_THERE_ARE_NO_DIAGNOSTIC_MESSAGES();

        ASSERT_EQUAL(context.ast.function_definitions_count, 0);
        ASSERT_EQUAL(context.ast.foreign_functions_count, 1);

        const Ast_Foreign_Function* foreign_function = &context.ast.foreign_functions[0];
        ASSERT_STRINGS_ARE_EQUAL(foreign_function->name.token.lexeme, "foo");

        const Ast_Type* function_type = foreign_function->type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(function_type->kind, AST_TYPE_FUNCTION);
        ASSERT_FALSE(function_type->is_mutable);
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&function_type->location,
                                          "() -> void");

        ASSERT_EQUAL(function_type->function.parameters_count, 0);

        const Ast_Type* return_type = function_type->function.return_type;
        ASSERT_ENUM_VALUES_ARE_EQUAL(return_type->kind, AST_TYPE_NAME);
        ASSERT_FALSE(return_type->is_mutable);
        ASSERT_STRINGS_ARE_EQUAL(return_type->named_type.token.lexeme, "void");
        ASSERT_LOCATION_STRINGS_ARE_EQUAL(&return_type->location, "void");

        ASSERT_STRINGS_ARE_EQUAL(foreign_function->library_name.value, "lib");
        ASSERT_STRINGS_ARE_EQUAL(foreign_function->library_name.token.lexeme, "\"lib\"");

        destroy_compilation_context(&context);
    }
}

internal void
test_syntax_errors(Test_Context* test_context)
{
    {
        CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("");

        parse_ast(&context);

        ASSERT_TRUE(has_compilation_errors(&context));

        const String_View dumped_messages = dump_diagnostic_messages(test_context->arena,
                                                                     &context,
                                                                     MAX_MESSAGE_LEVEL);
        const String_View expected_output = string_view("<test-input>:1:1: error: Expected identifier, found end of file\n"
                                                        "  1 | \n"
                                                        "    | ^\n");
        ASSERT_STRINGS_ARE_EQUAL(dumped_messages, expected_output);

        destroy_compilation_context(&context);
    }

    {
        CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo");

        parse_ast(&context);

        ASSERT_TRUE(has_compilation_errors(&context));

        const String_View dumped_messages = dump_diagnostic_messages(test_context->arena,
                                                                     &context,
                                                                     MAX_MESSAGE_LEVEL);
        const String_View expected_output = string_view("<test-input>:1:4: error: Expected ':', found end of file\n"
                                                        "  1 | foo\n"
                                                        "    |    ^\n");
        ASSERT_STRINGS_ARE_EQUAL(dumped_messages, expected_output);

        destroy_compilation_context(&context);
    }

    {
        CREATE_TEST_COMPILATION_CONTEXT_FOR_CODE("foo: () -> void = {\n"
                                                 "    var := 123a;\n"
                                                 "}");

        parse_ast(&context);

        ASSERT_TRUE(has_compilation_errors(&context));

        const String_View dumped_messages = dump_diagnostic_messages(test_context->arena,
                                                                     &context,
                                                                     MAX_MESSAGE_LEVEL);
        // TODO(vlad): Can we produce a better error message here?
        const String_View expected_output = string_view("<test-input>:2:15: error: Expected ';', found identifier\n"
                                                        "  2 |     var := 123a;\n"
                                                        "    |               ^\n");
        ASSERT_STRINGS_ARE_EQUAL(dumped_messages, expected_output);

        destroy_compilation_context(&context);
    }
}

REGISTER_TESTS(
    test_function_definitions_parsing,
    test_variable_definitions_parsing,
    test_return_statement_parsing,
    test_if_statement_parsing,
    test_expressions,
    test_operator_precedence,
    test_assignments,
    test_while_statements,
    test_call_statements,
    test_foreign_function_interface,
    test_syntax_errors
)

#include "eon_ast.c"
#include "eon_cfg.c"
#include "eon_compilation_context.c"
#include "eon_diagnostics.c"
#include "eon_lexer.c"
#include "eon_lexical_scopes.c"
#include "eon_parser.c"
#include "eon_tac.c"
#include "eon_types.c"
