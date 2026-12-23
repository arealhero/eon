#pragma once

#include <eon/types.h>
#include <eon/memory.h>

typedef u64 (*Hash_Function)(const void* data, const Size size_in_bytes);
typedef Bool (*Equals_Function)(const void* lhs, const void* rhs);

enum Hash_Table_Slot_State
{
    HASH_TABLE_SLOT_EMPTY = 0,
    HASH_TABLE_SLOT_TAKEN,
    HASH_TABLE_SLOT_DELETED,
};
typedef enum Hash_Table_Slot_State Hash_Table_Slot_State;

struct Hash_Table_Slot_Header
{
    Hash_Table_Slot_State state;
};
typedef struct Hash_Table_Slot_Header Hash_Table_Slot_Header;

struct Hash_Table
{
    struct Arena* arena;

    Hash_Function hash;
    Equals_Function keys_are_equal;

    Size key_size_in_bytes;
    Size value_size_in_bytes;

    Byte* slots;
    Size slots_count;

    Size elements_count;
};
typedef struct Hash_Table Hash_Table;

// maybe_unused internal inline Hash_Table create_hash_table(struct Arena* arena, const Size initial_slots_count);
// maybe_unused internal Bool hash_table_insert(Hash_Table* table, const String_View key, const String_View value);
// maybe_unused internal Bool hash_table_get_value(Hash_Table* table, const String_View key, String_View* out_value);
// maybe_unused internal Bool hash_table_delete(Hash_Table* table, const String_View key);

internal inline u64
fnv_1a_hash(const void* raw_data, const Size size_in_bytes)
{
    // @ref: https://en.wikipedia.org/wiki/Fowler%E2%80%93Noll%E2%80%93Vo_hash_function#FNV_hash_parameters
    const u64 FVN_OFFSET_BASIS = 14695981039346656037u;
    const u64 FVN_PRIME = 1099511628211u;

    u64 result = FVN_OFFSET_BASIS;

    const Byte* data = as_bytes(raw_data);
    for (Index i = 0;
         i < size_in_bytes;
         ++i)
    {
        result ^= data[i];
        result *= FVN_PRIME;
    }

    return result;
}

#define create_hash_table(arena, Key_Type, Value_Type, keys_are_equal, initial_slots_count) \
    INTERNAL_create_hash_table((arena), size_of(Key_Type), size_of(Value_Type), (keys_are_equal), (initial_slots_count))

#define hash_table_insert(table, key, value) \
    INTERNAL_hash_table_insert((table), as_bytes_view(key), as_bytes_view(value))

#define hash_table_get_value(table, key) \
    (void*)(INTERNAL_hash_table_get_value((table), as_bytes_view(key)))

#define hash_table_delete(table, key) \
    INTERNAL_hash_table_delete((table), as_bytes_view(key))

internal inline Hash_Table INTERNAL_create_hash_table(Arena* arena,
                                                      const Size key_size_in_bytes,
                                                      const Size value_size_in_bytes,
                                                      const Equals_Function keys_are_equal,
                                                      const Size initial_slots_count);

internal inline Bool INTERNAL_hash_table_insert(Hash_Table* table,
                                                const Bytes_View key,
                                                const Bytes_View value);

internal Byte* INTERNAL_hash_table_get_value(Hash_Table* table, const Bytes_View key);

internal Bool INTERNAL_hash_table_delete(Hash_Table* table, const Bytes_View key);
