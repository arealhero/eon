#include "eon_code_generation.h"

#include "eon_compilation_context.h"
#include "eon_machine_ir.h"

#if ARCH_LITTLE_ENDIAN
struct x86_64_REX
{
    u8 b        : 1; // NOTE(vlad): Extend the destination register.
    u8 x        : 1; // NOTE(vlad): Extend the addressing index.
    u8 r        : 1; // NOTE(vlad): Extend the source register.
    u8 w        : 1; // NOTE(vlad): Select 64-bit operands.
    u8 __prefix : 4;
};
typedef struct x86_64_REX x86_64_REX;
STATIC_ASSERT(size_of(x86_64_REX) == 1);
#endif

internal inline Bool
x86_64_rex_byte_is_not_zero(const x86_64_REX rex)
{
    return ((*(Byte*)(&rex)) != 0);
}

enum x86_Condition_Code
{
    X86_CC_OVERFLOW                  = 0,
    X86_CC_NOT_OVERFLOW              = 1,
    X86_CC_UNSIGNED_LESS             = 2,
    X86_CC_UNSIGNED_GREATER_OR_EQUAL = 3,
    X86_CC_EQUAL                     = 4,
    X86_CC_NOT_EQUAL                 = 5,
    X86_CC_UNSIGNED_LESS_OR_EQUAL    = 6,
    X86_CC_UNSIGNED_GREATER          = 7,
    X86_CC_NEGATIVE                  = 8,
    X86_CC_NOT_NEGATIVE              = 9,
    X86_CC_PARITY                    = 10,
    X86_CC_NOT_PARITY                = 11,
    X86_CC_SIGNED_LESS               = 12,
    X86_CC_SIGNED_GREATER_OR_EQUAL   = 13,
    X86_CC_SIGNED_LESS_OR_EQUAL      = 14,
    X86_CC_SIGNED_GREATER            = 15,
};
typedef enum x86_Condition_Code x86_Condition_Code;

static const u8 COMPARISON_KIND_TO_X86_CC[] =
{
    [COMPARISON_EQUAL]                     = X86_CC_EQUAL,
    [COMPARISON_NOT_EQUAL]                 = X86_CC_NOT_EQUAL,

    [COMPARISON_UNSIGNED_LESS]             = X86_CC_UNSIGNED_LESS,
    [COMPARISON_UNSIGNED_GREATER_OR_EQUAL] = X86_CC_UNSIGNED_GREATER_OR_EQUAL,
    [COMPARISON_UNSIGNED_GREATER]          = X86_CC_UNSIGNED_GREATER,
    [COMPARISON_UNSIGNED_LESS_OR_EQUAL]    = X86_CC_UNSIGNED_LESS_OR_EQUAL,

    [COMPARISON_SIGNED_LESS]               = X86_CC_SIGNED_LESS,
    [COMPARISON_SIGNED_GREATER_OR_EQUAL]   = X86_CC_SIGNED_GREATER_OR_EQUAL,
    [COMPARISON_SIGNED_GREATER]            = X86_CC_SIGNED_GREATER,
    [COMPARISON_SIGNED_LESS_OR_EQUAL]      = X86_CC_SIGNED_LESS_OR_EQUAL,
};

// FIXME(vlad): Delete this function -- our "physical" registers' numbers must equal to the physical ones.
internal inline Byte
get_x86_64_register_number(const Index physical_register)
{
    switch (physical_register)
    {
        case X86_64_RAX: return 0;
        case X86_64_RCX: return 1;
        case X86_64_RDX: return 2;
        case X86_64_RBX: return 3;
        // case X86_64_RSP: return 4;
        // case X86_64_RBP: return 5;
        case X86_64_RSI: return 6;
        case X86_64_RDI: return 7;
        case X86_64_R8:  return 8;
        case X86_64_R9:  return 9;
        case X86_64_R10: return 10;
        case X86_64_R11: return 11;
        case X86_64_R12: return 12;
        case X86_64_R13: return 13;
        case X86_64_R14: return 14;
        case X86_64_R15: return 15;

        default:
        {
            UNREACHABLE();
        } break;
    }
}

internal inline void
emit_byte(Arena* arena,
          Buffer* buffer,
          const Byte byte)
{
    append_byte_to_buffer(arena, buffer, byte);
}

internal inline void
emit_x86_64_rex_byte(Arena* arena,
                     Buffer* buffer,
                     x86_64_REX rex)
{
    rex.__prefix = 0x4;
    emit_byte(arena, buffer, *(Byte*)(&rex));
}

internal inline void
emit_imm16(Arena* arena,
           Buffer* buffer,
           const u16 value)
{
    for (u64 offset = 0;
         offset < 2;
         ++offset)
    {
        const Byte byte = (Byte)(value >> (offset * 8));
        emit_byte(arena, buffer, byte);
    }
}

internal inline void
emit_imm32(Arena* arena,
           Buffer* buffer,
           const u32 value)
{
    for (u64 offset = 0;
         offset < 4;
         ++offset)
    {
        const Byte byte = (Byte)(value >> (offset * 8));
        emit_byte(arena, buffer, byte);
    }
}

internal inline void
emit_imm64(Arena* arena,
           Buffer* buffer,
           const u64 value)
{
    for (u64 offset = 0;
         offset < 8;
         ++offset)
    {
        const Byte byte = (Byte)(value >> (offset * 8));
        emit_byte(arena, buffer, byte);
    }
}

internal inline void
x86_64_emit_memory_operand(Arena* binary_code_arena,
                           Buffer* binary_code_buffer,
                           const u8 source_register_number,
                           const u8 destination_register_number,
                           const u32 displacement)
{
    Byte modrm = 0x80;
    modrm |= (source_register_number & 0x07) << 3;
    modrm |= destination_register_number & 0x07;

    emit_byte(binary_code_arena, binary_code_buffer, modrm);

    if ((destination_register_number & 0x07) == 4)
    {
        // NOTE(vlad): RSP or R12 => we need to emit the SIB byte.
        emit_byte(binary_code_arena, binary_code_buffer, 0x24);
    }

    emit_imm32(binary_code_arena, binary_code_buffer, displacement);
}

internal void
x86_64_emit_register_extension(Arena* binary_code_arena,
                               Buffer* binary_code_buffer,
                               const Index destination_register,
                               const Index source_register,
                               const Size extension_width,
                               const Bool result_is_signed)
{
    // NOTE(vlad): Casts with extension width = 64 are trivial.
    ASSERT(extension_width == 8
           || extension_width == 16
           || extension_width == 32);

    ASSERT(source_register != NO_REGISTER);
    ASSERT(source_register != SPILLED_TO_STACK);

    ASSERT(destination_register != NO_REGISTER);
    ASSERT(destination_register != SPILLED_TO_STACK);

    const Byte source_register_number = get_x86_64_register_number(source_register);
    const Byte destination_register_number = get_x86_64_register_number(destination_register);

    if (!result_is_signed && extension_width == 32)
    {
        // NOTE(vlad): Emitting 'mov r/m32, r32'. This move clears the upper half of the register, which is exactly
        //             what we need to do to normalize the resulting value.

        x86_64_REX rex = {0};

        if (source_register >= X86_64_R8)
        {
            rex.r = true;
        }

        if (destination_register >= X86_64_R8)
        {
            rex.b = true;
        }

        if (x86_64_rex_byte_is_not_zero(rex))
        {
            emit_x86_64_rex_byte(binary_code_arena, binary_code_buffer, rex);
        }

        emit_byte(binary_code_arena, binary_code_buffer, 0x89);

        Byte modrm = 0xC0;
        modrm |= (source_register_number & 0x07) << 3;
        modrm |= (destination_register_number & 0x07);

        emit_byte(binary_code_arena, binary_code_buffer, modrm);
    }
    else
    {
        // NOTE(vlad): Emitting 'movsx/movzx/movsxd'.

        x86_64_REX rex = {0};

        // NOTE(vlad): We need to extend the signed result into the full 64-bit register to keep the value normalized.
        //             If the result is unsigned then writing into the 32-bit register is enough as it zeroes the upper
        //             half.
        if (result_is_signed)
        {
            rex.w = true;
        }

        if (source_register >= X86_64_R8)
        {
            rex.r = true;
        }

        if (destination_register >= X86_64_R8)
        {
            rex.b = true;
        }

        // NOTE(vlad): Byte-sized source operands in registers 4-7 (SPL, BPL, SIL, SDL) are only encodable with a REX
        //             byte; without it those register numbers would address the legacy high-byte registers AH, CH, DH, BH.
        const Bool must_emit_the_rex_byte = (x86_64_rex_byte_is_not_zero(rex)
                                             || (extension_width == 8 && source_register_number >= 4));

        if (must_emit_the_rex_byte)
        {
            emit_x86_64_rex_byte(binary_code_arena, binary_code_buffer, rex);
        }

        if (result_is_signed && extension_width == 32)
        {
            // NOTE(vlad): Emitting 'movsxd'.
            emit_byte(binary_code_arena, binary_code_buffer, 0x63);
        }
        else
        {
            emit_byte(binary_code_arena, binary_code_buffer, 0x0F);

            Byte opcode = 0;
            switch (extension_width)
            {
                case 8:
                {
                    opcode = (result_is_signed ? 0xBE : 0xB6);
                } break;

                case 16:
                {
                    opcode = (result_is_signed ? 0xBF : 0xB7);
                } break;

                default:
                {
                    UNREACHABLE();
                } break;
            }

            ASSERT(opcode != 0);
            emit_byte(binary_code_arena, binary_code_buffer, opcode);
        }

        Byte modrm = 0xC0;
        modrm |= (destination_register_number & 0x07) << 3;
        modrm |= (source_register_number & 0x07);

        emit_byte(binary_code_arena, binary_code_buffer, modrm);
    }
}

