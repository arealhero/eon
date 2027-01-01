#pragma once

#include <eon/common.h>
#include <eon/containers.h>
#include <eon/types.h>

#include "eon_ast.h"
#include "eon_forward_declarations.h"
#include "eon_types.h"

#define DEFINE_TAC_ID_FOR(name)                                         \
    struct CONCATENATE(name, _Id)                                       \
    {                                                                   \
        Index index;                                                    \
    };                                                                  \
    typedef struct CONCATENATE(name, _Id) CONCATENATE(name, _Id)

enum Tac_Operation
{
    TAC_NOP = 0,

    TAC_MARK_AS_USED,

    TAC_ASSIGN,
    TAC_GET_ADDRESS,      // NOTE(vlad): destination = first_argument&
    TAC_LOAD_BY_ADDRESS,  // NOTE(vlad): destination = first_argument*
    TAC_STORE_BY_ADDRESS, // NOTE(vlad): destination* = first_argument

    TAC_ADD,
    TAC_SUBTRACT,
    TAC_MULTIPLY,
    TAC_DIVIDE,
    // FIXME(vlad): Add 'TAC_MOD'.

    TAC_COMPARE,

    // NOTE(vlad): Unary operations.
    TAC_NEGATE,
    TAC_CAST,

    TAC_BITWISE_AND,
    TAC_BITWISE_OR,
    // FIXME(vlad): Add logical operations.

    TAC_LABEL,
    TAC_JUMP,
    TAC_JUMP_IF_FALSE,

    TAC_SET_PARAMETER,
    TAC_GET_PARAMETER,

    TAC_CALL,
    TAC_RETURN,
};
typedef enum Tac_Operation Tac_Operation;

enum Tac_Operand_Kind
{
    TAC_OPERAND_NONE = 0,

    TAC_OPERAND_FUNCTION_LABEL,
    TAC_OPERAND_FOREIGN_FUNCTION,

    TAC_OPERAND_VARIABLE,
    TAC_OPERAND_LABEL,
    TAC_OPERAND_CONSTANT,
    TAC_OPERAND_PARAMETER_INDEX,
    TAC_OPERAND_NUMBER_OF_ARGUMENTS, // TODO(vlad): Should we remove this? Seems like an ad-hoc solution to a problem
                                     //             that can be solved more elegantly. On the other hand, I don't like
                                     //             the idea of creating a separate constant just to provide a number
                                     //             of arguments because this "constant" differs from the other
                                     //             constants in the code.
};
typedef enum Tac_Operand_Kind Tac_Operand_Kind;

struct Tac_Function_Label
{
    Symbol_Id symbol_id;
};
typedef struct Tac_Function_Label Tac_Function_Label;
// NOTE(vlad): 'Tac_Function_Label_Id' is defined inside 'eon_forward_declarations.h'.

enum
{
    SSA_VERSION_UNDEFINED      = 0,
    SSA_VERSION_UNSET          = -1,
    SSA_VERSION_LIVES_ON_STACK = -2,
};

struct Tac_Variable
{
    Type_Id type_id;
    Index max_ssa_version;

    Bool is_temporary;
    Symbol_Id symbol_id;

    Bool must_be_on_stack;

    union
    {
        // NOTE(vlad): If 'must_be_on_stack == true'.
        Index stack_slot_index;

        // NOTE(vlad): If 'must_be_on_stack == false'.
        Index mir_virtual_register_offset;
    };
};
typedef struct Tac_Variable Tac_Variable;

struct Tac_Variable_Id
{
    Index index;
    Index ssa_version;
};
typedef struct Tac_Variable_Id Tac_Variable_Id;

struct Tac_Constant
{
    Type_Id type_id;

    union
    {
        // TODO(vlad): Support string literals.

        Bool boolean_value;

        u64 integer_value;

        f32 float32_value;
        f64 float64_value;
    };
};
typedef struct Tac_Constant Tac_Constant;
DEFINE_TAC_ID_FOR(Tac_Constant);

