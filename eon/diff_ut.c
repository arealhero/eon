#include <eon/unit_test.h>

#include "diff.h"

internal void
test_simple_line_diffs(Test_Context* test_context)
{
    {
        const String_View lhs = string_view("abc");
        const String_View rhs = string_view("abc");

        const Diff diff = calculate_diff(test_context->arena, test_context->arena, lhs, rhs);
        const String_View diff_string = convert_diff_to_string(test_context->arena,
                                                               test_context->arena,
                                                               &diff,
                                                               string_view("lhs"),
                                                               string_view("rhs"));

        ASSERT_STRINGS_ARE_EQUAL(diff_string, "");
    }

    {
        const String_View lhs = string_view("abc");
        const String_View rhs = string_view("123");

        const Diff diff = calculate_diff(test_context->arena, test_context->arena, lhs, rhs);
        const String_View diff_string = convert_diff_to_string(test_context->arena,
                                                               test_context->arena,
                                                               &diff,
                                                               string_view("lhs"),
                                                               string_view("rhs"));

        ASSERT_STRINGS_ARE_EQUAL(diff_string,
                                 "--- lhs\n"
                                 "+++ rhs\n"
                                 "@@ -1,1 +1,1 @@\n"
                                 "- abc\n"
                                 "+ 123\n");
    }

    {
        const String_View lhs = string_view("");
        const String_View rhs = string_view("123");

        const Diff diff = calculate_diff(test_context->arena, test_context->arena, lhs, rhs);
        const String_View diff_string = convert_diff_to_string(test_context->arena,
                                                               test_context->arena,
                                                               &diff,
                                                               string_view("lhs"),
                                                               string_view("rhs"));

        ASSERT_STRINGS_ARE_EQUAL(diff_string,
                                 "--- lhs\n"
                                 "+++ rhs\n"
                                 "@@ -0,0 +1,1 @@\n"
                                 "+ 123\n");
    }

    {
        const String_View lhs = string_view("abc");
        const String_View rhs = string_view("");

        const Diff diff = calculate_diff(test_context->arena, test_context->arena, lhs, rhs);
        const String_View diff_string = convert_diff_to_string(test_context->arena,
                                                               test_context->arena,
                                                               &diff,
                                                               string_view("lhs"),
                                                               string_view("rhs"));

        ASSERT_STRINGS_ARE_EQUAL(diff_string,
                                 "--- lhs\n"
                                 "+++ rhs\n"
                                 "@@ -1,1 +0,0 @@\n"
                                 "- abc\n");
    }

    {
        const String_View lhs = string_view("");
        const String_View rhs = string_view("");

        const Diff diff = calculate_diff(test_context->arena, test_context->arena, lhs, rhs);
        const String_View diff_string = convert_diff_to_string(test_context->arena,
                                                               test_context->arena,
                                                               &diff,
                                                               string_view("lhs"),
                                                               string_view("rhs"));

        ASSERT_STRINGS_ARE_EQUAL(diff_string, "");
    }

    {
        const String_View lhs = string_view("hello\nworld");
        const String_View rhs = string_view("hello\nWORLD");

        const Diff diff = calculate_diff(test_context->arena, test_context->arena, lhs, rhs);
        const String_View diff_string = convert_diff_to_string(test_context->arena,
                                                               test_context->arena,
                                                               &diff,
                                                               string_view("lhs"),
                                                               string_view("rhs"));

        ASSERT_STRINGS_ARE_EQUAL(diff_string,
                                 "--- lhs\n"
                                 "+++ rhs\n"
                                 "@@ -1,2 +1,2 @@\n"
                                 "  hello\n"
                                 "- world\n"
                                 "+ WORLD\n");
    }

    {
        const String_View lhs = string_view("hello\nworld");
        const String_View rhs = string_view("HELLO\nworld");

        const Diff diff = calculate_diff(test_context->arena, test_context->arena, lhs, rhs);
        const String_View diff_string = convert_diff_to_string(test_context->arena,
                                                               test_context->arena,
                                                               &diff,
                                                               string_view("lhs"),
                                                               string_view("rhs"));

        ASSERT_STRINGS_ARE_EQUAL(diff_string,
                                 "--- lhs\n"
                                 "+++ rhs\n"
                                 "@@ -1,2 +1,2 @@\n"
                                 "- hello\n"
                                 "+ HELLO\n"
                                 "  world\n");
    }

    {
        const String_View lhs = string_view("hello");
        const String_View rhs = string_view("hello\nworld");

        const Diff diff = calculate_diff(test_context->arena, test_context->arena, lhs, rhs);
        const String_View diff_string = convert_diff_to_string(test_context->arena,
                                                               test_context->arena,
                                                               &diff,
                                                               string_view("lhs"),
                                                               string_view("rhs"));

        ASSERT_STRINGS_ARE_EQUAL(diff_string,
                                 "--- lhs\n"
                                 "+++ rhs\n"
                                 "@@ -1,1 +1,2 @@\n"
                                 "  hello\n"
                                 "+ world\n");
    }
}

internal void
test_simple_regressions(Test_Context* test_context)
{
    {
        const String_View lhs = string_view("hello\nhello\nworld\n\nhello");
        const String_View rhs = string_view("HELLO\nHELLO\nworld\n\nHELLO");

        const Diff diff = calculate_diff(test_context->arena, test_context->arena, lhs, rhs);
        const String_View diff_string = convert_diff_to_string(test_context->arena,
                                                               test_context->arena,
                                                               &diff,
                                                               string_view("lhs"),
                                                               string_view("rhs"));

        ASSERT_STRINGS_ARE_EQUAL(diff_string,
                                 "--- lhs\n"
                                 "+++ rhs\n"
                                 "@@ -1,5 +1,5 @@\n"
                                 "- hello\n"
                                 "- hello\n"
                                 "+ HELLO\n"
                                 "+ HELLO\n"
                                 "  world\n"
                                 "  \n"
                                 "- hello\n"
                                 "+ HELLO\n");
    }

    {
        const String_View lhs = string_view("hello\n\n");
        const String_View rhs = string_view("hello\n");

        const Diff diff = calculate_diff(test_context->arena, test_context->arena, lhs, rhs);
        const String_View diff_string = convert_diff_to_string(test_context->arena,
                                                               test_context->arena,
                                                               &diff,
                                                               string_view("lhs"),
                                                               string_view("rhs"));

        ASSERT_STRINGS_ARE_EQUAL(diff_string,
                                 "--- lhs\n"
                                 "+++ rhs\n"
                                 "@@ -1,2 +1,1 @@\n"
                                 "  hello\n"
                                 "- \n");
    }
}

REGISTER_TESTS(
    test_simple_line_diffs,
    test_simple_regressions
)

#include "diff.c"
#include "hash_table.c"