internal void
x86_64_emit_add_or_subtract(Arena* binary_code_arena,
                            Buffer* binary_code_buffer,
                            const MIR_Function* function,
                            const MIR_Instruction* instruction)
{
    ASSERT(instruction->definitions_count == 1);
    ASSERT(instruction->uses_count == 2);

    const MIR_Operand* destination = &instruction->definitions[0];
    const MIR_Operand* lhs = &instruction->uses[0];
    const MIR_Operand* rhs = &instruction->uses[1];

    ASSERT(destination->kind == MIR_OPERAND_VIRTUAL_REGISTER);
    const Virtual_Register* destination_virtual_register
        = &function->virtual_registers[destination->virtual_register_index];

    ASSERT(lhs->kind == MIR_OPERAND_VIRTUAL_REGISTER);
    const Virtual_Register* lhs_virtual_register
        = &function->virtual_registers[lhs->virtual_register_index];

    const Index destination_register = destination_virtual_register->assigned_physical_register;
    const Index lhs_register = lhs_virtual_register->assigned_physical_register;

    ASSERT(destination_register != NO_REGISTER);
    ASSERT(destination_register != SPILLED_TO_STACK);

    ASSERT(lhs_register != NO_REGISTER);
    ASSERT(lhs_register != SPILLED_TO_STACK);

    ASSERT(destination_register == lhs_register);

    const Index destination_register_number = get_x86_64_register_number(destination_register);

    switch (rhs->kind)
    {
        case MIR_OPERAND_NONE:
        case MIR_OPERAND_PHYSICAL_REGISTER:
        case MIR_OPERAND_BLOCK:
        case MIR_OPERAND_STACK_SLOT:
        case MIR_OPERAND_POINTER:
        {
            UNREACHABLE();
        } break;

        case MIR_OPERAND_VIRTUAL_REGISTER:
        {
            ASSERT(lhs->kind == MIR_OPERAND_VIRTUAL_REGISTER);
            const Virtual_Register* rhs_virtual_register
                = &function->virtual_registers[rhs->virtual_register_index];

            const Index rhs_register = rhs_virtual_register->assigned_physical_register;
            ASSERT(rhs_register != NO_REGISTER);
            ASSERT(rhs_register != SPILLED_TO_STACK);
            ASSERT(destination_register != rhs_register);

            const Index rhs_register_number = get_x86_64_register_number(rhs_register);

            x86_64_REX rex = {0};
            rex.w = true;

            if (destination_register >= X86_64_R8)
            {
                rex.r = true;
            }

            if (rhs_register >= X86_64_R8)
            {
                rex.b = true;
            }

            const Byte operation_opcode = (instruction->opcode == MIR_ADD) ? 0x03 : 0x2B;

            emit_x86_64_rex_byte(binary_code_arena, binary_code_buffer, rex);
            emit_byte(binary_code_arena, binary_code_buffer, operation_opcode);

            Byte modrm = 0xC0;
            modrm |= (destination_register_number & 0x07) << 3;
            modrm |= (rhs_register_number & 0x07);
            emit_byte(binary_code_arena, binary_code_buffer, modrm);
        } break;

        case MIR_OPERAND_IMMEDIATE_VALUE:
        {
            x86_64_REX rex = {0};
            rex.w = true;

            if (destination_register >= X86_64_R8)
            {
                rex.b = true;
            }

            emit_x86_64_rex_byte(binary_code_arena, binary_code_buffer, rex);

            const u64 value = rhs->immediate_value;
            const Byte alu_operation = (instruction->opcode == MIR_ADD) ? 0 : 5;

            if (x86_fits_imm8(value))
            {
                emit_byte(binary_code_arena, binary_code_buffer, 0x83);

                Byte modrm = 0xC0;
                modrm |= alu_operation << 3;
                modrm |= (destination_register_number & 0x07);

                emit_byte(binary_code_arena, binary_code_buffer, modrm);
                emit_byte(binary_code_arena, binary_code_buffer, (Byte)(value));
            }
            else
            {
                ASSERT(x86_fits_imm32(value));

                emit_byte(binary_code_arena, binary_code_buffer, 0x81);

                Byte modrm = 0xC0;
                modrm |= alu_operation << 3;
                modrm |= (destination_register_number & 0x07);

                emit_byte(binary_code_arena, binary_code_buffer, modrm);
                emit_imm32(binary_code_arena, binary_code_buffer, (u32)(value));
            }
        } break;
    }

    ASSERT(instruction->operand_width_in_bits != 0);

    if (instruction->operand_width_in_bits != 64)
    {
        x86_64_emit_register_extension(binary_code_arena,
                                       binary_code_buffer,
                                       destination_register,
                                       destination_register,
                                       instruction->operand_width_in_bits,
                                       instruction->operand_is_signed);
    }
}

