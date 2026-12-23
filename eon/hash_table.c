#include "hash_table.h"

// TODO(vlad): Align each slot.
internal inline Size
get_hash_table_slot_size(const Hash_Table* table)
{
    return size_of(Hash_Table_Slot_Header) + table->key_size_in_bytes + table->value_size_in_bytes;
}

internal inline Hash_Table
INTERNAL_create_hash_table(Arena* arena,
                           const Size key_size_in_bytes,
                           const Size value_size_in_bytes,
                           const Hash_Function hash,
                           const Equals_Function keys_are_equal,
                           const Size initial_slots_count)
{
    ASSERT(initial_slots_count > 0);

    Hash_Table table = {0};
    table.arena = arena;
    table.hash = hash;
    table.keys_are_equal = keys_are_equal;
    table.key_size_in_bytes = key_size_in_bytes;
    table.value_size_in_bytes = value_size_in_bytes;

    table.slots = arena_push(arena, initial_slots_count * get_hash_table_slot_size(&table));
    table.slots_count = initial_slots_count;

    return table;
}

struct Hash_Table_Slot_View
{
    Hash_Table_Slot_Header* header;

    Byte* key;
    Size key_size_in_bytes;

    Byte* value;
    Size value_size_in_bytes;
};
typedef struct Hash_Table_Slot_View Hash_Table_Slot_View;

internal inline Hash_Table_Slot_View
get_slot_by_index(Byte* slots,
                  const Size slot_size,
                  const Size key_size_in_bytes,
                  const Size value_size_in_bytes,
                  const Index index)
{
    Hash_Table_Slot_View slot = {0};
    slot.header = (Hash_Table_Slot_Header*)((slots + slot_size * index));

    slot.key = as_bytes(slot.header + 1);
    slot.key_size_in_bytes = key_size_in_bytes;

    slot.value = slot.key + slot.key_size_in_bytes;
    slot.value_size_in_bytes = value_size_in_bytes;

    return slot;
}

internal inline Hash_Table_Slot_View
get_hash_table_slot_by_index(Hash_Table* table, const Index index)
{
    const Size slot_size = get_hash_table_slot_size(table);
    return get_slot_by_index(table->slots,
                             slot_size,
                             table->key_size_in_bytes,
                             table->value_size_in_bytes,
                             index);
}

internal inline void
resize_hash_table(Hash_Table* table)
{
    Byte* old_slots = table->slots;
    const Size old_slots_count = table->slots_count;

    table->slots_count *= 2;
    table->slots = arena_push(table->arena, table->slots_count * get_hash_table_slot_size(table));
    table->elements_count = 0;

    const Size slot_size = get_hash_table_slot_size(table);

    // NOTE(vlad): Reinserting old elements.
    for (Index slot_index = 0;
         slot_index < old_slots_count;
         ++slot_index)
    {
        const Hash_Table_Slot_View slot = get_slot_by_index(old_slots,
                                                            slot_size,
                                                            table->key_size_in_bytes,
                                                            table->value_size_in_bytes,
                                                            slot_index);

        if (slot.header->state == HASH_TABLE_SLOT_TAKEN)
        {
            Bytes_View key_view = {0};
            key_view.data = slot.key;
            key_view.data_size_in_bytes = slot.key_size_in_bytes;

            Bytes_View value_view = {0};
            value_view.data = slot.value;
            value_view.data_size_in_bytes = slot.value_size_in_bytes;

            const Bool insertion_result = hash_table_insert(table, key_view, value_view);
            ASSERT(insertion_result == true);
        }
    }
}

internal inline void
hash_table_insert_at_index_and_resize_if_needed(Hash_Table* table,
                                                const Bytes_View key,
                                                const Bytes_View value,
                                                const Index index)
{
    const f32 LOAD_FACTOR_THRESHOLD = 0.7f;

    ASSERT(0 <= index && index < table->slots_count);

    Hash_Table_Slot_View slot_to_insert_to = get_hash_table_slot_by_index(table, index);

    slot_to_insert_to.header->state = HASH_TABLE_SLOT_TAKEN;

    copy_memory(slot_to_insert_to.key, key.data, slot_to_insert_to.key_size_in_bytes);
    copy_memory(slot_to_insert_to.value, value.data, slot_to_insert_to.value_size_in_bytes);

    table->elements_count += 1;

    const f32 load_factor = (f32)(table->elements_count) / (f32)(table->slots_count);
    if (load_factor > LOAD_FACTOR_THRESHOLD)
    {
        resize_hash_table(table);
    }
}

