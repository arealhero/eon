#include "golden-tests-comparison.h"

#include <eon/diff.h>

#include <eon/platform/filesystem.h>

#define GOLDEN_TEST_CANON_EXTENSION ".canon"

internal inline void
remove_trailing_newlines(String_View* string_view)
{
    while (string_view->length != 0 && string_view->data[string_view->length - 1] == '\n')
    {
        string_view->length -= 1;

        if (string_view->length != 0 && string_view->data[string_view->length - 1] == '\r')
        {
            string_view->length -= 1;
        }
    }
}

internal inline void
remove_trailing_carriage_return_if_needed(String_View* string_view)
{
    if (string_view->length != 0 && string_view->data[string_view->length - 1] == '\r')
    {
        // NOTE(vlad): CRLF detected.
        string_view->length -= 1;
    }
}

internal Bool
compare_outputs_and_optionally_canonize(Arena* scratch_arena,
                                        const String_View test_name,
                                        const String_View filename_without_extension,
                                        const String_View output,
                                        const Bool canonize_output)
{
    const String_View filename = string_view(format_string(scratch_arena,
                                                           "{}{}",
                                                           filename_without_extension,
                                                           GOLDEN_TEST_CANON_EXTENSION));

    const Read_File_Result result = platform_read_entire_text_file(scratch_arena, filename);

    String_View canon = {0};
    if (result.status == READ_FILE_SUCCESS)
    {
        canon = string_view(result.content);
    }

    // NOTE(vlad): Alas we cannot just use 'strings_are_equal' on Windows because it uses CRLF by default and that
    //             messes up the comparison. We could in theory emit a '\r\n' instead of '\n' during the output
    //             construction, but that will be fragile as well: git on Windows supports both CRLF and LF checkouts so
    //             we do not know what line ending style is used right now.
    //
    //             Also note that we will use 'strings_are_equal' on other platforms because we will not tolerate
    //             CRLF-style canon files in our repository.

#if OS_WINDOWS
    Index current_canon_index = 0;
    Index current_output_index = 0;

    const Bool canon_is_empty = canon.length == 0;
    const Bool output_is_empty = output.length == 0;

    Bool diff_detected = canon_is_empty ^ output_is_empty;

    while (current_canon_index < canon.length && current_output_index < output.length)
    {
        String_View canon_line = get_next_line(canon, current_canon_index);
        String_View output_line = get_next_line(output, current_output_index);

        current_canon_index += canon_line.length + 1;
        current_output_index += output_line.length + 1;

        remove_trailing_carriage_return_if_needed(&canon_line);

        if (!strings_are_equal(canon_line, output_line))
        {
            diff_detected = true;
            break;
        }
    }

    if (!diff_detected)
    {
        String_View rest_of_canon = {0};
        rest_of_canon.data = canon.data + current_canon_index;
        rest_of_canon.length = MAX(canon.length - current_canon_index, 0);

        String_View rest_of_output = {0};
        rest_of_output.data = output.data + current_output_index;
        rest_of_output.length = MAX(output.length - current_output_index, 0);

        remove_trailing_carriage_return_if_needed(&rest_of_canon);
        remove_trailing_carriage_return_if_needed(&rest_of_output);

        remove_trailing_newlines(&rest_of_canon);
        remove_trailing_newlines(&rest_of_output);

        if (rest_of_canon.length != 0 || rest_of_output.length != 0)
        {
            diff_detected = true;
        }
    }

#else
    Bool diff_detected = true;

    {
        String_View trimmed_output = output;
        String_View trimmed_canon = canon;

        remove_trailing_newlines(&trimmed_output);
        remove_trailing_newlines(&trimmed_canon);

        diff_detected = !strings_are_equal(trimmed_output, trimmed_canon);
    }
#endif

    if (!diff_detected)
    {
        return true;
    }

    if (canonize_output)
    {
        platform_write_string_to_file(scratch_arena, filename, output);
        println("{}: Output canonized", test_name);
        return true;
    }

    if (canon.length == 0)
    {
        println("{}: Canon is empty. Current output:\n\n{}", test_name, output);
        return false;
    }
    else
    {
        const Diff diff = calculate_diff(scratch_arena, scratch_arena, canon, output);
        const String_View diff_string = convert_diff_to_string(scratch_arena,
                                                               scratch_arena,
                                                               &diff,
                                                               string_view("canon"),
                                                               string_view("output"));

        println("{}: Test failed with this diff:\n\n{}", test_name, diff_string);
        return false;
    }
}
