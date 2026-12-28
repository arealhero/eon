#pragma once

#include <eon/string_declarations.h>

internal const char* const* get_current_environment(void);
internal String_View find_variable_in_environment(const String_View variable);

