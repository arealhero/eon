#!/bin/sh

rm -rf build
mkdir -p build

set -e

ENABLE_ASAN=1
USE_GCC=0

IS_MACOS=0
if [ $(uname) = "Darwin" ];
then
    IS_MACOS=1
fi

if [ $IS_MACOS -eq 1 ];
then
    # NOTE(vlad): https://stackoverflow.com/a/70209891
    export MallocNanoZone=0

    if [ $USE_GCC -eq 0 ];
    then
        macos_version=$(sw_vers -productVersion)
        major=$(echo "$macos_version" | cut -d. -f1)
        minor=$(echo "$macos_version" | cut -d. -f2)
        patch=$(echo "$macos_version" | cut -d. -f3)

        clang_version=$(clang --version | head -n 1 | awk '{print $4}')

        if [ "$major" -eq 26 ] && [ "$minor" -gt 4 ] && [ "$clang_version" = "17.0.0" ]; then
            # NOTE(vlad): ASAN deadlocks on these versions. I reproduced this deadlock on Tahoe 26.5.2 (2026-07-12).
            #             @ref: https://github.com/fragcolor-xyz/shards/blob/devel/CLAUDE.md#clt-26x-addresssanitizer-deadlocks-at-startup
            if [ $ENABLE_ASAN -eq 1 ]; then
                echo "ASAN is broken on this version of macOS."
                exit 1
            fi
        fi
    fi
fi

compiler_warnings="
  -pedantic
  -Wall
  -Wextra
  -Werror
  -Wconversion
  -Wshadow
  -Wunreachable-code

  -Wno-error=unused-function
  -Wno-error=unused-variable
  -Wno-error=unused-parameter
"

compiler_common_flags="
  -std=gnu11
  -O0
  -ggdb
  -I.
  -fno-omit-frame-pointer
"

if [ $USE_GCC -eq 1 ];
then
    compiler_common_flags="$compiler_common_flags -fno-builtin"
else
    compiler_warnings="$compiler_warnings -Wno-variadic-macro-arguments-omitted"
fi

if [ $ENABLE_ASAN -eq 1 ];
then
    compiler_common_flags="$compiler_common_flags -fsanitize=address -DEON_WITH_CRT=1"
else
    if [ $IS_MACOS -eq 1 ];
    then
        # TODO(vlad): Enable '-nostdinc' flag here.
        compiler_common_flags="$compiler_common_flags -ffreestanding -nostdlib -nodefaultlibs -fno-builtin -lSystem"
    else
        compiler_common_flags="$compiler_common_flags -ffreestanding -nostdlib -nodefaultlibs -nostdinc -fno-builtin"
    fi
fi

if [ $USE_GCC -eq 1 ];
then
    compiler_warnings="$compiler_warnings -Wno-type-limits"
else
    compiler_common_flags="$compiler_common_flags -ferror-limit=0"
fi

compile()
{
    echo
    echo "Compiling '$1'"
    TIMEFORMAT="Compilation took %2R seconds"

    if [ $USE_GCC -eq 1 ];
    then
        time gcc $compiler_common_flags $compiler_warnings $@
    else
        time clang $compiler_common_flags $compiler_warnings $@
    fi
}

mkdir -p build/grammar
compile grammar/check_grammar_soundness.c -o build/grammar/check_grammar_soundness

./build/grammar/check_grammar_soundness grammar/eon-grammar

mkdir -p build/utils
compile utils/inspect-executable.c -o build/utils/inspect-executable

compile eon.c -o build/eon

# build/eon foo.eon
# SDK="$(xcrun --sdk macosx --show-sdk-path)"
# ld -arch x86_64 foo.o -syslibroot "$SDK" -lSystem -o foo
# ./foo
# exit

compile_and_run_unit_test()
{
    test_filename="$1"
    test_dir=$(dirname "$test_filename")
    test_name=$(basename -s _ut.c "$test_filename")

    shift
    additional_flags="$@"

    mkdir -p "build/tests/$test_dir"

    compile "$test_filename" -o "build/tests/$test_dir/$test_name" \
            $additional_flags

    if [ "$test_dir" = "." ];
    then
        reported_test_name="$test_name"
    else
        reported_test_name="$test_dir/$test_name"
    fi

    echo "Running tests in '$reported_test_name'"
    "./build/tests/$test_dir/$test_name" --hide-stats
}

compile_and_run_unit_test eon/argument_parser_ut.c
compile_and_run_unit_test eon/containers_ut.c
compile_and_run_unit_test eon/diff_ut.c
compile_and_run_unit_test eon/hash_table_ut.c
compile_and_run_unit_test eon/memory_ut.c
compile_and_run_unit_test eon/string_ut.c

if [ $ENABLE_ASAN -eq 1 ];
then
    compile_and_run_unit_test eon/sanitizers/asan_ut.c -fsanitize=address -fsanitize-recover=address 2>/dev/null
