#pragma once

#include <eon/containers.h>
#include <eon/memory.h>
#include <eon/types.h>

#include "eon_ast.h"
#include "eon_forward_declarations.h"
#include "eon_types.h"

struct MIR_Block;

enum
{
    // NOTE(vlad): We treat rsp and rbp as an implicit hardware state so the SSA form is not violated.
    X86_64_RAX = 1,
    X86_64_RBX = 2,
    X86_64_RCX = 3,
    X86_64_RDX = 4,
    X86_64_RSI = 5,
    X86_64_RDI = 6,
    X86_64_R8  = 7,
    X86_64_R9  = 8,
    X86_64_R10 = 9,
    X86_64_R11 = 10,
    X86_64_R12 = 11,
    X86_64_R13 = 12,
    X86_64_R14 = 13,
    X86_64_R15 = 14,

    X86_64_GPR_COUNT,

    // TODO(vlad): Add X86_64_RBP for optimized builds because we can omit frame pointers in that case and use RBP as a
    //             15th GPR. We should also consider supporting the '-fno-omit-frame-pointer' compilation option.

    // TODO(vlad): Add aarch64.
};

enum
{
    // FIXME(vlad): Change to -1.
    NO_REGISTER = 0,
    SPILLED_TO_STACK = -1,
};

enum Register_Kind
{
    REGISTER_UNDEFINED = 0,
    REGISTER_GPR, // NOTE(vlad): General-purpose registers always contain the normalized (zero/sign-extended) value.
    REGISTER_FP32,
    REGISTER_FP64,
};
typedef enum Register_Kind Register_Kind;

struct Virtual_Register
{
    Register_Kind kind;
    Index fixed_physical_register;
    Index assigned_physical_register;

    union
    {
        Index stack_slot_index; // NOTE(vlad): If 'assigned_physical_register' equals to 'SPILLED_TO_STACK'.
    };
};
typedef struct Virtual_Register Virtual_Register;

enum MIR_Operand_Kind
{
    MIR_OPERAND_NONE = 0,
    MIR_OPERAND_VIRTUAL_REGISTER,
    MIR_OPERAND_PHYSICAL_REGISTER,
    MIR_OPERAND_IMMEDIATE_VALUE,
    MIR_OPERAND_BLOCK,
    MIR_OPERAND_STACK_SLOT,
    MIR_OPERAND_POINTER,

    // TODO(vlad): Add MEMORY, GLOBAL, FLAGS, etc.
};
typedef enum MIR_Operand_Kind MIR_Operand_Kind;

struct MIR_Stack_Slot
{
    Index offset_in_bytes;
    Size size_in_bytes;

    // NOTE(vlad): This field is used only for slots holding integer values. Spill slots are always 8 bytes wide
    //             and hold normalized values, so this flag is 'false' for them.
    Bool is_signed;
};
typedef struct MIR_Stack_Slot MIR_Stack_Slot;

enum MIR_Pointer_Location
{
    MIR_POINTER_UNDEFINED = 0,
    MIR_POINTER_ON_THE_STACK,
    MIR_POINTER_IN_REGISTER,
};
typedef enum MIR_Pointer_Location MIR_Pointer_Location;

struct MIR_Pointer_Info
{
    MIR_Pointer_Location location;
    Size pointee_size_in_bytes;
    Bool pointee_is_signed;

    union
    {
        // NOTE(vlad): If location == ON_THE_STACK.
        Index stack_slot_index;

        // NOTE(vlad): If location == IN_REGISTER.
        Index virtual_register_index;
    };
};
typedef struct MIR_Pointer_Info MIR_Pointer_Info;

struct MIR_Operand
{
    MIR_Operand_Kind kind;

    union
    {
        // NOTE(vlad): For MIR_OPERAND_VIRTUAL_REGISTER.
        struct
        {
            Index virtual_register_index;
        };

        // NOTE(vlad): For MIR_OPERAND_PHYSICAL_REGISTER.
        struct
        {
            Index physical_register;
        };

        // NOTE(vlad): For MIR_OPERAND_IMMEDIATE_VALUE.
        struct
        {
            u64 immediate_value;
        };

