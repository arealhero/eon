#include "environment.h"

internal String_View
find_variable_in_environment(const String_View target_variable)
{
    const char* const* envp = get_current_environment();
    SILENT_ASSERT(envp != NULL, "Environment was not initialized.");

    for (const char* const* pointer_to_this_variable = envp;
         *pointer_to_this_variable != NULL;
         ++pointer_to_this_variable)
    {
        const char* this_variable = *pointer_to_this_variable;
        const Size this_variable_length = c_string_length(this_variable);
        if (this_variable_length < target_variable.length + 1)
        {
            continue;
        }

        String_View this_variable_prefix = {0};
        this_variable_prefix.data = this_variable;
        this_variable_prefix.length = target_variable.length;

        if (strings_are_equal(this_variable_prefix, target_variable)
            && this_variable[target_variable.length] == '=')
        {
            const Size value_length = this_variable_length - target_variable.length - 1;

            String_View value = {0};
            value.data = this_variable + target_variable.length + 1;
            value.length = value_length;
            return value;
        }
    }

    return (String_View){0};
}