internal void
x86_64_emit_multiply(Arena* binary_code_arena,
                     Buffer* binary_code_buffer,
                     const MIR_Function* function,
                     const MIR_Instruction* instruction)
{
    ASSERT(instruction->definitions_count == 1);
    ASSERT(instruction->uses_count == 2);

    const MIR_Operand* destination = &instruction->definitions[0];
    const MIR_Operand* lhs = &instruction->uses[0];
    const MIR_Operand* rhs = &instruction->uses[1];

    ASSERT(destination->kind == MIR_OPERAND_VIRTUAL_REGISTER);
    const Virtual_Register* destination_virtual_register
        = &function->virtual_registers[destination->virtual_register_index];

    ASSERT(lhs->kind == MIR_OPERAND_VIRTUAL_REGISTER);
    const Virtual_Register* lhs_virtual_register
        = &function->virtual_registers[lhs->virtual_register_index];

    const Index destination_register = destination_virtual_register->assigned_physical_register;
    const Index lhs_register = lhs_virtual_register->assigned_physical_register;

    ASSERT(destination_register != NO_REGISTER);
    ASSERT(destination_register != SPILLED_TO_STACK);

    ASSERT(lhs_register != NO_REGISTER);
    ASSERT(lhs_register != SPILLED_TO_STACK);

    ASSERT(destination_register == lhs_register);

    const Index destination_register_number = get_x86_64_register_number(destination_register);

    switch (rhs->kind)
    {
        case MIR_OPERAND_NONE:
        case MIR_OPERAND_PHYSICAL_REGISTER:
        case MIR_OPERAND_BLOCK:
        case MIR_OPERAND_STACK_SLOT:
        case MIR_OPERAND_POINTER:
        {
            UNREACHABLE();
        } break;

        case MIR_OPERAND_VIRTUAL_REGISTER:
        {
            ASSERT(lhs->kind == MIR_OPERAND_VIRTUAL_REGISTER);
            const Virtual_Register* rhs_virtual_register
                = &function->virtual_registers[rhs->virtual_register_index];

            const Index rhs_register = rhs_virtual_register->assigned_physical_register;
            ASSERT(rhs_register != NO_REGISTER);
            ASSERT(rhs_register != SPILLED_TO_STACK);
            ASSERT(destination_register != rhs_register);

            const Index rhs_register_number = get_x86_64_register_number(rhs_register);

            x86_64_REX rex = {0};
            rex.w = true;

            if (destination_register >= X86_64_R8)
            {
                rex.r = true;
            }

            if (rhs_register >= X86_64_R8)
            {
                rex.b = true;
            }

            emit_x86_64_rex_byte(binary_code_arena, binary_code_buffer, rex);
            emit_byte(binary_code_arena, binary_code_buffer, 0x0F);
            emit_byte(binary_code_arena, binary_code_buffer, 0xAF);

            Byte modrm = 0xC0;
            modrm |= (destination_register_number & 0x07) << 3;
            modrm |= (rhs_register_number & 0x07);
            emit_byte(binary_code_arena, binary_code_buffer, modrm);
        } break;

        case MIR_OPERAND_IMMEDIATE_VALUE:
        {
            x86_64_REX rex = {0};
            rex.w = true;

            if (destination_register >= X86_64_R8)
            {
                rex.r = true;
                rex.b = true;
            }

            emit_x86_64_rex_byte(binary_code_arena, binary_code_buffer, rex);

            Byte modrm = 0xC0;
            modrm |= (destination_register_number & 0x07) << 3;
            modrm |= (destination_register_number & 0x07);

            const u64 value = rhs->immediate_value;
            if (x86_fits_imm8(value))
            {
                emit_byte(binary_code_arena, binary_code_buffer, 0x6B);

                emit_byte(binary_code_arena, binary_code_buffer, modrm);
                emit_byte(binary_code_arena, binary_code_buffer, (Byte)(value));
            }
            else
            {
                ASSERT(x86_fits_imm32(value));

                emit_byte(binary_code_arena, binary_code_buffer, 0x69);

                emit_byte(binary_code_arena, binary_code_buffer, modrm);
                emit_imm32(binary_code_arena, binary_code_buffer, (u32)(value));
            }
        } break;
    }

    ASSERT(instruction->operand_width_in_bits != 0);

    if (instruction->operand_width_in_bits != 64)
    {
        x86_64_emit_register_extension(binary_code_arena,
                                       binary_code_buffer,
                                       destination_register,
                                       destination_register,
                                       instruction->operand_width_in_bits,
                                       instruction->operand_is_signed);
    }
}

internal void
x86_64_emit_negate(Arena* binary_code_arena,
                   Buffer* binary_code_buffer,
                   const MIR_Function* function,
                   const MIR_Instruction* instruction)
{
    ASSERT(instruction->definitions_count == 1);
    ASSERT(instruction->uses_count == 1);

    const MIR_Operand* destination_operand = &instruction->definitions[0];
    ASSERT(destination_operand->kind == MIR_OPERAND_VIRTUAL_REGISTER);

    const Virtual_Register* destination_virtual_register
        = &function->virtual_registers[destination_operand->virtual_register_index];

    const Index destination_register = destination_virtual_register->assigned_physical_register;
    ASSERT(destination_register != NO_REGISTER);
    ASSERT(destination_register != SPILLED_TO_STACK);

    const MIR_Operand* argument_operand = &instruction->uses[0];
    ASSERT(argument_operand->kind == MIR_OPERAND_VIRTUAL_REGISTER);

    const Virtual_Register* argument_virtual_register
        = &function->virtual_registers[argument_operand->virtual_register_index];

    const Index argument_register = argument_virtual_register->assigned_physical_register;
    ASSERT(argument_register != NO_REGISTER);
    ASSERT(argument_register != SPILLED_TO_STACK);

    // NOTE(vlad): x86_64 ISA requires this to be true, and the ISA constraints gathering pass guarantees it.
    ASSERT(destination_register == argument_register);

    const Byte register_number = get_x86_64_register_number(destination_register);

    x86_64_REX rex = {0};
    rex.w = true;

    if (destination_register >= X86_64_R8)
    {
        // NOTE(vlad): The register is encoded in the ModRM r/m field, hence REX.B, not REX.R.
        rex.b = true;
    }

    emit_x86_64_rex_byte(binary_code_arena, binary_code_buffer, rex);
    emit_byte(binary_code_arena, binary_code_buffer, 0xF7);

    Byte modrm = 0xC0;
    modrm |= 3 << 3; // NOTE(vlad): Opcode extension /3 => NEG.
    modrm |= (register_number & 0x07);

    emit_byte(binary_code_arena, binary_code_buffer, modrm);

    ASSERT(instruction->operand_width_in_bits != 0);

    if (instruction->operand_width_in_bits != 64)
    {
        x86_64_emit_register_extension(binary_code_arena,
                                       binary_code_buffer,
                                       destination_register,
                                       destination_register,
                                       instruction->operand_width_in_bits,
                                       instruction->operand_is_signed);
    }
}

