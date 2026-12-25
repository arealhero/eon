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
test_midcode_insertions(Test_Context* test_context)
{
    {
        const String_View lhs = string_view("header old\n"
                                            "}\n"
                                            "target\n"
                                            "body\n"
                                            "}\n"
                                            "tail old\n");
        const String_View rhs = string_view("header new\n"
                                            "}\n"
                                            "inserted\n"
                                            "target\n"
                                            "body\n"
                                            "}\n"
                                            "tail new\n");

        const Diff diff = calculate_diff(test_context->arena, test_context->arena, lhs, rhs);
        const String_View diff_string = convert_diff_to_string(test_context->arena,
                                                               test_context->arena,
                                                               &diff,
                                                               string_view("lhs"),
                                                               string_view("rhs"));

        ASSERT_STRINGS_ARE_EQUAL(diff_string,
                                 "--- lhs\n"
                                 "+++ rhs\n"
                                 "@@ -1,6 +1,7 @@\n"
                                 "- header old\n"
                                 "+ header new\n"
                                 "  }\n"
                                 "+ inserted\n"
                                 "  target\n"
                                 "  body\n"
                                 "  }\n"
                                 "- tail old\n"
                                 "+ tail new\n");
    }

    // NOTE(vlad): Testing that diff separates distant hunks in the output.
    {
        const String_View lhs = string_view("header old\n"
                                            "line 1\n"
                                            "line 2\n"
                                            "line 3\n"
                                            "line 4\n"
                                            "line 5\n"
                                            "line 6\n"
                                            "line 7\n"
                                            "tail old\n");
        const String_View rhs = string_view("header new\n"
                                            "line 1\n"
                                            "line 2\n"
                                            "line 3\n"
                                            "line 4\n"
                                            "line 5\n"
                                            "line 6\n"
                                            "line 7\n"
                                            "tail new\n");

        const Diff diff = calculate_diff(test_context->arena, test_context->arena, lhs, rhs);
        const String_View diff_string = convert_diff_to_string(test_context->arena,
                                                               test_context->arena,
                                                               &diff,
                                                               string_view("lhs"),
                                                               string_view("rhs"));

        ASSERT_STRINGS_ARE_EQUAL(diff_string,
                                 "--- lhs\n"
                                 "+++ rhs\n"
                                 "@@ -1,4 +1,4 @@\n"
                                 "- header old\n"
                                 "+ header new\n"
                                 "  line 1\n"
                                 "  line 2\n"
                                 "  line 3\n"
                                 "@@ -6,4 +6,4 @@\n"
                                 "  line 5\n"
                                 "  line 6\n"
                                 "  line 7\n"
                                 "- tail old\n"
                                 "+ tail new\n");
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
    test_midcode_insertions,
    test_simple_regressions
)

#include "diff.c"
#include "hash_table.c"