        // NOTE(vlad): For MIR_OPERAND_BLOCK.
        struct
        {
            struct MIR_Block* block;
        };

        // NOTE(vlad): For MIR_OPERAND_STACK_SLOT.
        struct
        {
            Index stack_slot_index;
        };

        // NOTE(vlad): For MIR_POINTER.
        MIR_Pointer_Info pointer_info;
    };
};
typedef struct MIR_Operand MIR_Operand;

enum MIR_Opcode
{
    MIR_UNDEFINED = 0,

    MIR_NOP,

    // TODO(vlad): Should we use ADD32/ADD64 instead?
    MIR_ADD,
    MIR_SUBTRACT,
    MIR_MULTIPLY,
    MIR_DIVIDE,
    // TODO(vlad): MIR_AND, MIR_OR, etc.

    MIR_NEGATE,

    MIR_COMPARE,
    MIR_CAST,

    MIR_LOAD,
    MIR_STORE,

    MIR_GET_ADDRESS,

    MIR_PUSH_REGISTER_ON_STACK,
    MIR_POP_REGISTER_FROM_STACK,

    MIR_GROW_STACK,
    MIR_SHRINK_STACK,

    MIR_GET_PARAMETER,

    MIR_MOVE,

    MIR_JUMP,
    MIR_JUMP_IF_FALSE,

    MIR_PHI,

    MIR_CALL, MIR_RETURN,
};
typedef enum MIR_Opcode MIR_Opcode;

struct MIR_PHI_Argument
{
    Index virtual_register_index;
    struct MIR_Block* source_block;
};
typedef struct MIR_PHI_Argument MIR_PHI_Argument;

enum
{
    MAX_DEFINITIONS_IN_MIR_INSTRUCTION = 3,
    MAX_USES_IN_MIR_INSTRUCTION = 3,

    MAX_IMPLICIT_DEFINITIONS_IN_MIR_INSTRUCTION = 10,
    MAX_IMPLICIT_USES_IN_MIR_INSTRUCTION = 3,
};

struct Coalescing_Hint
{
    Index first_virtual_register_index;
    Index second_virtual_register_index;
};
typedef struct Coalescing_Hint Coalescing_Hint;

struct MIR_Instruction
{
    struct MIR_Instruction* previous_instruction;
    struct MIR_Instruction* next_instruction;

    // TODO(vlad): Rename to 'kind' for consistency?
    MIR_Opcode opcode;

    array(Coalescing_Hint, coalescing_hints);

    MIR_Operand definitions[MAX_DEFINITIONS_IN_MIR_INSTRUCTION];
    Size definitions_count;

    MIR_Operand uses[MAX_USES_IN_MIR_INSTRUCTION];
    Size uses_count;

    MIR_Operand implicit_definitions[MAX_IMPLICIT_DEFINITIONS_IN_MIR_INSTRUCTION];
    Size implicit_definitions_count;

    MIR_Operand implicit_uses[MAX_IMPLICIT_USES_IN_MIR_INSTRUCTION];
    Size implicit_uses_count;

    Size binary_code_size;

    union
    {
        // NOTE(vlad): For MIR_PHI.
        struct
        {
            MIR_Operand phi_definition;

            array(MIR_PHI_Argument, phi_arguments);
        };

        // NOTE(vlad): For MIR_CALL.
        // TODO(vlad): Move this out to the 'MIR_Call_Info' struct or something.
        struct
        {
            Bool has_return_value;
            struct MIR_Instruction* return_value_retrieving_instruction;

            MIR_Operand return_operand;

            Bool is_a_foreign_function;
            union
            {
                // NOTE(vlad): For internal functions.
                struct
                {
                    Tac_Function_Label_Id function_label_id; // TODO(vlad): This should no longer belong to TAC alone,
                                                             //             move it somewhere else.
                };

                // NOTE(vlad): For foreign functions.
                struct
                {
                    Symbol_Id foreign_function_symbol_id;
                };
            };

            array_view(MIR_Operand, function_arguments);
        };