internal void
x86_64_emit_compare(Arena* binary_code_arena,
                    Buffer* binary_code_buffer,
                    const MIR_Function* function,
                    const MIR_Instruction* instruction)
{
    ASSERT(instruction->definitions_count == 1);
    ASSERT(instruction->uses_count == 2);

    const MIR_Operand* destination_operand = &instruction->definitions[0];
    ASSERT(destination_operand->kind == MIR_OPERAND_VIRTUAL_REGISTER);

    const Virtual_Register* destination_virtual_register
        = &function->virtual_registers[destination_operand->virtual_register_index];

    const Index destination_register = destination_virtual_register->assigned_physical_register;
    ASSERT(destination_register != NO_REGISTER);
    ASSERT(destination_register != SPILLED_TO_STACK);

    const Byte destination_register_number = get_x86_64_register_number(destination_register);

    const MIR_Operand* first_argument_operand = &instruction->uses[0];
    ASSERT(first_argument_operand->kind == MIR_OPERAND_VIRTUAL_REGISTER);

    const Virtual_Register* first_argument_virtual_register
        = &function->virtual_registers[first_argument_operand->virtual_register_index];

    const Index first_argument_register = first_argument_virtual_register->assigned_physical_register;
    ASSERT(first_argument_register != NO_REGISTER);
    ASSERT(first_argument_register != SPILLED_TO_STACK);

    const Byte first_argument_register_number = get_x86_64_register_number(first_argument_register);

    const MIR_Operand* second_argument_operand = &instruction->uses[1];

    // NOTE(vlad): Emitting the 'cmp' instruction.
    switch (second_argument_operand->kind)
    {
        case MIR_OPERAND_VIRTUAL_REGISTER:
        {
            const Virtual_Register* second_argument_virtual_register
                = &function->virtual_registers[second_argument_operand->virtual_register_index];

            const Index second_argument_register = second_argument_virtual_register->assigned_physical_register;
            ASSERT(second_argument_register != NO_REGISTER);
            ASSERT(second_argument_register != SPILLED_TO_STACK);

            const Byte second_argument_register_number = get_x86_64_register_number(second_argument_register);

            x86_64_REX rex = {0};
            rex.w = true;

            if (first_argument_register >= X86_64_R8)
            {
                rex.r = true;
            }

            if (second_argument_register >= X86_64_R8)
            {
                rex.b = true;
            }

            emit_x86_64_rex_byte(binary_code_arena, binary_code_buffer, rex);
            emit_byte(binary_code_arena, binary_code_buffer, 0x3B); // NOTE(vlad): cmp r64, r/m64.

            Byte modrm = 0xC0;
            modrm |= (first_argument_register_number & 0x07) << 3;
            modrm |= (second_argument_register_number & 0x07);

            emit_byte(binary_code_arena, binary_code_buffer, modrm);
        } break;

        case MIR_OPERAND_IMMEDIATE_VALUE:
        {
            const u64 value_to_compare_with = second_argument_operand->immediate_value;

            x86_64_REX rex = {0};
            rex.w = true;

            if (first_argument_register >= X86_64_R8)
            {
                rex.b = true;
            }

            if (x86_fits_imm8(value_to_compare_with))
            {
                emit_x86_64_rex_byte(binary_code_arena, binary_code_buffer, rex);
                emit_byte(binary_code_arena, binary_code_buffer, 0x83);

                Byte modrm = 0xC0;
                modrm |= 7 << 3; // NOTE(vlad): Opcode extension /7 => CMP.
                modrm |= (first_argument_register_number & 0x07);

                emit_byte(binary_code_arena, binary_code_buffer, modrm);
                emit_byte(binary_code_arena, binary_code_buffer, (Byte)(value_to_compare_with));
            }
            else
            {
                ASSERT(x86_fits_imm32(value_to_compare_with));

                emit_x86_64_rex_byte(binary_code_arena, binary_code_buffer, rex);
                emit_byte(binary_code_arena, binary_code_buffer, 0x81);

                Byte modrm = 0xC0;
                modrm |= 7 << 3; // NOTE(vlad): Opcode extension /7 => CMP.
                modrm |= (first_argument_register_number & 0x07);

                emit_byte(binary_code_arena, binary_code_buffer, modrm);
                emit_imm32(binary_code_arena, binary_code_buffer, (u32)(value_to_compare_with));
            }
        } break;

        case MIR_OPERAND_NONE:
        case MIR_OPERAND_PHYSICAL_REGISTER:
        case MIR_OPERAND_BLOCK:
        case MIR_OPERAND_STACK_SLOT:
        case MIR_OPERAND_POINTER:
        {
            UNREACHABLE();
        } break;
    }

    // NOTE(vlad): Emitting the 'setcc' instruction.
    {
        // FIXME(vlad): Replace this '4' with an RSP number.
        if (destination_register_number >= 4)
        {
            x86_64_REX rex = {0};
            rex.b = true;

            emit_x86_64_rex_byte(binary_code_arena, binary_code_buffer, rex);
        }

        emit_byte(binary_code_arena, binary_code_buffer, 0x0F);

        const x86_Condition_Code condition_code = COMPARISON_KIND_TO_X86_CC[instruction->comparison_kind];
        const Byte comparison_code_byte = (0x90 + (Byte)condition_code);
        emit_byte(binary_code_arena, binary_code_buffer, comparison_code_byte);

        Byte modrm = 0xC0;
        modrm |= (destination_register_number & 0x07);

        emit_byte(binary_code_arena, binary_code_buffer, modrm);
    }

    // NOTE(vlad): Emitting the 'movzx' instruction to normalize the result to 0/1.
    {
        // FIXME(vlad): Replace this '4' with an RSP number.
        if (destination_register_number >= 4)
        {
            x86_64_REX rex = {0};
            rex.r = true;
            rex.b = true;

            emit_x86_64_rex_byte(binary_code_arena, binary_code_buffer, rex);
        }

        emit_byte(binary_code_arena, binary_code_buffer, 0x0F);
        emit_byte(binary_code_arena, binary_code_buffer, 0xB6);

        Byte modrm = 0xC0;
        modrm |= (destination_register_number & 0x07) << 3;
        modrm |= (destination_register_number & 0x07);

        emit_byte(binary_code_arena, binary_code_buffer, modrm);
    }
}

internal void
x86_64_emit_cast(Arena* binary_code_arena,
                 Buffer* binary_code_buffer,
                 const MIR_Function* function,
                 const MIR_Instruction* instruction)
{
    ASSERT(instruction->definitions_count == 1);
    ASSERT(instruction->uses_count == 1);

    ASSERT(instruction->cast_kind != CAST_TRIVIAL);
    ASSERT(instruction->from_width_in_bits != 0);
    ASSERT(instruction->to_width_in_bits != 0);
    ASSERT(instruction->from_width_in_bits != instruction->to_width_in_bits);

    const MIR_Operand* destination_operand = &instruction->definitions[0];
    ASSERT(destination_operand->kind == MIR_OPERAND_VIRTUAL_REGISTER);

    const Virtual_Register* destination_virtual_register
        = &function->virtual_registers[destination_operand->virtual_register_index];

    const Index destination_register = destination_virtual_register->assigned_physical_register;
    ASSERT(destination_register != NO_REGISTER);
    ASSERT(destination_register != SPILLED_TO_STACK);

    // TODO(vlad): Remove code duplication: see SSA constant folding for TAC_CAST instructions.
    Bool result_is_signed = false;
    switch (instruction->cast_kind)
    {
        case CAST_TRIVIAL:
        {
            UNREACHABLE();
        }

        case CAST_TRUNCATE:
        {
            ASSERT(instruction->from_width_in_bits > instruction->to_width_in_bits);
            result_is_signed = instruction->to_type_is_signed;
        } break;

        case CAST_ZERO_EXTEND:
        {
            ASSERT(instruction->from_width_in_bits < instruction->to_width_in_bits);
            result_is_signed = false;
        } break;

        case CAST_SIGN_EXTEND:
        {
            ASSERT(instruction->from_width_in_bits < instruction->to_width_in_bits);
            result_is_signed = true;
        } break;
    }

    // NOTE(vlad): For truncate: destination width, for extend: source width.
    const Size extension_width = MIN(instruction->from_width_in_bits, instruction->to_width_in_bits);

    const MIR_Operand* source_operand = &instruction->uses[0];
    ASSERT(source_operand->kind == MIR_OPERAND_VIRTUAL_REGISTER);

    const Virtual_Register* source_virtual_register = &function->virtual_registers[source_operand->virtual_register_index];

    const Index source_register = source_virtual_register->assigned_physical_register;
    ASSERT(source_register != NO_REGISTER);
    ASSERT(source_register != SPILLED_TO_STACK);

    x86_64_emit_register_extension(binary_code_arena,
                                   binary_code_buffer,
                                   destination_register,
                                   source_register,
                                   extension_width,
                                   result_is_signed);
}

