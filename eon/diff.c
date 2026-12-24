#include "diff.h"

#include "hash_table.h"

enum
{
    DIFF_MAX_OCCURENCES = 64,
    DIFF_CONTEXT_SIZE_IN_LINES = 3,
};

struct Diff_Anchor
{
    Bool found;
    s64 rarity;
    Diff_Region old_region;
    Diff_Region new_region;
};
typedef struct Diff_Anchor Diff_Anchor;

internal Diff_Text
split_text_to_lines(Arena* arena, const String_View text_string)
{
    Diff_Text text = {0};

    Index line_start_index = 0;

    while (line_start_index < text_string.length)
    {
        Index line_end_index = line_start_index;

        while (line_end_index < text_string.length && text_string.data[line_end_index] != '\n')
        {
            line_end_index += 1;
        }

        String_View line = {0};
        line.data = text_string.data + line_start_index;
        line.length = line_end_index - line_start_index;

        append_array(arena, text.lines, String_View, line);

        line_start_index = line_end_index + 1;
    }

    return text;
}

internal inline Bool
region_is_empty(const Diff_Region region)
{
    return region.first_line_index == region.last_line_index;
}

internal void
append_diff_chunk(Arena* arena,
                  Diff* diff,
                  const Diff_Chunk* chunk)
{
    // NOTE(vlad): Testing if this chunk contains trivial information that can safely be ignored.
    {
        switch (chunk->kind)
        {
            case DIFF_CHUNK_EQUAL:
            {
                if (region_is_empty(chunk->old_region))
                {
                    return;
                }
            } break;

            case DIFF_CHUNK_INSERT:
            {
                if (region_is_empty(chunk->new_region))
                {
                    return;
                }
            } break;

            case DIFF_CHUNK_DELETE:
            {
                if (region_is_empty(chunk->old_region))
                {
                    return;
                }
            } break;
        }
    }

    append_array(arena, diff->chunks, Diff_Chunk, *chunk);
}

struct Histogram_Line_Stats
{
    array(Index, positions);
};
typedef struct Histogram_Line_Stats Histogram_Line_Stats;

struct Histogram
{
    Hash_Table entries;

    Index first_line_index;
    Size number_of_lines_in_the_region;
    Size* number_of_occurences_in_the_old_region;
};
typedef struct Histogram Histogram;

internal inline Histogram_Line_Stats*
diff_get_line_stats(Histogram* histogram, const String_View line)
{
    return hash_table_get_value(&histogram->entries, line);
}

internal inline Size
diff_get_number_of_line_occurences_in_the_old_region(Histogram* histogram, const Index line_index)
{
    const Index actual_index = line_index - histogram->first_line_index;
    ASSERT(0 <= actual_index && actual_index < histogram->number_of_lines_in_the_region);
    return histogram->number_of_occurences_in_the_old_region[actual_index];
}

internal inline Bool
diff_lines_are_equal(const void* lhs, const void* rhs)
{
    const String_View* lhs_line = lhs;
    const String_View* rhs_line = rhs;
    return strings_are_equal(*lhs_line, *rhs_line);
}

internal inline u64
diff_line_hash(const Bytes_View bytes)
{
    ASSERT(bytes.data_size_in_bytes == size_of(String_View));
    const String_View line = *(const String_View*)(bytes.data);

    Bytes_View bytes_view = {0};
    bytes_view.data = as_bytes(line.data);
    bytes_view.data_size_in_bytes = line.length;

    return fnv_1a_hash(bytes_view);
}

