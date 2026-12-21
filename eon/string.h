#pragma once

#include <eon/build_info.h>
#include <eon/common.h>
#include <eon/containers.h>
#include <eon/string_declarations.h>

#include <eon/compiler/attributes.h>

enum
{
    DIGIT_SEPARATOR_SYMBOL = '_',
};

internal inline Bool
is_ascii_letter(const char c)
{
    return ('a' <= c && c <= 'z') || ('A' <= c && c <= 'Z');
}

internal inline Bool
is_ascii_digit(const char c)
{
    return ('0' <= c && c <= '9');
}

internal inline Bool
is_ascii_hexadecimal_digit(const char c)
{
    return ('0' <= c && c <= '9')
        || ('a' <= c && c <= 'f')
        || ('A' <= c && c <= 'F');
}

internal inline Size
c_string_length(const char* c_string)
{
    if (c_string == NULL)
    {
        return 0;
    }

    Size length = 0;
    while (c_string[length] != '\0')
    {
        ++length;
    }

    return length;
}

struct Arena;

maybe_unused internal char* to_c_string(struct Arena* arena, const String_View string_view);

// NOTE(vlad): We cannot move these functions to 'string.c' because they must be visible
//             from the 'string_view()'s call site.
internal inline String_View INTERNAL_string_view_passthrough(const String_View string_view);
internal inline String_View INTERNAL_c_string_view(const char* const c_string);
internal inline String_View INTERNAL_string_view_from_string(const String string);
#define string_view(arg)                              \
    _Generic(                                         \
        (arg),                                        \
        char*: INTERNAL_c_string_view,                \
        const char*: INTERNAL_c_string_view,          \
        String: INTERNAL_string_view_from_string,     \
        String_View: INTERNAL_string_view_passthrough \
    )((arg))

internal s32 compare_strings(const String_View lhs, const String_View rhs);
internal Bool strings_are_equal_impl(const String_View lhs, const String_View rhs);
#define strings_are_equal(lhs, rhs) strings_are_equal_impl(string_view(lhs), string_view(rhs))

internal inline String repeat_char(struct Arena* const arena, const char char_to_repeat, const Size times_to_repeat);
internal String copy_string(struct Arena* const arena, const String_View string_to_copy);

internal void reverse_string(String string);

internal inline String_View get_substring(const String_View string_view, const Index from, const Size length);
internal inline void chop_string_suffix(String_View* string_view, const Size suffix_length);

// TODO(vlad): Use '_Generic' to overload 'Bool' and 'Bool8'?
#define BOOL_TO_STRING(value) string_view(((value) ? "true" : "false"))

struct String_Builder
{
    struct Arena* data_arena;
    array(char, data);
};
typedef struct String_Builder String_Builder;

maybe_unused internal void create_string_builder(String_Builder* builder, struct Arena* arena);
maybe_unused internal void append_string_impl(String_Builder* builder, const String_View string_view);
maybe_unused internal inline String_View string_builder_to_string(String_Builder* builder);

#define append_string(builder, argument) append_string_impl(builder, string_view(argument))

enum Number_Base
{
    NUMBER_BASE_BINARY = 2,
    NUMBER_BASE_DECIMAL = 10,
    NUMBER_BASE_HEXADECIMAL = 16,
};
typedef enum Number_Base Number_Base;

// TODO(vlad): Make these functions internal and use _Generic-based macro instead.
#define DECLARE_NUMBER_TO_STRING_INPLACE_FUNCTION(Integer_Type, ...)    \
    internal void Integer_Type##_to_string_inplace(String* string,      \
                                                   Integer_Type number, \
                                                   const Number_Base base);
#define DECLARE_STRING_TO_NUMBER_FUNCTION(Integer_Type, ...)            \
    maybe_unused internal Bool INTERNAL_parse_##Integer_Type(const String_View string, \
                                                             Integer_Type* out_integer);