internal void
x86_64_emit_load(Arena* binary_code_arena,
                 Buffer* binary_code_buffer,
                 const MIR_Function* function,
                 const MIR_Instruction* instruction)
{
    ASSERT(instruction->definitions_count == 1);
    ASSERT(instruction->uses_count == 1);

    const MIR_Operand* destination = &instruction->definitions[0];
    const MIR_Operand* source = &instruction->uses[0];

    u8 source_register_number = 0;
    u32 displacement = 0;
    Size pointee_size_in_bytes = 0;
    Bool pointee_is_signed = false;

    // NOTE(vlad): Resolving where we are loading from.
    switch (source->kind)
    {
        case MIR_OPERAND_STACK_SLOT:
        {
            const MIR_Stack_Slot* stack_slot = &function->stack_slots[source->stack_slot_index];

            source_register_number = 4; // TODO(vlad): Change to the RSP register number.
            displacement = (u32)(stack_slot->offset_in_bytes);
            pointee_size_in_bytes = stack_slot->size_in_bytes;
            pointee_is_signed = stack_slot->is_signed;
        } break;

        case MIR_OPERAND_POINTER:
        {
            const MIR_Pointer_Info* info = &source->pointer_info;

            switch (info->location)
            {
                case MIR_POINTER_UNDEFINED:
                {
                    UNREACHABLE();
                } break;

                case MIR_POINTER_ON_THE_STACK:
                {
                    const MIR_Stack_Slot* stack_slot = &function->stack_slots[info->stack_slot_index];

                    source_register_number = 4; // TODO(vlad): Change to the RSP register number.
                    displacement = (u32)(stack_slot->offset_in_bytes);
                    pointee_size_in_bytes = stack_slot->size_in_bytes;
                    pointee_is_signed = stack_slot->is_signed;

                    // NOTE(vlad): Sanity check.
                    ASSERT(info->pointee_size_in_bytes == pointee_size_in_bytes);
                } break;

                case MIR_POINTER_IN_REGISTER:
                {
                    const Virtual_Register* pointer_register = &function->virtual_registers[info->virtual_register_index];

                    ASSERT(pointer_register->assigned_physical_register != NO_REGISTER);
                    ASSERT(pointer_register->assigned_physical_register != SPILLED_TO_STACK);

                    source_register_number = get_x86_64_register_number(pointer_register->assigned_physical_register);
                    displacement = 0;
                    pointee_size_in_bytes = info->pointee_size_in_bytes;
                    pointee_is_signed = info->pointee_is_signed;
                } break;
            }
        } break;

        default:
        {
            UNREACHABLE();
        } break;
    }

    ASSERT(pointee_size_in_bytes == 1
           || pointee_size_in_bytes == 2
           || pointee_size_in_bytes == 4
           || pointee_size_in_bytes == 8);

    ASSERT(destination->kind == MIR_OPERAND_VIRTUAL_REGISTER);
    const Virtual_Register* destination_register = &function->virtual_registers[destination->virtual_register_index];

    ASSERT(destination_register->assigned_physical_register != NO_REGISTER);
    ASSERT(destination_register->assigned_physical_register != SPILLED_TO_STACK);

    const u8 destination_register_number = get_x86_64_register_number(destination_register->assigned_physical_register);

    {
        x86_64_REX rex = {0};

        // NOTE(vlad): Signed values must be extended into the full 64-bit register to keep them normalized.
        if (pointee_is_signed || pointee_size_in_bytes == 8)
        {
            rex.w = true;
        }

        if (destination_register_number >= 8) // TODO(vlad): Use R8 register number here.
        {
            rex.r = true;
        }

        if (source_register_number >= 8) // TODO(vlad): Use R8 register number here.
        {
            rex.b = true;
        }

        if (x86_64_rex_byte_is_not_zero(rex))
        {
            emit_x86_64_rex_byte(binary_code_arena, binary_code_buffer, rex);
        }
    }

    switch (pointee_size_in_bytes)
    {
        case 1:
        {
            emit_byte(binary_code_arena, binary_code_buffer, 0x0F);

            const Byte opcode = (pointee_is_signed ? 0xBE : 0xB6);
            emit_byte(binary_code_arena, binary_code_buffer, opcode);
        } break;

        case 2:
        {
            emit_byte(binary_code_arena, binary_code_buffer, 0x0F);

            const Byte opcode = (pointee_is_signed ? 0xBF : 0xB7);
            emit_byte(binary_code_arena, binary_code_buffer, opcode);
        } break;

        case 4:
        {
            const Byte opcode = (pointee_is_signed ? 0x63 : 0x8B);
            emit_byte(binary_code_arena, binary_code_buffer, opcode);
        } break;

        case 8:
        {
            emit_byte(binary_code_arena, binary_code_buffer, 0x8B);
        } break;

        default:
        {
            UNREACHABLE();
        } break;
    }

    x86_64_emit_memory_operand(binary_code_arena,
                                binary_code_buffer,
                                destination_register_number,
                                source_register_number,
                                displacement);
}

internal void
x86_64_emit_store(Arena* binary_code_arena,
                  Buffer* binary_code_buffer,
                  const MIR_Function* function,
                  const MIR_Instruction* instruction)
{
    ASSERT(instruction->definitions_count == 1);
    ASSERT(instruction->uses_count == 1);

    const MIR_Operand* destination = &instruction->definitions[0];
    const MIR_Operand* source = &instruction->uses[0];

    u8 destination_register_number = 0;
    u32 displacement = 0;
    Size pointee_size_in_bytes = 0;

    // NOTE(vlad): Resolving where we are storing to.
    switch (destination->kind)
    {
        case MIR_OPERAND_STACK_SLOT:
        {
            const MIR_Stack_Slot* stack_slot = &function->stack_slots[destination->stack_slot_index];

            destination_register_number = 4; // TODO(vlad): Change to the RSP register number.
            displacement = (u32)(stack_slot->offset_in_bytes);
            pointee_size_in_bytes = stack_slot->size_in_bytes;
        } break;

        case MIR_OPERAND_POINTER:
        {
            const MIR_Pointer_Info* info = &destination->pointer_info;

            switch (info->location)
            {
                case MIR_POINTER_UNDEFINED:
                {
                    UNREACHABLE();
                } break;

                case MIR_POINTER_ON_THE_STACK:
                {
                    const MIR_Stack_Slot* stack_slot = &function->stack_slots[info->stack_slot_index];

                    destination_register_number = 4; // TODO(vlad): Change to the RSP register number.
                    displacement = (u32)(stack_slot->offset_in_bytes);
                    pointee_size_in_bytes = stack_slot->size_in_bytes;

                    // NOTE(vlad): Sanity check.
                    ASSERT(info->pointee_size_in_bytes == pointee_size_in_bytes);
                } break;

                case MIR_POINTER_IN_REGISTER:
                {
                    const Virtual_Register* pointer_register = &function->virtual_registers[info->virtual_register_index];

                    ASSERT(pointer_register->assigned_physical_register != NO_REGISTER);
                    ASSERT(pointer_register->assigned_physical_register != SPILLED_TO_STACK);

                    destination_register_number = get_x86_64_register_number(pointer_register->assigned_physical_register);
                    displacement = 0;
                    pointee_size_in_bytes = info->pointee_size_in_bytes;
                } break;
            }
        } break;

        default:
        {
            UNREACHABLE();
        } break;
    }

    ASSERT(pointee_size_in_bytes == 1
           || pointee_size_in_bytes == 2
           || pointee_size_in_bytes == 4
           || pointee_size_in_bytes == 8);

    switch (source->kind)
    {
        case MIR_OPERAND_VIRTUAL_REGISTER:
        {
            const Virtual_Register* source_register = &function->virtual_registers[source->virtual_register_index];

            ASSERT(source_register->assigned_physical_register != NO_REGISTER);
            ASSERT(source_register->assigned_physical_register != SPILLED_TO_STACK);

            const u8 source_register_number = get_x86_64_register_number(source_register->assigned_physical_register);

            // NOTE(vlad): The operand-size prefix always goes before the REX byte.
            if (pointee_size_in_bytes == 2)
            {
                emit_byte(binary_code_arena, binary_code_buffer, 0x66);
            }

            {
                x86_64_REX rex = {0};

                if (pointee_size_in_bytes == 8)
                {
                    rex.w = true;
                }

                if (destination_register_number >= 8) // TODO(vlad): Use R8 register number here.
                {
                    rex.b = true;
                }

                if (source_register_number >= 8) // TODO(vlad): Use R8 register number here.
                {
                    rex.r = true;
                }

                if (x86_64_rex_byte_is_not_zero(rex))
                {
                    emit_x86_64_rex_byte(binary_code_arena, binary_code_buffer, rex);
                }
            }

            if (pointee_size_in_bytes == 1)
            {
                emit_byte(binary_code_arena, binary_code_buffer, 0x88);
            }
            else
            {
                emit_byte(binary_code_arena, binary_code_buffer, 0x89);
            }

            x86_64_emit_memory_operand(binary_code_arena,
                                       binary_code_buffer,
                                       source_register_number,
                                       destination_register_number,
                                       displacement);
        } break;

        case MIR_OPERAND_IMMEDIATE_VALUE:
        {
            // NOTE(vlad): The operand-size prefix always goes before the REX byte.
            if (pointee_size_in_bytes == 2)
            {
                emit_byte(binary_code_arena, binary_code_buffer, 0x66);
            }

            {
                x86_64_REX rex = {0};

                if (pointee_size_in_bytes == 8)
                {
                    rex.w = true;
                }

                if (destination_register_number >= 8) // TODO(vlad): Use R8 register number here.
                {
                    rex.b = true;
                }

                if (x86_64_rex_byte_is_not_zero(rex))
                {
                    emit_x86_64_rex_byte(binary_code_arena, binary_code_buffer, rex);
                }
            }

            if (pointee_size_in_bytes == 1)
            {
                emit_byte(binary_code_arena, binary_code_buffer, 0xC6);
            }
            else
            {
                emit_byte(binary_code_arena, binary_code_buffer, 0xC7);
            }

            x86_64_emit_memory_operand(binary_code_arena,
                                       binary_code_buffer,
                                       0,
                                       destination_register_number,
                                       displacement);

            const u64 value = source->immediate_value;

            switch (pointee_size_in_bytes)
            {
                case 1:
                {
                    emit_byte(binary_code_arena, binary_code_buffer, (Byte)(value));
                } break;

                case 2:
                {
                    emit_imm16(binary_code_arena, binary_code_buffer, (u16)(value));
                } break;

                case 4:
                {
                    emit_imm32(binary_code_arena, binary_code_buffer, (u32)(value));
                } break;

                case 8:
                {
                    ASSERT(x86_fits_imm32(value));
                    emit_imm32(binary_code_arena, binary_code_buffer, (u32)(value));
                } break;

                default:
                {
                    UNREACHABLE();
                }
            }
        } break;

        default:
        {
            UNREACHABLE();
        } break;
    }
}

