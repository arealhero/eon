#pragma once

#include <eon/containers.h>
#include <eon/memory.h>
#include <eon/string.h>

enum Diff_Chunk_Kind
{
    DIFF_CHUNK_EQUAL = 0,
    DIFF_CHUNK_INSERT,
    DIFF_CHUNK_DELETE,
};
typedef enum Diff_Chunk_Kind Diff_Chunk_Kind;

struct Diff_Region
{
    Index first_line_index;
    Index last_line_index;
};
typedef struct Diff_Region Diff_Region;

struct Diff_Chunk
{
    Diff_Chunk_Kind kind;
    Diff_Region old_region;
    Diff_Region new_region;
};
typedef struct Diff_Chunk Diff_Chunk;

struct Diff_Text
{
    array(String_View, lines);
};
typedef struct Diff_Text Diff_Text;

struct Diff
{
    Diff_Text old_text;
    Diff_Text new_text;

    array(Diff_Chunk, chunks);
};
typedef struct Diff Diff;

internal Diff calculate_diff(Arena* diff_arena,
                             Arena* scratch_arena,
                             const String_View old_text_string,
                             const String_View new_text_string);

internal String_View convert_diff_to_string(Arena* scratch_arena,
                                            Arena* string_arena,
                                            const Diff* diff,
                                            const String_View old_text_header,
                                            const String_View new_text_header);