internal Histogram
build_lines_histogram(Arena* arena,
                      const Diff* diff,
                      const Diff_Region region_in_old_text)
{
    Histogram histogram = {0};

    const Size number_of_lines_in_region = region_in_old_text.last_line_index - region_in_old_text.first_line_index;
    ASSERT(number_of_lines_in_region != 0);

    histogram.entries = create_hash_table(arena,
                                          String_View,
                                          Histogram_Line_Stats,
                                          diff_line_hash,
                                          diff_lines_are_equal,
                                          MAX(2 * number_of_lines_in_region, 8));
    histogram.number_of_occurences_in_the_old_region = allocate_array(arena, number_of_lines_in_region, Size);

    histogram.number_of_lines_in_the_region = number_of_lines_in_region;
    histogram.first_line_index = region_in_old_text.first_line_index;

    for (Index line_index = region_in_old_text.first_line_index;
         line_index < region_in_old_text.last_line_index;
         ++line_index)
    {
        const String_View line = diff->old_text.lines[line_index];

        Histogram_Line_Stats* stats = diff_get_line_stats(&histogram, line);

        if (stats == NULL)
        {
            Histogram_Line_Stats initial_stats = {0};

            const Bool inserted = hash_table_insert(&histogram.entries, line, initial_stats);
            ASSERT(inserted == true);

            stats = diff_get_line_stats(&histogram, line);
            ASSERT(stats != NULL);
        }

        append_array(arena, stats->positions, Index, line_index);
    }

    // NOTE(vlad): Filling in occurances count in the line-index order.
    for (Index line_index = region_in_old_text.first_line_index;
         line_index < region_in_old_text.last_line_index;
         ++line_index)
    {
        const String_View line = diff->old_text.lines[line_index];

        const Histogram_Line_Stats* stats = diff_get_line_stats(&histogram, line);
        ASSERT(stats != NULL);

        const Index occurences_index = line_index - histogram.first_line_index;
        histogram.number_of_occurences_in_the_old_region[occurences_index] = stats->positions_count;
    }

    return histogram;
}

internal Diff_Anchor
diff_find_the_best_anchor_for_regions(Arena* arena,
                                      const Diff* diff,
                                      const Diff_Region region_in_old_text,
                                      const Diff_Region region_in_new_text,
                                      Bool* regions_have_common_lines)
{
    *regions_have_common_lines = false;

    Diff_Anchor best_anchor = {0};
    best_anchor.rarity = DIFF_MAX_OCCURENCES + 1;

    Histogram histogram = build_lines_histogram(arena, diff, region_in_old_text);

    for (Index new_text_line_index = region_in_new_text.first_line_index;
         new_text_line_index < region_in_new_text.last_line_index;
         ++new_text_line_index)
    {
        const String_View line_in_new_text = diff->new_text.lines[new_text_line_index];

        const Histogram_Line_Stats* stats = diff_get_line_stats(&histogram, line_in_new_text);
        if (stats == NULL)
        {
            continue;
        }

        *regions_have_common_lines = true;

        if (stats->positions_count > best_anchor.rarity)
        {
            continue;
        }

        for (Index position_index = 0;
             position_index < stats->positions_count;
             ++position_index)
        {
            const Index position_in_old_text = stats->positions[position_index];

            Index first_line_of_anchor_in_old_text = position_in_old_text;
            Index last_line_of_anchor_in_old_text = position_in_old_text + 1;

            Index first_line_of_anchor_in_new_text = new_text_line_index;
            Index last_line_of_anchor_in_new_text = new_text_line_index + 1;

            while (first_line_of_anchor_in_old_text > region_in_old_text.first_line_index
                   && first_line_of_anchor_in_new_text > region_in_new_text.first_line_index)
            {
                const String_View previous_line_in_old_text = diff->old_text.lines[first_line_of_anchor_in_old_text - 1];
                const String_View previous_line_in_new_text = diff->new_text.lines[first_line_of_anchor_in_new_text - 1];

                if (strings_are_equal(previous_line_in_old_text, previous_line_in_new_text))
                {
                    first_line_of_anchor_in_old_text -= 1;
                    first_line_of_anchor_in_new_text -= 1;
                }
                else
                {
                    break;
                }
            }

            while (last_line_of_anchor_in_old_text < region_in_old_text.last_line_index
                   && last_line_of_anchor_in_new_text < region_in_new_text.last_line_index)
            {
                const String_View next_line_in_old_text = diff->old_text.lines[last_line_of_anchor_in_old_text];
                const String_View next_line_in_new_text = diff->new_text.lines[last_line_of_anchor_in_new_text];

                if (strings_are_equal(next_line_in_old_text, next_line_in_new_text))
                {
                    last_line_of_anchor_in_old_text += 1;
                    last_line_of_anchor_in_new_text += 1;
                }
                else
                {
                    break;
                }
            }

            s64 rarity = stats->positions_count;

            for (Index anchor_line_index = first_line_of_anchor_in_old_text;
                 anchor_line_index < last_line_of_anchor_in_old_text;
                 ++anchor_line_index)
            {
                const Size number_of_occurences
                    = diff_get_number_of_line_occurences_in_the_old_region(&histogram, anchor_line_index);
                rarity = MIN(rarity, number_of_occurences);
            }

            const Size candidate_length = last_line_of_anchor_in_old_text - first_line_of_anchor_in_old_text;
            const Size best_length = best_anchor.old_region.last_line_index - best_anchor.old_region.first_line_index;

            const Bool this_anchor_is_better = (!best_anchor.found
                                                || rarity < best_anchor.rarity
                                                || (rarity == best_anchor.rarity
                                                    && candidate_length > best_length));

            if (this_anchor_is_better)
            {
                best_anchor.found = true;
                best_anchor.rarity = rarity;
                best_anchor.old_region.first_line_index = first_line_of_anchor_in_old_text;
                best_anchor.old_region.last_line_index = last_line_of_anchor_in_old_text;
                best_anchor.new_region.first_line_index = first_line_of_anchor_in_new_text;
                best_anchor.new_region.last_line_index = last_line_of_anchor_in_new_text;
            }
        }
    }

    return best_anchor;
}