internal void
x86_64_emit_get_address(Arena* binary_code_arena,
                        Buffer* binary_code_buffer,
                        const MIR_Function* function,
                        const MIR_Instruction* instruction)
{
    ASSERT(instruction->definitions_count == 1);
    ASSERT(instruction->uses_count == 1);

    const MIR_Operand* destination = &instruction->definitions[0];
    const MIR_Operand* source = &instruction->uses[0];

    ASSERT(destination->kind == MIR_OPERAND_VIRTUAL_REGISTER);
    ASSERT(source->kind == MIR_OPERAND_STACK_SLOT);

    const Virtual_Register* destination_virtual_register
        = &function->virtual_registers[destination->virtual_register_index];

    const Index destination_register = destination_virtual_register->assigned_physical_register;
    ASSERT(destination_register != NO_REGISTER);
    ASSERT(destination_register != SPILLED_TO_STACK);

    const Byte destination_register_number = get_x86_64_register_number(destination_register);

    const MIR_Stack_Slot* source_stack_slot = &function->stack_slots[source->stack_slot_index];

    {
        x86_64_REX rex = {0};
        rex.w = true;

        if (destination_register >= X86_64_R8)
        {
            rex.r = true;
        }

        emit_x86_64_rex_byte(binary_code_arena, binary_code_buffer, rex);
    }

    emit_byte(binary_code_arena, binary_code_buffer, 0x8D); // NOTE(vlad): LEA opcode.

    x86_64_emit_memory_operand(binary_code_arena,
                               binary_code_buffer,
                               destination_register_number,
                               4, // FIXME(vlad): Replace this '4' with an RSP number.
                               (u32)(source_stack_slot->offset_in_bytes));
}

internal void
x86_64_emit_push_or_pop_register(Arena* binary_code_arena,
                                 Buffer* binary_code_buffer,
                                 const MIR_Function* function,
                                 const MIR_Instruction* instruction)
{
    UNUSED(function);

    ASSERT(instruction->definitions_count == 0);
    ASSERT(instruction->uses_count == 1);

    const MIR_Operand* register_operand = &instruction->uses[0];
    ASSERT(register_operand->kind == MIR_OPERAND_PHYSICAL_REGISTER);

    const Index physical_register = register_operand->physical_register;

    if (physical_register >= X86_64_R8)
    {
        x86_64_REX rex = {0};
        rex.b = true;

        emit_x86_64_rex_byte(binary_code_arena, binary_code_buffer, rex);
    }

    const Byte opcode = (instruction->opcode == MIR_PUSH_REGISTER_ON_STACK) ? 0x50 : 0x58;

    const Byte physical_register_number = get_x86_64_register_number(physical_register);
    emit_byte(binary_code_arena, binary_code_buffer, opcode + (physical_register_number & 0x07));
}

internal void
x86_64_emit_grow_or_shrink_stack(Arena* binary_code_arena,
                                 Buffer* binary_code_buffer,
                                 const MIR_Function* function,
                                 const MIR_Instruction* instruction)
{
    UNUSED(function);

    ASSERT(instruction->definitions_count == 0);
    ASSERT(instruction->uses_count == 1);

    const MIR_Operand* amount_operand = &instruction->uses[0];
    ASSERT(amount_operand->kind == MIR_OPERAND_IMMEDIATE_VALUE);

    const u64 amount = amount_operand->immediate_value;

    x86_64_REX rex = {0};
    rex.w = true;
    emit_x86_64_rex_byte(binary_code_arena, binary_code_buffer, rex);

    // NOTE(vlad): /5 => SUB (grow), /0 => ADD (shrink).
    const Byte opcode_extension = (instruction->opcode == MIR_GROW_STACK) ? 5 : 0;

    Byte modrm = 0xC0;
    modrm |= opcode_extension << 3;
    modrm |= 4; // TODO(vlad): Change to the RSP register number.

    if (x86_fits_imm8(amount))
    {
        emit_byte(binary_code_arena, binary_code_buffer, 0x83);
        emit_byte(binary_code_arena, binary_code_buffer, modrm);
        emit_byte(binary_code_arena, binary_code_buffer, (Byte)(amount));
    }
    else
    {
        ASSERT(x86_fits_imm32(amount));

        emit_byte(binary_code_arena, binary_code_buffer, 0x81);
        emit_byte(binary_code_arena, binary_code_buffer, modrm);
        emit_imm32(binary_code_arena, binary_code_buffer, (u32)(amount));
    }
}

internal void
x86_64_emit_move(Arena* binary_code_arena,
                 Buffer* binary_code_buffer,
                 const MIR_Function* function,
                 const MIR_Instruction* instruction)
{
    ASSERT(instruction->definitions_count == 1);
    ASSERT(instruction->uses_count == 1);

    const MIR_Operand* source_operand = &instruction->uses[0];
    const MIR_Operand* destination_operand = &instruction->definitions[0];

    ASSERT(destination_operand->kind == MIR_OPERAND_VIRTUAL_REGISTER);

    const Virtual_Register* destination_virtual_register
        = &function->virtual_registers[destination_operand->virtual_register_index];

    const Index destination_register = destination_virtual_register->assigned_physical_register;
    ASSERT(destination_register != NO_REGISTER);
    ASSERT(destination_register != SPILLED_TO_STACK);

    switch (source_operand->kind)
    {
        case MIR_OPERAND_NONE:
        case MIR_OPERAND_PHYSICAL_REGISTER:
        case MIR_OPERAND_BLOCK:
        case MIR_OPERAND_STACK_SLOT:
        case MIR_OPERAND_POINTER:
        {
            UNREACHABLE();
        } break;

        case MIR_OPERAND_VIRTUAL_REGISTER:
        {
            const Virtual_Register* source_virtual_register
                = &function->virtual_registers[source_operand->virtual_register_index];

            const Index source_register = source_virtual_register->assigned_physical_register;
            ASSERT(source_register != NO_REGISTER);
            ASSERT(source_register != SPILLED_TO_STACK);

            x86_64_REX rex = {0};

            // TODO(vlad): Drop the rex byte if registers are 32-bit wide.
            rex.w = true;

            if (source_register >= X86_64_R8)
            {
                rex.r = true;
            }

            if (destination_register >= X86_64_R8)
            {
                rex.b = true;
            }

            emit_x86_64_rex_byte(binary_code_arena, binary_code_buffer, rex);
            emit_byte(binary_code_arena, binary_code_buffer, 0x89);

            const Index source_register_number = get_x86_64_register_number(source_register);
            const Index destination_register_number = get_x86_64_register_number(destination_register);

            Byte modrm = 0xC0;
            modrm |= (source_register_number & 0x07) << 3;
            modrm |= (destination_register_number & 0x07);

            emit_byte(binary_code_arena, binary_code_buffer, modrm);
        } break;

        case MIR_OPERAND_IMMEDIATE_VALUE:
        {
            x86_64_REX rex = {0};

            // TODO(vlad): Implement short-constant optimization using the sign-extended 32-bit immediate
            //             value if possible.

            // TODO(vlad): Drop the rex byte if the value fits into the 32-bit non-extended register.
            rex.w = true;

            if (destination_register >= X86_64_R8)
            {
                rex.b = true;
            }

            const u64 value = source_operand->immediate_value;
            const Byte register_number = get_x86_64_register_number(destination_register);

            emit_x86_64_rex_byte(binary_code_arena, binary_code_buffer, rex);
            emit_byte(binary_code_arena, binary_code_buffer, 0xB8 + (register_number & 0x7));
            emit_imm64(binary_code_arena, binary_code_buffer, value);
        } break;
    }
}