fi

mkdir -p build/tests/parser
compile tests/parser/run_parser_test.c -o build/tests/parser/run_parser_test

run_parser_test()
{
    test_directory="$1"

    shift
    additional_flags="$@"

    echo
    echo "Running parser test '$test_directory'"
    "build/tests/parser/run_parser_test" "$test_directory" $additional_flags
}

echo
echo " === Running parser tests ==="

run_parser_test tests/parser/expressions
run_parser_test tests/parser/function-definitions
run_parser_test tests/parser/statements

echo
echo " === Running unit tests ==="

compile_and_run_unit_test eon_lexer_ut.c
compile_and_run_unit_test eon_ast_ut.c
compile_and_run_unit_test eon_lexical_scopes_ut.c
compile_and_run_unit_test eon_types_ut.c
compile_and_run_unit_test eon_tac_ut.c
compile_and_run_unit_test eon_cfg_ut.c
compile_and_run_unit_test eon_ssa_ut.c

mkdir -p build/tests/pipeline
compile tests/pipeline/run_pipeline_test.c -o build/tests/pipeline/run_pipeline_test

run_pipeline_test()
{
    test_directory="$1"

    shift
    additional_flags="$@"

    echo
    echo "Running pipeline test '$test_directory'"
    "build/tests/pipeline/run_pipeline_test" "$test_directory" $additional_flags
}

echo
echo " === Running pipeline tests ==="

run_pipeline_test tests/pipeline/bitwise-operations
run_pipeline_test tests/pipeline/cast-constant-folding
run_pipeline_test tests/pipeline/casts
run_pipeline_test tests/pipeline/constant-folding
run_pipeline_test tests/pipeline/fibonacci-with-recursion
run_pipeline_test tests/pipeline/foreign-functions
run_pipeline_test tests/pipeline/foreign-functions-abi-normalization
run_pipeline_test tests/pipeline/general-cases
run_pipeline_test tests/pipeline/loops
run_pipeline_test tests/pipeline/parallel-copy
run_pipeline_test tests/pipeline/pointers-basic

run_pipeline_test tests/pipeline/regressions/if-statement-with-return
run_pipeline_test tests/pipeline/regressions/nested-if-statement
run_pipeline_test tests/pipeline/regressions/while-loop-with-break-and-continue
run_pipeline_test tests/pipeline/regressions/while-loop-with-dead-code-before-it

mkdir -p build/tests/general
compile tests/general/run_general_test.c -o build/tests/general/run_general_test

run_general_test()
{
    test_directory="$1"

    shift
    additional_flags="$@"

    mkdir -p "build/$test_directory"

    echo
    echo "Running general test '$test_directory'"
    "build/tests/general/run_general_test" --compiler build/eon "$test_directory" $additional_flags
}

echo
echo " === Running general tests ==="

run_general_test tests/general/bitwise-operations
run_general_test tests/general/expressions
run_general_test tests/general/factorial-with-recursion
run_general_test tests/general/factorial-without-recursion
run_general_test tests/general/fibonacci-with-recursion
run_general_test tests/general/fibonacci-without-recursion
run_general_test tests/general/integer-abi-call-result-normalization
run_general_test tests/general/integer-abi-parameter-normalization
run_general_test tests/general/integer-comparisons
run_general_test tests/general/integer-literal-negations
run_general_test tests/general/integer-negations
run_general_test tests/general/integer-signed-loads
run_general_test tests/general/integer-signed-wraparounds
run_general_test tests/general/integer-unsigned-wraparounds
run_general_test tests/general/pointers-basic
run_general_test tests/general/stack-slots-basic

run_general_test tests/general/casts/integer-16-bit-casts
run_general_test tests/general/casts/integer-32-bit-boundary
run_general_test tests/general/casts/integer-8-bit-zero-extension
run_general_test tests/general/casts/integer-negative-number-truncation
run_general_test tests/general/casts/integer-sign-extension
run_general_test tests/general/casts/integer-sign-extension-chain
run_general_test tests/general/casts/integer-truncate
run_general_test tests/general/casts/integer-unsigned-comparisons
run_general_test tests/general/casts/sum-with-u8-counter

run_error_test()
{
    run_general_test $@ --expect-compilation-failure
}

run_error_test tests/general/errors/syntax/empty-file
run_error_test tests/general/errors/syntax/sole-identifier
run_error_test tests/general/errors/syntax/unexpected-identifier
run_error_test tests/general/errors/syntax/wildcard-in-expressions

run_error_test tests/general/errors/type-system

# FIXME(vlad): Add Linux test.
if [ $IS_MACOS -eq 1 ];
then
    run_general_test tests/general/macos-foreign-functions
else
    run_general_test tests/general/linux/foreign-functions
fi