struct Diff_Pending_Chunk_Info
{
    Diff_Region old_region;
    Diff_Region new_region;
    Bool regions_are_equal;
};
typedef struct Diff_Pending_Chunk_Info Diff_Pending_Region_Info;

internal Diff
calculate_diff(Arena* diff_arena,
               Arena* scratch_arena,
               const String_View old_text_string,
               const String_View new_text_string)
{
    Diff diff = {0};
    diff.old_text = split_text_to_lines(diff_arena, old_text_string);
    diff.new_text = split_text_to_lines(diff_arena, new_text_string);

    Index common_prefix_lines_count = 0;
    Index common_suffix_lines_count = 0;

    while (common_prefix_lines_count < diff.old_text.lines_count
           && common_prefix_lines_count < diff.new_text.lines_count)
    {
        const String_View old_line = diff.old_text.lines[common_prefix_lines_count];
        const String_View new_line = diff.new_text.lines[common_prefix_lines_count];

        if (strings_are_equal(old_line, new_line))
        {
            common_prefix_lines_count += 1;
        }
        else
        {
            break;
        }
    }

    while (common_suffix_lines_count < diff.old_text.lines_count - common_prefix_lines_count
           && common_suffix_lines_count < diff.new_text.lines_count - common_prefix_lines_count)
    {
        const String_View old_line = diff.old_text.lines[diff.old_text.lines_count - 1 - common_suffix_lines_count];
        const String_View new_line = diff.new_text.lines[diff.new_text.lines_count - 1 - common_suffix_lines_count];

        if (strings_are_equal(old_line, new_line))
        {
            common_suffix_lines_count += 1;
        }
        else
        {
            break;
        }
    }

    {
        Diff_Chunk common_prefix_chunk = {0};
        common_prefix_chunk.kind = DIFF_CHUNK_EQUAL;
        common_prefix_chunk.old_region.first_line_index = 0;
        common_prefix_chunk.old_region.last_line_index = common_prefix_lines_count;
        common_prefix_chunk.new_region.first_line_index = 0;
        common_prefix_chunk.new_region.last_line_index = common_prefix_lines_count;

        append_diff_chunk(diff_arena, &diff, &common_prefix_chunk);
    }

    local_stack(Diff_Pending_Region_Info, pending_regions);

    {
        Diff_Region initial_old_region = {0};
        initial_old_region.first_line_index = common_prefix_lines_count;
        initial_old_region.last_line_index = diff.old_text.lines_count - common_suffix_lines_count;

        Diff_Region initial_new_region = {0};
        initial_new_region.first_line_index = common_prefix_lines_count;
        initial_new_region.last_line_index = diff.new_text.lines_count - common_suffix_lines_count;

        Diff_Pending_Region_Info initial_region_info = {0};
        initial_region_info.old_region = initial_old_region;
        initial_region_info.new_region = initial_new_region;

        stack_push(scratch_arena, pending_regions, Diff_Pending_Region_Info, initial_region_info);
    }

    while (pending_regions_count != 0)
    {
        const Diff_Pending_Region_Info info = *stack_top(pending_regions);
        stack_pop(pending_regions);

        const Diff_Region old_region = info.old_region;
        const Diff_Region new_region = info.new_region;

        if (info.regions_are_equal)
        {
            Diff_Chunk chunk = {0};
            chunk.kind = DIFF_CHUNK_EQUAL;
            chunk.old_region = old_region;
            chunk.new_region = new_region;

            append_diff_chunk(diff_arena, &diff, &chunk);
            continue;
        }

        const Bool old_region_is_empty = region_is_empty(old_region);
        const Bool new_region_is_empty = region_is_empty(new_region);

        if (old_region_is_empty && new_region_is_empty)
        {
            continue;
        }

        if (old_region_is_empty)
        {
            Diff_Chunk chunk = {0};
            chunk.kind = DIFF_CHUNK_INSERT;
            chunk.old_region = old_region;
            chunk.new_region = new_region;

            append_diff_chunk(diff_arena, &diff, &chunk);
            continue;
        }

        if (new_region_is_empty)
        {
            Diff_Chunk chunk = {0};
            chunk.kind = DIFF_CHUNK_DELETE;
            chunk.old_region = old_region;
            chunk.new_region = new_region;

            append_diff_chunk(diff_arena, &diff, &chunk);
            continue;
        }

        Bool regions_have_common_lines = false;
        const Diff_Anchor anchor = diff_find_the_best_anchor_for_regions(scratch_arena,
                                                                         &diff,
                                                                         old_region,
                                                                         new_region,
                                                                         &regions_have_common_lines);

        if (!anchor.found)
        {
            if (regions_have_common_lines)
            {
                // TODO(vlad): Fall back to the Myers algorithm for regions where all common lines
                //             occur more than DIFF_MAX_OCCURENCES times.
            }

            Diff_Chunk deleted_chunk_in_old_text = {0};
            deleted_chunk_in_old_text.kind = DIFF_CHUNK_DELETE;
            deleted_chunk_in_old_text.old_region = old_region;
            deleted_chunk_in_old_text.new_region.first_line_index = new_region.first_line_index;
            deleted_chunk_in_old_text.new_region.last_line_index = new_region.first_line_index;
            append_diff_chunk(diff_arena, &diff, &deleted_chunk_in_old_text);

            Diff_Chunk inserted_chunk_in_new_text = {0};
            inserted_chunk_in_new_text.kind = DIFF_CHUNK_INSERT;
            inserted_chunk_in_new_text.old_region.first_line_index = old_region.last_line_index;
            inserted_chunk_in_new_text.old_region.last_line_index = old_region.last_line_index;
            inserted_chunk_in_new_text.new_region = new_region;
            append_diff_chunk(diff_arena, &diff, &inserted_chunk_in_new_text);

            continue;
        }

        Diff_Pending_Region_Info left_region = {0};
        {
            left_region.old_region.first_line_index = old_region.first_line_index;
            left_region.old_region.last_line_index = anchor.old_region.first_line_index;

            left_region.new_region.first_line_index = new_region.first_line_index;
            left_region.new_region.last_line_index = anchor.new_region.first_line_index;
        }

        Diff_Pending_Region_Info equal_region = {0};
        {
            equal_region.old_region.first_line_index = anchor.old_region.first_line_index;
            equal_region.old_region.last_line_index = anchor.old_region.last_line_index;

            equal_region.new_region.first_line_index = anchor.new_region.first_line_index;
            equal_region.new_region.last_line_index = anchor.new_region.last_line_index;

            equal_region.regions_are_equal = true;
        }

        Diff_Pending_Region_Info right_region = {0};
        {
            right_region.old_region.first_line_index = anchor.old_region.last_line_index;
            right_region.old_region.last_line_index = old_region.last_line_index;

            right_region.new_region.first_line_index = anchor.new_region.last_line_index;
            right_region.new_region.last_line_index = new_region.last_line_index;
        }

        stack_push(scratch_arena, pending_regions, Diff_Pending_Region_Info, right_region);
        stack_push(scratch_arena, pending_regions, Diff_Pending_Region_Info, equal_region);
        stack_push(scratch_arena, pending_regions, Diff_Pending_Region_Info, left_region);
    }

    {
        Diff_Chunk common_suffix_chunk = {0};
        common_suffix_chunk.kind = DIFF_CHUNK_EQUAL;
        common_suffix_chunk.old_region.first_line_index = diff.old_text.lines_count - common_suffix_lines_count;
        common_suffix_chunk.old_region.last_line_index = diff.old_text.lines_count;
        common_suffix_chunk.new_region.first_line_index = diff.new_text.lines_count - common_suffix_lines_count;
        common_suffix_chunk.new_region.last_line_index = diff.new_text.lines_count;

        append_diff_chunk(diff_arena, &diff, &common_suffix_chunk);
    }

    return diff;
}