internal void
x86_64_emit_jump(Arena* binary_code_arena,
                 Buffer* binary_code_buffer,
                 const MIR_Function* function,
                 const MIR_Instruction* instruction)
{
    UNUSED(function);

    ASSERT(instruction->definitions_count == 0);
    ASSERT(instruction->uses_count == 1);

    const MIR_Operand* destination_operand = &instruction->uses[0];
    ASSERT(destination_operand->kind == MIR_OPERAND_BLOCK);

    const Size JMP_INSTRUCTION_SIZE = 5;

    const MIR_Block* destination_block = destination_operand->block;

    // NOTE(vlad): These offsets can be equal to zero during the prepass.
    const Size destination_offset = destination_block->offset_from_the_function_start;
    const Size current_offset = binary_code_buffer->bytes_count;

    // TODO(vlad): Implement the near-jump optimization when the relative offset fits into the imm8.
    // NOTE(vlad): We can do the arithmetic in u32 because it does not matter bitwise.
    const u32 relative_offset = (u32)(destination_offset - (current_offset + JMP_INSTRUCTION_SIZE));

    emit_byte(binary_code_arena, binary_code_buffer, 0xE9);
    emit_imm32(binary_code_arena, binary_code_buffer, relative_offset);
}

internal void
x86_64_emit_jump_if_false(Arena* binary_code_arena,
                          Buffer* binary_code_buffer,
                          const MIR_Function* function,
                          const MIR_Instruction* instruction)
{
    ASSERT(instruction->definitions_count == 0);
    ASSERT(instruction->uses_count == 2);

    const MIR_Operand* condition_operand = &instruction->uses[0];
    const MIR_Operand* destination_operand = &instruction->uses[1];

    ASSERT(condition_operand->kind == MIR_OPERAND_VIRTUAL_REGISTER);
    ASSERT(destination_operand->kind == MIR_OPERAND_BLOCK);

    // NOTE(vlad): Emitting test instruction.
    {
        const Virtual_Register* condition_virtual_register
            = &function->virtual_registers[condition_operand->virtual_register_index];

        const Index condition_register = condition_virtual_register->assigned_physical_register;
        ASSERT(condition_register != NO_REGISTER);
        ASSERT(condition_register != SPILLED_TO_STACK);

        x86_64_REX rex = {0};
        if (condition_register >= X86_64_R8)
        {
            rex.r = true;
            rex.b = true;
        }

        emit_x86_64_rex_byte(binary_code_arena, binary_code_buffer, rex);
        emit_byte(binary_code_arena, binary_code_buffer, 0x85);

        const Byte condition_register_number = get_x86_64_register_number(condition_register);

        Byte modrm = 0xC0;
        modrm |= (condition_register_number & 0x07) << 3;
        modrm |= (condition_register_number & 0x07);

        emit_byte(binary_code_arena, binary_code_buffer, modrm);
    }

    // NOTE(vlad): Emitting Jcc instruction.
    {
        const Size JCC_INSTRUCTION_SIZE = 6;

        const MIR_Block* destination_block = destination_operand->block;

        // NOTE(vlad): These offsets can be equal to zero during the prepass.
        const Size destination_offset = destination_block->offset_from_the_function_start;
        const Size current_offset = binary_code_buffer->bytes_count;

        // TODO(vlad): Implement the near-jump optimization when the relative offset fits into the imm8.
        // NOTE(vlad): We can do the arithmetic in u32 because it does not matter bitwise.
        const u32 relative_offset = (u32)(destination_offset - (current_offset + JCC_INSTRUCTION_SIZE));

        const x86_Condition_Code condition_code = COMPARISON_KIND_TO_X86_CC[COMPARISON_EQUAL];

        emit_byte(binary_code_arena, binary_code_buffer, 0x0F);
        emit_byte(binary_code_arena, binary_code_buffer, 0x80 + (Byte)(condition_code));
        emit_imm32(binary_code_arena, binary_code_buffer, relative_offset);
    }
}

internal Bool
x86_64_emit_call(const Compilation_Context* context,
                 Arena* binary_code_arena,
                 Buffer* binary_code_buffer,
                 const MIR_Function* function,
                 const MIR_Instruction* instruction,
                 MIR_Relocation* out_relocation)
{
    ASSERT(instruction->definitions_count == 0);
    ASSERT(instruction->uses_count == 0);

    const Size current_offset = binary_code_buffer->bytes_count;
    const Size call_site_offset = function->offset_of_code_in_the_text_section + current_offset;

    if (instruction->is_a_foreign_function)
    {
        MIR_Relocation relocation = {0};
        relocation.offset_of_displacement_in_the_text_section = call_site_offset + 1; // NOTE(vlad): Skipping the call opcode.
        relocation.foreign_function_symbol_id = instruction->foreign_function_symbol_id;

        *out_relocation = relocation;

        emit_byte(binary_code_arena, binary_code_buffer, 0xE8);
        emit_imm32(binary_code_arena, binary_code_buffer, 0);

        return true;
    }
    else
    {
        const Tac_Function_Label_Id callee_function_label_id = instruction->function_label_id;

        // NOTE(vlad): TAC function indices start with 1.
        const MIR_Function* callee_function = &context->mir.functions[callee_function_label_id.index - 1];

        const Size CALL_INSTRUCTION_SIZE = 5;

        // NOTE(vlad): We can do the arithmetic in u32 because it does not matter bitwise.
        const u32 callee_relative_offset = (u32)(callee_function->offset_of_code_in_the_text_section
                                                 - (call_site_offset + CALL_INSTRUCTION_SIZE));

        emit_byte(binary_code_arena, binary_code_buffer, 0xE8);
        emit_imm32(binary_code_arena, binary_code_buffer, callee_relative_offset);

        return false;
    }
}

internal void
x86_64_emit_return(Arena* binary_code_arena,
                   Buffer* binary_code_buffer,
                   const MIR_Function* function,
                   const MIR_Instruction* instruction)
{
    UNUSED(function);

    ASSERT(instruction->definitions_count == 0);
    ASSERT(instruction->uses_count == 0);

    emit_byte(binary_code_arena, binary_code_buffer, 0xC3);
}