        // NOTE(vlad): For MIR_COMPARE.
        struct
        {
            Comparison_Kind comparison_kind;
        };

        // NOTE(vlad): For MIR_PUSH_REGISTER_ON_STACK and MIR_POP_REGISTER_FROM_STACK.
        struct
        {
            Index physical_register;
        };

        // NOTE(vlad): For MIR_CAST.
        struct
        {
            Cast_Kind cast_kind;
            Size from_width_in_bits;
            Size to_width_in_bits;
            Bool to_type_is_signed;
        };

        // NOTE(vlad): For arithmetic operations.
        struct
        {
            Size operand_width_in_bits;
            Bool operand_is_signed;
        };
    };
};
typedef struct MIR_Instruction MIR_Instruction;

struct MIR_Register_Bitset
{
    array_view(u64, words);
};
typedef struct MIR_Register_Bitset MIR_Register_Bitset;

struct MIR_Parallel_Copy
{
    Index destination_virtual_register_index;
    Index destination_physical_register;

    Index source_virtual_register_index;
    Index source_physical_register;

    Bool move_instruction_was_emitted;
};
typedef struct MIR_Parallel_Copy MIR_Parallel_Copy;

struct MIR_Block
{
    Index sequence_number;

    MIR_Instruction* first_instruction;
    MIR_Instruction* last_instruction;

    array_view(struct MIR_Block*, predecessors);
    array_view(struct MIR_Block*, successors);

    MIR_Register_Bitset live_in_registers;
    MIR_Register_Bitset live_out_registers;

    array(MIR_Parallel_Copy, parallel_copies);

    Size offset_from_the_function_start;
};
typedef struct MIR_Block MIR_Block;

struct MIR_Blocks_Layout
{
    array_view(MIR_Block*, blocks);
};
typedef struct MIR_Blocks_Layout MIR_Blocks_Layout;

struct MIR_Relocation
{
    Index offset_of_displacement_in_the_text_section;
    Symbol_Id foreign_function_symbol_id;
};
typedef struct MIR_Relocation MIR_Relocation;

struct MIR_Function
{
    Arena* virtual_registers_arena;
    Arena* stack_slots_arena;

    const Ast_Function_Definition* ast_function_definition;
    const struct Tac_Function* tac_function;

    Calling_Convention calling_convention;

    Bool blocks_layout_computed;
    union
    {
        MIR_Block* entry_block;
        MIR_Blocks_Layout blocks_layout;
    };

    array(Virtual_Register, virtual_registers);

    array(MIR_Stack_Slot, stack_slots);
    Index current_stack_offset_in_bytes;

    // TODO(vlad): Rename to 'binary_code_bytes'? Otherwise 'binary_code_count' looks cursed.
    Buffer binary_code_buffer;
    array(MIR_Relocation, relocations);

    Index offset_of_code_in_the_text_section;
    Index index_of_symbol_in_the_object_file;
};
typedef struct MIR_Function MIR_Function;

struct MIR
{
    array_view(MIR_Function, functions);
};
typedef struct MIR MIR;

// NOTE(vlad): Hardware sign-extends to 64 bits, so we need to check if
//             sign-extended lower byte of value == value.
internal inline Bool
x86_fits_imm8(const u64 value)
{
    const u64 sign_bit = 1 << 7;
    return value == (((value & 0xFF) ^ sign_bit) - sign_bit);
}

// NOTE(vlad): Same idea as 'x86_fits_imm8', but 32-bit wide.
internal inline Bool
x86_fits_imm32(const u64 value)
{
    const u64 sign_bit = 1u << 31;
    return value == (((value & 0xFFFFFFFF) ^ sign_bit) - sign_bit);
}

maybe_unused internal String_View physical_register_to_string(struct Compilation_Context* context,
                                                              const Index physical_register);

maybe_unused internal void lower_ssa_to_mir(struct Compilation_Context* context);
maybe_unused internal void add_isa_constraints_to_mir(struct Compilation_Context* context);
maybe_unused internal void allocate_registers(struct Compilation_Context* context);
maybe_unused internal void compute_layout_of_mir_blocks(struct Compilation_Context* context);