internal inline Index
calculate_hash_table_index_for_key(const Hash_Table* table,
                                   const Bytes_View key)
{
    const u64 hash = table->hash(key);
    return (Index)(hash % (u64)(table->slots_count));
}

internal inline Bool
INTERNAL_hash_table_insert(Hash_Table* table,
                           const Bytes_View key,
                           const Bytes_View value)
{
    ASSERT(table->key_size_in_bytes == key.data_size_in_bytes);
    ASSERT(table->value_size_in_bytes == value.data_size_in_bytes);

    const Index calculated_index = calculate_hash_table_index_for_key(table, key);

    Index first_deleted_index = -1;

    const Size slot_size = get_hash_table_slot_size(table);

    Index this_index = calculated_index;
    while (true)
    {
        Hash_Table_Slot_Header* this_slot_header = (Hash_Table_Slot_Header*)((table->slots + slot_size * this_index));
        void* this_slot_key = as_bytes(this_slot_header) + size_of(Hash_Table_Slot_Header);

        switch (this_slot_header->state)
        {
            case HASH_TABLE_SLOT_EMPTY:
            {
                const Index index_to_insert_to = (first_deleted_index != -1) ? first_deleted_index : this_index;
                hash_table_insert_at_index_and_resize_if_needed(table,
                                                                key,
                                                                value,
                                                                index_to_insert_to);
                return true;
            } break;

            case HASH_TABLE_SLOT_TAKEN:
            {
                if (table->keys_are_equal(this_slot_key, key.data))
                {
                    return false;
                }
            } break;

            case HASH_TABLE_SLOT_DELETED:
            {
                if (first_deleted_index == -1)
                {
                    first_deleted_index = this_index;
                }
            } break;
        }

        this_index = (this_index + 1) % table->slots_count;
        if (this_index == calculated_index)
        {
            break;
        }
    }

    if (first_deleted_index != -1)
    {
        hash_table_insert_at_index_and_resize_if_needed(table,
                                                        key,
                                                        value,
                                                        first_deleted_index);
        return true;
    }

    resize_hash_table(table);

    const Bool insertion_result = hash_table_insert(table, key, value);
    ASSERT(insertion_result == true);

    return true;
}

internal Byte*
INTERNAL_hash_table_get_value(Hash_Table* table, const Bytes_View key)
{
    const Index calculated_index = calculate_hash_table_index_for_key(table, key);

    Index this_index = calculated_index;
    while (true)
    {
        Hash_Table_Slot_View this_slot = get_hash_table_slot_by_index(table, this_index);

        if (this_slot.header->state == HASH_TABLE_SLOT_TAKEN
            && table->keys_are_equal(this_slot.key, key.data))
        {
            return this_slot.value;
        }

        this_index = (this_index + 1) % table->slots_count;
        if (this_index == calculated_index)
        {
            break;
        }
    }

    return NULL;
}

internal Bool
INTERNAL_hash_table_delete(Hash_Table* table, const Bytes_View key)
{
    const Index calculated_index = calculate_hash_table_index_for_key(table, key);

    Index this_index = calculated_index;
    while (true)
    {
        Hash_Table_Slot_View this_slot = get_hash_table_slot_by_index(table, this_index);

        switch (this_slot.header->state)
        {
            case HASH_TABLE_SLOT_EMPTY:
            {
                // NOTE(vlad): The requested key was not found.
                return false;
            } break;

            case HASH_TABLE_SLOT_TAKEN:
            {
                if (table->keys_are_equal(key.data, this_slot.key))
                {
                    this_slot.header->state = HASH_TABLE_SLOT_DELETED;
                    table->elements_count -= 1;
                    return true;
                }
            } break;

            case HASH_TABLE_SLOT_DELETED:
            {
                // NOTE(vlad): Nothing to do here.
            } break;
        }

        this_index = (this_index + 1) % table->slots_count;
        if (this_index == calculated_index)
        {
            break;
        }
    }

    return false;
}