internal void
emit_binary_code(Compilation_Context* context)
{
    MIR* mir = &context->mir;

    ASSERT(context->target_architecture == TARGET_ARCH_X86_64);

    // NOTE(vlad): Calculating each function's size and the offset in the .text section.
    {
        // NOTE(vlad): We will reuse the emitting code to calculate instructions' size in bytes.
        Arena* scratch_arena = context->scratch_arena;
        Buffer scratch_buffer = {0};

        Size current_text_section_offset = 0;

        for (Index function_index = 0;
             function_index < mir->functions_count;
             ++function_index)
        {
            MIR_Function* function = &mir->functions[function_index];
            function->offset_of_code_in_the_text_section = current_text_section_offset;

            ASSERT(function->blocks_layout_computed);

            const MIR_Blocks_Layout* layout = &function->blocks_layout;

            // NOTE(vlad): Computing blocks' offsets.
            {
                Size current_offset_of_block_in_function = 0;

                for (Index block_index = 0;
                     block_index < layout->blocks_count;
                     ++block_index)
                {
                    MIR_Block* block = layout->blocks[block_index];
                    block->offset_from_the_function_start = current_offset_of_block_in_function;

                    for (MIR_Instruction* instruction = block->first_instruction;
                         instruction != NULL;
                         instruction = instruction->next_instruction)
                    {
                        switch (instruction->opcode)
                        {
                            case MIR_UNDEFINED:
                            case MIR_NOP:
                            case MIR_PHI:
                            case MIR_GET_PARAMETER:
                            {
                                UNREACHABLE();
                            } break;

                            case MIR_ADD:
                            case MIR_SUBTRACT:
                            {
                                x86_64_emit_add_or_subtract(scratch_arena, &scratch_buffer, function, instruction);
                            } break;

                            case MIR_MULTIPLY:
                            {
                                x86_64_emit_multiply(scratch_arena, &scratch_buffer, function, instruction);
                            } break;

                            case MIR_DIVIDE:
                            {
                                FAIL("[MIR] DIVIDE instruction is not supported yet.");
                            } break;

                            case MIR_NEGATE:
                            {
                                x86_64_emit_negate(scratch_arena, &scratch_buffer, function, instruction);
                            } break;

                            case MIR_COMPARE:
                            {
                                x86_64_emit_compare(scratch_arena, &scratch_buffer, function, instruction);
                            } break;

                            case MIR_CAST:
                            {
                                x86_64_emit_cast(scratch_arena, &scratch_buffer, function, instruction);
                            } break;

                            case MIR_LOAD:
                            {
                                x86_64_emit_load(scratch_arena, &scratch_buffer, function, instruction);
                            } break;

                            case MIR_STORE:
                            {
                                x86_64_emit_store(scratch_arena, &scratch_buffer, function, instruction);
                            } break;

                            case MIR_GET_ADDRESS:
                            {
                                x86_64_emit_get_address(scratch_arena, &scratch_buffer, function, instruction);
                            } break;

                            case MIR_PUSH_REGISTER_ON_STACK:
                            case MIR_POP_REGISTER_FROM_STACK:
                            {
                                x86_64_emit_push_or_pop_register(scratch_arena,
                                                                 &scratch_buffer,
                                                                 function,
                                                                 instruction);
                            } break;

                            case MIR_GROW_STACK:
                            case MIR_SHRINK_STACK:
                            {
                                x86_64_emit_grow_or_shrink_stack(scratch_arena,
                                                                 &scratch_buffer,
                                                                 function,
                                                                 instruction);
                            } break;

                            case MIR_MOVE:
                            {
                                x86_64_emit_move(scratch_arena, &scratch_buffer, function, instruction);
                            } break;

                            case MIR_JUMP:
                            {
                                x86_64_emit_jump(scratch_arena, &scratch_buffer, function, instruction);
                            } break;

                            case MIR_JUMP_IF_FALSE:
                            {
                                x86_64_emit_jump_if_false(scratch_arena, &scratch_buffer, function, instruction);
                            } break;

                            case MIR_CALL:
                            {
                                MIR_Relocation relocation = {0};

                                x86_64_emit_call(context,
                                                 scratch_arena,
                                                 &scratch_buffer,
                                                 function,
                                                 instruction,
                                                 &relocation);
                            } break;

                            case MIR_RETURN:
                            {
                                x86_64_emit_return(scratch_arena,
                                                   &scratch_buffer,
                                                   function,
                                                   instruction);
                            } break;
                        }

                        instruction->binary_code_size = scratch_buffer.bytes_count;
                        current_offset_of_block_in_function += instruction->binary_code_size;

                        scratch_buffer.bytes_count = 0;
                    }
                }

                current_text_section_offset += current_offset_of_block_in_function;
            }
        }
    }

    for (Index function_index = 0;
         function_index < mir->functions_count;
         ++function_index)
    {
        MIR_Function* function = &mir->functions[function_index];

        ASSERT(function->blocks_layout_computed);

        const MIR_Blocks_Layout* layout = &function->blocks_layout;

        for (Index block_index = 0;
             block_index < layout->blocks_count;
             ++block_index)
        {
            const MIR_Block* block = layout->blocks[block_index];

            for (const MIR_Instruction* instruction = block->first_instruction;
                 instruction != NULL;
                 instruction = instruction->next_instruction)
            {
                const Size binary_code_offset_before_instruction = function->binary_code_buffer.bytes_count;

                switch (instruction->opcode)
                {
                    case MIR_UNDEFINED:
                    case MIR_NOP:
                    case MIR_PHI:
                    case MIR_GET_PARAMETER:
                    {
                        UNREACHABLE();
                    } break;

                    case MIR_ADD:
                    case MIR_SUBTRACT:
                    {
                        x86_64_emit_add_or_subtract(context->binary_code_arena,
                                                    &function->binary_code_buffer,
                                                    function,
                                                    instruction);
                    } break;

                    case MIR_MULTIPLY:
                    {
                        x86_64_emit_multiply(context->binary_code_arena,
                                             &function->binary_code_buffer,
                                             function,
                                             instruction);
                    } break;

                    case MIR_DIVIDE:
                    {
                        FAIL("[MIR] DIVIDE instruction is not supported yet.");
                    } break;

                    case MIR_NEGATE:
                    {
                        x86_64_emit_negate(context->binary_code_arena,
                                           &function->binary_code_buffer,
                                           function,
                                           instruction);
                    } break;

                    case MIR_COMPARE:
                    {
                        x86_64_emit_compare(context->binary_code_arena,
                                            &function->binary_code_buffer,
                                            function,
                                            instruction);
                    } break;

                    case MIR_CAST:
                    {
                        x86_64_emit_cast(context->binary_code_arena,
                                         &function->binary_code_buffer,
                                         function,
                                         instruction);
                    } break;

                    case MIR_LOAD:
                    {
                        x86_64_emit_load(context->binary_code_arena,
                                         &function->binary_code_buffer,
                                         function,
                                         instruction);
                    } break;

                    case MIR_STORE:
                    {
                        x86_64_emit_store(context->binary_code_arena,
                                          &function->binary_code_buffer,
                                          function,
                                          instruction);
                    } break;

                    case MIR_GET_ADDRESS:
                    {
                        x86_64_emit_get_address(context->binary_code_arena,
                                                &function->binary_code_buffer,
                                                function,
                                                instruction);
                    } break;

                    case MIR_PUSH_REGISTER_ON_STACK:
                    case MIR_POP_REGISTER_FROM_STACK:
                    {
                        x86_64_emit_push_or_pop_register(context->binary_code_arena,
                                                         &function->binary_code_buffer,
                                                         function,
                                                         instruction);
                    } break;

                    case MIR_GROW_STACK:
                    case MIR_SHRINK_STACK:
                    {
                        x86_64_emit_grow_or_shrink_stack(context->binary_code_arena,
                                                         &function->binary_code_buffer,
                                                         function,
                                                         instruction);
                    } break;

                    case MIR_MOVE:
                    {
                        x86_64_emit_move(context->binary_code_arena,
                                         &function->binary_code_buffer,
                                         function,
                                         instruction);
                    } break;

                    case MIR_JUMP:
                    {
                        x86_64_emit_jump(context->binary_code_arena,
                                         &function->binary_code_buffer,
                                         function,
                                         instruction);
                    } break;

                    case MIR_JUMP_IF_FALSE:
                    {
                        x86_64_emit_jump_if_false(context->binary_code_arena,
                                                  &function->binary_code_buffer,
                                                  function,
                                                  instruction);
                    } break;

                    case MIR_CALL:
                    {
                        MIR_Relocation relocation = {0};

                        const Bool should_emit_relocation = x86_64_emit_call(context,
                                                                             context->binary_code_arena,
                                                                             &function->binary_code_buffer,
                                                                             function,
                                                                             instruction,
                                                                             &relocation);

                        if (should_emit_relocation)
                        {
                            append_array(context->relocations_arena,
                                         function->relocations,
                                         MIR_Relocation,
                                         relocation);
                        }
                    } break;

                    case MIR_RETURN:
                    {
                        x86_64_emit_return(context->binary_code_arena,
                                           &function->binary_code_buffer,
                                           function,
                                           instruction);
                    } break;
                }

                // NOTE(vlad): Sanity check: testing that the prepass correctly determined the size of instructions.
                {
                    const Size binary_code_offset_after_instruction = function->binary_code_buffer.bytes_count;
                    const Size emitted_instruction_size = binary_code_offset_after_instruction - binary_code_offset_before_instruction;

                    ASSERT(emitted_instruction_size != 0);
                    ASSERT(emitted_instruction_size == instruction->binary_code_size);
                }
            }
        }
    }
}
