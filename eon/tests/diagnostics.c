#include "diagnostics.h"

#include <eon_compilation_context.h>

internal String_View
dump_canonized_diagnostic_messages(Compilation_Context* context)
{
#if OS_WINDOWS
    const String_View plain_diagnostic_messages = dump_diagnostic_messages(context->scratch_arena, context, MAX_MESSAGE_LEVEL);
    String diagnostic_messages_copy = copy_string(context->scratch_arena, plain_diagnostic_messages);

    Bool should_replace_slashes = true;
    for (Index i = 0;
         i < diagnostic_messages_copy.length;
         ++i)
    {
        switch (diagnostic_messages_copy.data[i])
        {
            case '\\':
            {
                if (should_replace_slashes)
                {
                    diagnostic_messages_copy.data[i] = '/';
                }
            } break;

            case ' ':
            {
                should_replace_slashes = false;
            } break;

            case '\n':
            {
                should_replace_slashes = true;
            }
        }
    }
    const String_View diagnostic_messages = string_view(diagnostic_messages_copy);
#else
    const String_View diagnostic_messages = dump_diagnostic_messages(context->scratch_arena, context, MAX_MESSAGE_LEVEL);
#endif

    return diagnostic_messages;
}
