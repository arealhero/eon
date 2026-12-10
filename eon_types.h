#pragma once

#include <eon/types.h>
#include <eon/memory.h>

#include "eon_forward_declarations.h"

enum Type_Kind
{
    TYPE_UNDEFINED = 0,

    TYPE_INVALID,

    TYPE_VOID,

    TYPE_VARIABLE, // NOTE(vlad): Think of it as a variable in an equation,
                   //             but the type system's "equation" is a set
                   //             of constraints that must be fulfilled.
    TYPE_NUMBER_VARIABLE,

    TYPE_INTEGER,
    TYPE_FLOAT,
    TYPE_BOOLEAN,

    TYPE_POINTER,
    TYPE_FUNCTION,

    TYPE_KIND_COUNT,

    // TYPE_STRUCT, // TODO(vlad): Rename to something like 'USER_DEFINED_TYPE'?
    // TYPE_ENUMERATION,
};
typedef enum Type_Kind Type_Kind;

struct Integer_Type_Info
{
    Size width_in_bits;
    Bool is_signed;
};
typedef struct Integer_Type_Info Integer_Type_Info;

struct Float_Type_Info
{
    Size width_in_bits;
};
typedef struct Float_Type_Info Float_Type_Info;

struct Pointer_Type_Info
{
    Type_Id points_to_type_id;
    Bool pointee_is_mutable;
};
typedef struct Pointer_Type_Info Pointer_Type_Info;

struct Function_Type_Info
{
    array_view(Type_Id, parameter_type_ids);

    Type_Id return_type_id;
};
typedef struct Function_Type_Info Function_Type_Info;

enum Sign_Constraint
{
    // TODO(vlad): Rename these to SIGN_CONSTRAINT_*.
    SIGN_CONSTRAINT_NONE = 0,
    SIGN_CONSTRAINT_SIGNED,
    SIGN_CONSTRAINT_UNSIGNED,
};
typedef enum Sign_Constraint Sign_Constraint;

struct Number_Constraints
{
    Bool must_be_a_floating_point_number;
    Sign_Constraint sign_constraint;
    Index min_bit_width;
    u64 integer_value;
    Bool value_is_negative;
};
typedef struct Number_Constraints Number_Constraints;

enum Cast_Kind
{
    CAST_TRIVIAL,
    CAST_TRUNCATE,
    CAST_ZERO_EXTEND,
    CAST_SIGN_EXTEND,

    // TODO(vlad): Add floating-point cast kinds.
};
typedef enum Cast_Kind Cast_Kind;

// NOTE(vlad): Type is a node in a disjoint-set.
struct Type
{
    Type_Kind kind;
    Type_Id parent_type_id;

    union
    {
        // NOTE(vlad): For 'TYPE_NUMBER_VARIABLE'.
        struct
        {
            Number_Constraints number_constraints;
        };

        // NOTE(vlad): For 'TYPE_INTEGER'.
        struct
        {
            Integer_Type_Info integer_info;
        };

        // NOTE(vlad): For 'TYPE_FLOAT'.
        struct
        {
            Float_Type_Info float_info;
        };

        // NOTE(vlad): For 'TYPE_POINTER'.
        struct
        {
            Pointer_Type_Info pointer_info;
        };

        // NOTE(vlad): For 'TYPE_FUNCTION'.
        struct
        {
            Function_Type_Info function_info;
        };
    };
};
typedef struct Type Type;

maybe_unused internal inline Bool type_id_is_defined(const Type_Id type_id);
maybe_unused internal inline Bool type_id_is_undefined(const Type_Id type_id);

maybe_unused internal inline Bool type_id_is_valid(struct Compilation_Context* context, const Type_Id type_id);
maybe_unused internal inline Bool type_id_is_invalid(struct Compilation_Context* context, const Type_Id type_id);

maybe_unused internal void resolve_and_validate_types(struct Compilation_Context* context);

maybe_unused internal String_View convert_type_to_string(Arena* arena,
                                                         struct Compilation_Context* context,
                                                         const Type_Id type_id);

maybe_unused internal inline Type_Id get_void_type_id(struct Compilation_Context* context);
maybe_unused internal inline Type_Id get_boolean_type_id(struct Compilation_Context* context);

maybe_unused internal inline void set_the_most_suitable_type_for_number_variable(struct Compilation_Context* context,
                                                                                 const Type_Id type_id);

maybe_unused internal Cast_Kind classify_cast(struct Compilation_Context* context,
                                              const Type_Id from_type_id,
                                              const Type_Id to_type_id);

maybe_unused internal Size get_type_size_in_bytes(struct Compilation_Context* context, const Type_Id type_id);