struct Tac_Label
{
    struct Tac_Instruction* points_to;
};
typedef struct Tac_Label Tac_Label;
// NOTE(vlad): 'Tac_Label_Id' is defined inside 'eon_forward_declarations.h'.

struct Tac_Parameter_Index
{
    Index index;
};
typedef struct Tac_Parameter_Index Tac_Parameter_Index;

struct Tac_Operand
{
    Tac_Operand_Kind kind;

    union
    {
        // NOTE(vlad): For 'TAC_OPERAND_FUNCTION_LABEL'.
        struct
        {
            Tac_Function_Label_Id function_label_id;
        };

        // NOTE(vlad): For 'TAC_OPERAND_FOREIGN_FUNCTION'.
        struct
        {
            Symbol_Id foreign_function_symbol_id;
        };

        // NOTE(vlad): For 'TAC_OPERAND_VARIABLE'.
        struct
        {
            Tac_Variable_Id variable_id;
        };

        // NOTE(vlad): For 'TAC_OPERAND_LABEL'.
        struct
        {
            Tac_Label_Id label_id;
        };

        // NOTE(vlad): For 'TAC_OPERAND_CONSTANT'.
        struct
        {
            Tac_Constant_Id constant_id;
        };

        // NOTE(vlad): For 'TAC_OPERAND_PARAMETER_INDEX'.
        struct
        {
            Tac_Parameter_Index parameter_index;
        };

        // NOTE(vlad): For 'TAC_OPERAND_NUMBER_OF_ARGUMENTS'.
        struct
        {
            Size number_of_arguments;
        };
    };
};
typedef struct Tac_Operand Tac_Operand;

struct Tac_Instruction
{
    // TODO(vlad): Rename to 'kind' for consistency?
    Tac_Operation operation;
    Tac_Operand destination;
    Tac_Operand first_argument;
    Tac_Operand second_argument;

    struct Tac_Instruction* previous_instruction;
    struct Tac_Instruction* next_instruction;

    Ast_Statement* ast_statement;
    Ast_Expression* ast_expression;

    Bool was_automatically_inserted;

    union
    {
        // NOTE(vlad): For TAC_COMPARE.
        struct
        {
            Comparison_Kind comparison_kind;
        };

        // NOTE(vlad): For TAC_CAST.
        struct
        {
            Cast_Kind cast_kind;
        };
    };
};
typedef struct Tac_Instruction Tac_Instruction;

struct Tac_Function
{
    const Ast_Function_Definition* ast_function_definition;
    Tac_Function_Label_Id label_id;

    // FIXME(vlad): Store Tac_Variables per-function?
    Index first_tac_variable_index;
    Index last_tac_variable_index; // NOTE(vlad): This index is not included.

    Tac_Instruction* first_instruction;
    Tac_Instruction* last_instruction;

    array(struct Cfg_Block, cfg_blocks);
    array(Tac_Label, labels);

    array(Cfg_Block_Id, label_index_to_cfg_block_id_map);
};
typedef struct Tac_Function Tac_Function;

struct Tac
{
    array(Tac_Function, functions);

    array(Tac_Function_Label, function_labels);
    array(Tac_Variable, variables);
    array(Tac_Constant, constants);
};
typedef struct Tac Tac;

maybe_unused internal void lower_ast_to_tac(struct Compilation_Context* context);

maybe_unused internal Tac_Label_Id create_tac_label(struct Compilation_Context* context, Tac_Function* function);
maybe_unused internal Tac_Constant_Id create_tac_constant(struct Compilation_Context* context);

maybe_unused internal inline Tac_Function* get_tac_function_by_label(Tac* tac, const Tac_Function_Label_Id label_id);
maybe_unused internal inline Tac_Function_Label* get_tac_function_label_by_id(Tac* tac, const Tac_Function_Label_Id id);
maybe_unused internal inline Tac_Variable* get_tac_variable_by_id(Tac* tac, const Tac_Variable_Id id);
maybe_unused internal inline Tac_Constant* get_tac_constant_by_id(Tac* tac, const Tac_Constant_Id id);

#undef DEFINE_TAC_ID_FOR