FOR_EACH_INTEGER_TYPE(DECLARE_NUMBER_TO_STRING_INPLACE_FUNCTION)
FOR_EACH_INTEGER_TYPE(DECLARE_STRING_TO_NUMBER_FUNCTION)

#undef DECLARE_TO_STRING_INPLACE_FUNCTION_FOR_INTEGER
#undef DECLARE_STRING_TO_NUMBER_FUNCTION

#define DECLARE_PARSE_INTEGER_OVERLOAD(Integer_Type, ...)       \
    Integer_Type*: INTERNAL_parse_##Integer_Type,
#define parse_integer(string, out_integer)                              \
    _Generic((out_integer),                                             \
                 FOR_EACH_INTEGER_TYPE(DECLARE_PARSE_INTEGER_OVERLOAD)  \
                 default: "Integer expected"                            \
             )(string_view(string), out_integer)
// NOTE(vlad): We cannot #undef 'DECLARE_PARSE_INTEGER_OVERLOAD' macro here
//             because it will be needed upon calling 'parse_integer'.

#define DECLARE_PARSE_FLOAT_FUNCTION(Float_Type, ...)                   \
    maybe_unused internal Bool INTERNAL_parse_##Float_Type(const String_View string, \
                                                           Float_Type* out_float);
FOR_EACH_FLOAT_TYPE(DECLARE_PARSE_FLOAT_FUNCTION)
#undef DECLARE_PARSE_FLOAT_FUNCTION

#define DECLARE_PARSE_FLOAT_OVERLOAD(Float_Type, ...)   \
    Float_Type*: INTERNAL_parse_##Float_Type,
#define parse_float(string, out_float)                                  \
    _Generic((out_float),                                               \
                 FOR_EACH_FLOAT_TYPE(DECLARE_PARSE_FLOAT_OVERLOAD)      \
                 default: "Float expected"                              \
             )(string_view(string), out_float)
// NOTE(vlad): We cannot #undef 'DECLARE_PARSE_FLOAT_OVERLOAD' macro here
//             because it will be needed upon calling 'parse_float'.

enum Format_Type_Tag
{
    TYPE_TAG_STRING_VIEW,

    TYPE_TAG_POINTER,

    TYPE_TAG_char,

    TYPE_TAG_f32,
    TYPE_TAG_f64,

#define DECLARE_INTEGER_TYPE_TAG(Integer_Type, ...) TYPE_TAG_##Integer_Type,
    FOR_EACH_INTEGER_TYPE(DECLARE_INTEGER_TYPE_TAG)
#undef DECLARE_INTEGER_TYPE_TAG
};
typedef enum Format_Type_Tag Format_Type_Tag;

struct Format_Type_Info
{
    Format_Type_Tag tag;
    Size max_size_in_bytes;

    union
    {
        String_View string_view;

        const void* pointer;

        char char_value;
        f32 f32_value;
        f64 f64_value;

#define DECLARE_INTEGER_VALUE(Integer_Type, ...) Integer_Type Integer_Type##_value;
        FOR_EACH_INTEGER_TYPE(DECLARE_INTEGER_VALUE)
#undef DECLARE_INTEGER_VALUE
    } argument;
};
typedef struct Format_Type_Info Format_Type_Info;

// NOTE(vlad): We cannot move these functions to 'string.c' because they must be visible
//             from the 'format_string()'s call site.
internal inline Format_Type_Info INTERNAL_format_tag_string(const String string);
internal inline Format_Type_Info INTERNAL_format_tag_string_view(const String_View string);
internal inline Format_Type_Info INTERNAL_format_tag_c_string(const char* pointer);

internal inline Format_Type_Info INTERNAL_format_pointer(const void* string);

internal inline Format_Type_Info INTERNAL_format_tag_char(const char c);

internal inline Format_Type_Info INTERNAL_format_tag_f32(const f32 number);
internal inline Format_Type_Info INTERNAL_format_tag_f64(const f64 number);

