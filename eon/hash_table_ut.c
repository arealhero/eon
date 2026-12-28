#include <eon/unit_test.h>

#include "hash_table.h"

internal inline u64
string_view_hash(const Bytes_View bytes)
{
    ASSERT(bytes.data_size_in_bytes == size_of(String_View));
    const String_View string_view = *(const String_View*)(bytes.data);

    Bytes_View bytes_view = {0};
    bytes_view.data = as_bytes(string_view.data);
    bytes_view.data_size_in_bytes = string_view.length;

    return fnv_1a_hash(bytes_view);
}

internal inline Bool
string_keys_are_equal(const void* lhs, const void* rhs)
{
    return strings_are_equal(*(const String_View*)(lhs),
                             *(const String_View*)(rhs));
}

internal inline Bool
s32_keys_are_equal(const void* lhs, const void* rhs)
{
    return *(const s32*)(lhs) == *(const s32*)(rhs);
}

internal void
test_hash_table(Test_Context* test_context)
{
    // NOTE(vlad): Testing that single element insertion works as expected.
    {
        Hash_Table table = create_hash_table(test_context->arena,
                                             String_View,
                                             String_View,
                                             string_view_hash,
                                             string_keys_are_equal,
                                             10);
        ASSERT_EQUAL(table.elements_count, 0);

        const String_View key = string_view("Hello");
        const String_View value = string_view("world!");

        {
            const Bool result = hash_table_insert(&table, key, value);
            ASSERT_TRUE(result);

            ASSERT_EQUAL(table.elements_count, 1);
        }

        {
            const String_View* fetched_value = hash_table_get_value(&table, key);
            ASSERT_TRUE(fetched_value != NULL);

            ASSERT_STRINGS_ARE_EQUAL(*fetched_value, value);
        }
    }

    // NOTE(vlad): Testing integer and string_view key-value pair.
    {
        Hash_Table table = create_hash_table(test_context->arena,
                                             s32,
                                             String_View,
                                             fnv_1a_hash,
                                             s32_keys_are_equal,
                                             10);
        ASSERT_EQUAL(table.elements_count, 0);

        const s32 key = 10;
        const String_View value = string_view("world!");

        {
            const Bool result = hash_table_insert(&table, key, value);
            ASSERT_TRUE(result);

            ASSERT_EQUAL(table.elements_count, 1);
        }

        {
            const String_View* fetched_value = hash_table_get_value(&table, key);
            ASSERT_TRUE(fetched_value != NULL);

            ASSERT_STRINGS_ARE_EQUAL(*fetched_value, value);
        }
    }

    // NOTE(vlad): Testing that double insertion fails.
    {
        Hash_Table table = create_hash_table(test_context->arena,
                                             String_View,
                                             String_View,
                                             string_view_hash,
                                             string_keys_are_equal,
                                             10);
        ASSERT_EQUAL(table.elements_count, 0);

        const String_View key = string_view("Hello");
        const String_View value = string_view("world!");

        {
            const Bool result = hash_table_insert(&table, key, value);
            ASSERT_TRUE(result);

            ASSERT_EQUAL(table.elements_count, 1);
        }

        {
            const Bool result = hash_table_insert(&table, key, value);
            ASSERT_FALSE(result);

            ASSERT_EQUAL(table.elements_count, 1);
        }

        {
            const Bool result = hash_table_insert(&table, key, value);
            ASSERT_FALSE(result);

            ASSERT_EQUAL(table.elements_count, 1);
        }
    }

    // NOTE(vlad): Testing that deletion works as expected.
    {
        Hash_Table table = create_hash_table(test_context->arena,
                                             String_View,
                                             String_View,
                                             string_view_hash,
                                             string_keys_are_equal,
                                             10);
        ASSERT_EQUAL(table.elements_count, 0);

        const String_View key = string_view("Hello");
        const String_View value = string_view("world!");

        {
            const Bool result = hash_table_delete(&table, key);
            ASSERT_FALSE(result);

            ASSERT_EQUAL(table.elements_count, 0);
        }

        {
            const Bool result = hash_table_insert(&table, key, value);
            ASSERT_TRUE(result);

            ASSERT_EQUAL(table.elements_count, 1);
        }

        {
            const Bool result = hash_table_delete(&table, key);
            ASSERT_TRUE(result);

            ASSERT_EQUAL(table.elements_count, 0);
        }

        {
            const Bool result = hash_table_delete(&table, key);
            ASSERT_FALSE(result);

            ASSERT_EQUAL(table.elements_count, 0);
        }
    }

    // NOTE(vlad): Testing that the collision resolution works as expected.
    {
        const Size NUMBER_OF_SLOTS = 2;

        Hash_Table table = create_hash_table(test_context->arena,
                                             String_View,
                                             String_View,
                                             string_view_hash,
                                             string_keys_are_equal,
                                             NUMBER_OF_SLOTS);
        ASSERT_EQUAL(table.elements_count, 0);

        const String_View first_key = string_view("First key");
        const String_View second_key = string_view("Second key");

        // NOTE(vlad): The keys above were handpicked to collide here.
        ASSERT_EQUAL(string_view_hash(as_bytes_view(first_key)) % (u64)(NUMBER_OF_SLOTS),
                     string_view_hash(as_bytes_view(second_key)) % (u64)(NUMBER_OF_SLOTS));

        const String_View first_value = string_view("value 1");
        const String_View second_value = string_view("value 2");

        // NOTE(vlad): Testing that the first insertion succeeds.
        {
            {
                const Bool result = hash_table_insert(&table,
                                                      first_key,
                                                      first_value);
                ASSERT_TRUE(result);

                ASSERT_EQUAL(table.elements_count, 1);
            }

            {
                String_View* first_fetched_value = hash_table_get_value(&table, first_key);
                ASSERT_TRUE(first_fetched_value != NULL);

                ASSERT_STRINGS_ARE_EQUAL(*first_fetched_value, first_value);
            }
        }

        // NOTE(vlad): Testing that the second insertion succeeds.
        {
            {
                const Bool result = hash_table_insert(&table,
                                                      second_key,
                                                      second_value);
                ASSERT_TRUE(result);

                ASSERT_EQUAL(table.elements_count, 2);
            }

            {
                String_View* first_fetched_value = hash_table_get_value(&table, first_key);
                ASSERT_TRUE(first_fetched_value != NULL);

                ASSERT_STRINGS_ARE_EQUAL(*first_fetched_value, first_value);
            }

            {
                String_View* second_fetched_value = hash_table_get_value(&table, second_key);
                ASSERT_TRUE(second_fetched_value != NULL);

                ASSERT_STRINGS_ARE_EQUAL(*second_fetched_value, second_value);
            }
        }

        // NOTE(vlad): Testing that the second element is gettable after the first
        //             element was removed.
        {
            {
                const Bool result = hash_table_delete(&table, first_key);
                ASSERT_TRUE(result);

                ASSERT_EQUAL(table.elements_count, 1);
            }

            {
                String_View* first_fetched_value = hash_table_get_value(&table, first_key);
                ASSERT_TRUE(first_fetched_value == NULL);
            }

            {
                String_View* second_fetched_value = hash_table_get_value(&table, second_key);
                ASSERT_TRUE(second_fetched_value != NULL);

                ASSERT_STRINGS_ARE_EQUAL(*second_fetched_value, second_value);
            }
        }

        // NOTE(vlad): Testing that the second element can successfuly be removed.
        {
            {
                const Bool result = hash_table_delete(&table, second_key);
                ASSERT_TRUE(result);

                ASSERT_EQUAL(table.elements_count, 0);
            }

            {
                String_View* first_fetched_value = hash_table_get_value(&table, first_key);
                ASSERT_TRUE(first_fetched_value == NULL);
            }

            {
                String_View* second_fetched_value = hash_table_get_value(&table, second_key);
                ASSERT_TRUE(second_fetched_value == NULL);
            }
        }

        // NOTE(vlad): Testing that the first element can be inserted again.
        {
            {
                const Bool result = hash_table_insert(&table,
                                                      first_key,
                                                      first_value);
                ASSERT_TRUE(result);

                ASSERT_EQUAL(table.elements_count, 1);
            }

            {
                String_View* first_fetched_value = hash_table_get_value(&table, first_key);
                ASSERT_TRUE(first_fetched_value != NULL);

                ASSERT_STRINGS_ARE_EQUAL(*first_fetched_value, first_value);
            }

            {
                String_View* second_fetched_value = hash_table_get_value(&table, second_key);
                ASSERT_TRUE(second_fetched_value == NULL);
            }
        }

        // NOTE(vlad): Testing that the second element can be inserted again.
        {
            {
                const Bool result = hash_table_insert(&table,
                                                      second_key,
                                                      second_value);
                ASSERT_TRUE(result);

                ASSERT_EQUAL(table.elements_count, 2);
            }

            {
                String_View* first_fetched_value = hash_table_get_value(&table, first_key);
                ASSERT_TRUE(first_fetched_value != NULL);

                ASSERT_STRINGS_ARE_EQUAL(*first_fetched_value, first_value);
            }

            {
                String_View* second_fetched_value = hash_table_get_value(&table, second_key);
                ASSERT_TRUE(second_fetched_value != NULL);

                ASSERT_STRINGS_ARE_EQUAL(*second_fetched_value, second_value);
            }
        }
    }

    // NOTE(vlad): Testing that the hash table resizing works as expected.
    {
        const Size NUMBER_OF_SLOTS = 2;

        Hash_Table table = create_hash_table(test_context->arena,
                                             String_View,
                                             String_View,
                                             string_view_hash,
                                             string_keys_are_equal,
                                             NUMBER_OF_SLOTS);
        ASSERT_EQUAL(table.elements_count, 0);

        const String_View first_key = string_view("key 1");
        const String_View first_value = string_view("value 1");

        const String_View second_key = string_view("key 2");
        const String_View second_value = string_view("value 2");

        const String_View third_key = string_view("key 3");
        const String_View third_value = string_view("value 3");

        {
            const Bool result = hash_table_insert(&table,
                                                  first_key,
                                                  first_value);
            ASSERT_TRUE(result);

            ASSERT_EQUAL(table.elements_count, 1);
        }

        {
            const Bool result = hash_table_insert(&table,
                                                  second_key,
                                                  second_value);
            ASSERT_TRUE(result);

            ASSERT_EQUAL(table.elements_count, 2);
        }

        {
            const Bool result = hash_table_insert(&table,
                                                  third_key,
                                                  third_value);
            ASSERT_TRUE(result);

            ASSERT_EQUAL(table.elements_count, 3);
        }

        {
            const String_View* first_fetched_value = hash_table_get_value(&table, first_key);
            ASSERT_TRUE(first_fetched_value != NULL);

            ASSERT_STRINGS_ARE_EQUAL(*first_fetched_value, first_value);
        }

        {
            const String_View* second_fetched_value = hash_table_get_value(&table, second_key);
            ASSERT_TRUE(second_fetched_value != NULL);

            ASSERT_STRINGS_ARE_EQUAL(*second_fetched_value, second_value);
        }

        {
            const String_View* third_fetched_value = hash_table_get_value(&table, third_key);
            ASSERT_TRUE(third_fetched_value != NULL);

            ASSERT_STRINGS_ARE_EQUAL(*third_fetched_value, third_value);
        }
    }
}

REGISTER_TESTS(
    test_hash_table
)

#include "hash_table.c"