internal void
diff_append_line(String_Builder* builder,
                 const char prefix,
                 const String_View line)
{
    char prefix_string[] = { prefix, ' ', '\0' };

    append_string(builder, prefix_string);
    append_string(builder, line);
    append_string(builder, "\n");
}

struct Diff_Change
{
    Diff_Region old_region;
    Diff_Region new_region;
};
typedef struct Diff_Change Diff_Change;

struct Diff_Hunk
{
    Diff_Region old_region;
    Diff_Region new_region;

    Index first_change_index;
    Index last_change_index;
};
typedef struct Diff_Hunk Diff_Hunk;

internal String_View
convert_diff_to_string(Arena* scratch_arena,
                       Arena* string_arena,
                       const Diff* diff,
                       const String_View old_text_header,
                       const String_View new_text_header)
{

    local_array(Diff_Change, changes);

    Index current_chunk_index = 0;
    while (current_chunk_index < diff->chunks_count)
    {
        const Diff_Chunk* chunk = &diff->chunks[current_chunk_index];

        if (chunk->kind == DIFF_CHUNK_EQUAL)
        {
            current_chunk_index += 1;
            continue;
        }

        Diff_Change change = {0};
        change.old_region = chunk->old_region;
        change.new_region = chunk->new_region;

        current_chunk_index += 1;

        while (current_chunk_index < diff->chunks_count)
        {
            chunk = &diff->chunks[current_chunk_index];

            if (chunk->kind == DIFF_CHUNK_EQUAL)
            {
                break;
            }

            change.old_region.last_line_index = chunk->old_region.last_line_index;
            change.new_region.last_line_index = chunk->new_region.last_line_index;

            current_chunk_index += 1;
        }

        append_array(scratch_arena, changes, Diff_Change, change);
    }

    if (changes_count == 0)
    {
        return string_view("");
    }

    local_array(Diff_Hunk, hunks);

    for (Index change_index = 0;
         change_index < changes_count;
         ++change_index)
    {
        const Diff_Change* change = &changes[change_index];

        Bool should_create_new_hunk = (hunks_count == 0);
        if (!should_create_new_hunk)
        {
            const Diff_Change* previous_change = &changes[change_index - 1];

            const Index distance_between_changes = (change->old_region.first_line_index
                                                    - previous_change->old_region.last_line_index);

            if (distance_between_changes > 2 * DIFF_CONTEXT_SIZE_IN_LINES)
            {
                should_create_new_hunk = true;
            }
        }

        if (should_create_new_hunk)
        {
            Diff_Hunk hunk = {0};
            hunk.old_region.first_line_index = MAX(change->old_region.first_line_index - DIFF_CONTEXT_SIZE_IN_LINES, 0);
            hunk.new_region.first_line_index = MAX(change->new_region.first_line_index - DIFF_CONTEXT_SIZE_IN_LINES, 0);
            hunk.first_change_index = change_index;

            append_array(scratch_arena, hunks, Diff_Hunk, hunk);
        }

        Diff_Hunk* last_hunk = &hunks[hunks_count - 1];

        last_hunk->old_region.last_line_index = MIN(change->old_region.last_line_index + DIFF_CONTEXT_SIZE_IN_LINES,
                                                    diff->old_text.lines_count);
        last_hunk->new_region.last_line_index = MIN(change->new_region.last_line_index + DIFF_CONTEXT_SIZE_IN_LINES,
                                                    diff->new_text.lines_count);

        last_hunk->last_change_index = change_index + 1;
    }

    String_Builder builder = {0};
    create_string_builder(&builder, string_arena);

    append_string(&builder, "--- ");
    append_string(&builder, old_text_header);
    append_string(&builder, "\n");
    append_string(&builder, "+++ ");
    append_string(&builder, new_text_header);
    append_string(&builder, "\n");

    for (Index hunk_index = 0;
         hunk_index < hunks_count;
         ++hunk_index)
    {
        const Diff_Hunk* hunk = &hunks[hunk_index];

        const Index old_region_size = hunk->old_region.last_line_index - hunk->old_region.first_line_index;
        const Index new_region_size = hunk->new_region.last_line_index - hunk->new_region.first_line_index;

        const Index old_region_first_displayed_line_index = (old_region_size == 0
                                                             ? hunk->old_region.first_line_index
                                                             : hunk->old_region.first_line_index + 1);
        const Index new_region_first_displayed_line_index = (new_region_size == 0
                                                             ? hunk->new_region.first_line_index
                                                             : hunk->new_region.first_line_index + 1);

        append_string(&builder, format_string(scratch_arena,
                                              "@@ -{},{} +{},{} @@\n",
                                              old_region_first_displayed_line_index,
                                              old_region_size,
                                              new_region_first_displayed_line_index,
                                              new_region_size));

        Index old_region_index = hunk->old_region.first_line_index;
        Index new_region_index = hunk->new_region.first_line_index;

        for (Index change_index = hunk->first_change_index;
             change_index < hunk->last_change_index;
             ++change_index)
        {
            const Diff_Change* change = &changes[change_index];

            while (old_region_index < change->old_region.first_line_index)
            {
                diff_append_line(&builder,
                                 ' ',
                                 diff->old_text.lines[old_region_index]);

                old_region_index += 1;
                new_region_index += 1;
            }

            while (old_region_index < change->old_region.last_line_index)
            {
                diff_append_line(&builder,
                                 '-',
                                 diff->old_text.lines[old_region_index]);

                old_region_index += 1;
            }

            while (new_region_index < change->new_region.last_line_index)
            {
                diff_append_line(&builder,
                                 '+',
                                 diff->new_text.lines[new_region_index]);

                new_region_index += 1;
            }
        }

        while (old_region_index < hunk->old_region.last_line_index)
        {
            diff_append_line(&builder,
                             ' ',
                             diff->old_text.lines[old_region_index]);

            old_region_index += 1;
            new_region_index += 1;
        }
    }

    return string_builder_to_string(&builder);
}