#define DECLARE_FORMAT_TAG_FOR_INTEGER(Integer_Type, ...)               \
    internal inline Format_Type_Info INTERNAL_format_tag_##Integer_Type(Integer_Type number);
FOR_EACH_INTEGER_TYPE(DECLARE_FORMAT_TAG_FOR_INTEGER)
#undef DECLARE_FORMAT_TAG_FOR_INTEGER

// TODO(vlad): Change the return type to 'String_View'?
internal String format_string_impl(struct Arena* const arena,
                                   const String_View format,
                                   const Size number_of_arguments,
                                   ...);

#define DECLARE_GENERIC_OVERLOAD_FOR_INTEGER(Integer_Type, ...) \
    Integer_Type: INTERNAL_format_tag_##Integer_Type,

#define FORMAT_GET_TYPE_INFO(arg)                                   \
    , /* NOTE(vlad): This comma is crucial. */                      \
    _Generic(                                                       \
        (arg),                                                      \
                                                                    \
        FOR_EACH_INTEGER_TYPE(DECLARE_GENERIC_OVERLOAD_FOR_INTEGER) \
                                                                    \
        char: INTERNAL_format_tag_char,                             \
                                                                    \
        char*: INTERNAL_format_tag_c_string,                        \
        const char*: INTERNAL_format_tag_c_string,                  \
                                                                    \
        void*: INTERNAL_format_pointer,                             \
                                                                    \
        f32: INTERNAL_format_tag_f32,                               \
        f64: INTERNAL_format_tag_f64,                               \
                                                                    \
        String: INTERNAL_format_tag_string,                         \
        String_View: INTERNAL_format_tag_string_view                \
    )((arg))

// NOTE(vlad): We cannot #undef 'DECLARE_GENERIC_OVERLOAD_FOR_INTEGER' macro here
//             because it will be used upon calling 'format_string'.

#define format_string(arena, format, ...)                               \
    format_string_impl(arena,                                           \
                       string_view(format),                             \
                       NUMBER_OF_ARGS(__VA_ARGS__) /* NOTE(vlad): Comma is intentionally omitted */ \
                       FOR_EACH(FORMAT_GET_TYPE_INFO, __VA_ARGS__))

typedef u64 (*Hash_Function)(const String_View string_view);

internal inline u64
fnv_1a_hash(const String_View string_view)
{
    // @ref: https://en.wikipedia.org/wiki/Fowler%E2%80%93Noll%E2%80%93Vo_hash_function#FNV_hash_parameters
    const u64 FVN_OFFSET_BASIS = 14695981039346656037u;
    const u64 FVN_PRIME = 1099511628211u;

    u64 result = FVN_OFFSET_BASIS;

    for (Index i = 0;
         i < string_view.length;
         ++i)
    {
        result ^= (Byte)(string_view.data[i]);
        result *= FVN_PRIME;
    }

    return result;
}

enum Hash_Table_Slot_State
{
    HASH_TABLE_SLOT_EMPTY = 0,
    HASH_TABLE_SLOT_TAKEN,
    HASH_TABLE_SLOT_DELETED,
};
typedef enum Hash_Table_Slot_State Hash_Table_Slot_State;

struct Hash_Table_Slot
{
    Hash_Table_Slot_State state;

    String_View key;
    String_View value;
};
typedef struct Hash_Table_Slot Hash_Table_Slot;

struct Hash_Table
{
    struct Arena* arena;
    Hash_Function hash;

    Hash_Table_Slot* slots;
    Size slots_count;

    Size elements_count;
};
typedef struct Hash_Table Hash_Table;

maybe_unused internal inline Hash_Table create_hash_table(struct Arena* arena, const Size initial_slots_count);
maybe_unused internal Bool hash_table_insert(Hash_Table* table, const String_View key, const String_View value);
maybe_unused internal Bool hash_table_get_value(Hash_Table* table, const String_View key, String_View* out_value);
maybe_unused internal Bool hash_table_delete(Hash_Table* table, const String_View key);
