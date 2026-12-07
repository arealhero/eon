#pragma once

#include <eon/build_info.h>
#include <eon/types.h>

struct Compilation_Context;

struct Symbol;
typedef Index Symbol_Id;
enum
{
    UNDEFINED_SYMBOL_ID = 0,
    INVALID_SYMBOL_ID = 1,
};

struct Type;
struct Type_Id
{
    Index index;
};
typedef struct Type_Id Type_Id;

struct Lexical_Scope;
typedef Index Lexical_Scope_Id;
enum
{
    INVALID_LEXICAL_SCOPE_ID = 0,
    GLOBAL_LEXICAL_SCOPE_ID = 1,
};

struct Tac_Function_Label_Id
{
    Index index;
};
typedef struct Tac_Function_Label_Id Tac_Function_Label_Id;

struct Tac_Label_Id
{
    Index index;
};
typedef struct Tac_Label_Id Tac_Label_Id;

struct Tac_Instruction;

enum
{
    INVALID_TAC_INDEX = 0,
};

// FIXME(vlad): Remove these?
struct Cfg_Block_Id
{
    Index index;
};
typedef struct Cfg_Block_Id Cfg_Block_Id;

struct Cfg_Block;

enum Target_Architecture
{
    TARGET_ARCH_X86_64,
    TARGET_ARCH_AARCH64,
};
typedef enum Target_Architecture Target_Architecture;

enum Calling_Convention
{
    CALLING_CONVENTION_UNKNOWN = 0,
    CALLING_CONVENTION_SYSV_X64,
    CALLING_CONVENTION_MICROSOFT_X64,
};
typedef enum Calling_Convention Calling_Convention;

enum Object_File_Type
{
    OBJECT_FILE_ELF64 = 0,
    OBJECT_FILE_PE64,
    OBJECT_FILE_MACH_O,
};
typedef enum Object_File_Type Object_File_Type;

// NOTE(vlad): DO NOT REORDER COMPARISON KINDS.
//
//             They are listed in this specific order so we can easily swap the comparison kind with a simple 'kind ^ 1'.
//
//             For example,
//
//                 lhs < rhs
//
//             should become
//
//                 rhs > lhs
//
//             to retain the correctness after arguments swapping, and that can be achieved with the aforementioned
//             simple xor operation on the comparison kind.
//
//             Maybe in future we will change this order (e.g. for an easier condition negation during the 'if'
//             statement's branches swapping), but that is a story for another day when we will implement optimizations.
enum Comparison_Kind
{
    COMPARISON_EQUAL = 0,
    COMPARISON_NOT_EQUAL,

    COMPARISON_UNSIGNED_LESS,
    COMPARISON_UNSIGNED_GREATER,
    COMPARISON_UNSIGNED_LESS_OR_EQUAL,
    COMPARISON_UNSIGNED_GREATER_OR_EQUAL,

    COMPARISON_SIGNED_LESS,
    COMPARISON_SIGNED_GREATER,
    COMPARISON_SIGNED_LESS_OR_EQUAL,
    COMPARISON_SIGNED_GREATER_OR_EQUAL,
};
typedef enum Comparison_Kind Comparison_Kind;

#if ARCH_X86_64
#    define DEFAULT_TARGET_ARCHITECTURE TARGET_ARCH_X86_64
#elif ARCH_ARM64
#    define DEFAULT_TARGET_ARCHITECTURE TARGET_ARCH_X86_64
// FIXME(vlad): Use the actual target architecture.
// #    define DEFAULT_TARGET_ARCHITECTURE TARGET_ARCH_AARCH64
#else
#    error This architecture is not supported yet.
#endif

#if ARCH_X86_64
#    if OS_WINDOWS
#        define DEFAULT_CALLING_CONVENTION CALLING_CONVENTION_MICROSOFT_X64
#    elif OS_LINUX
#        define DEFAULT_CALLING_CONVENTION CALLING_CONVENTION_SYSV_X64
#    else
#        error This OS is not supported yet.
#    endif
#elif ARCH_ARM64
#    if OS_MAC
STATIC_ASSERT(DEFAULT_TARGET_ARCHITECTURE == TARGET_ARCH_X86_64);
#        define DEFAULT_CALLING_CONVENTION CALLING_CONVENTION_SYSV_X64
#    else
#        error This OS is not supported yet.
#    endif
#else
#    error This architecture is not supported yet.
#endif

#if OS_LINUX
#    define DEFAULT_OBJECT_FILE_TYPE OBJECT_FILE_ELF64
#elif OS_WINDOWS
#    define DEFAULT_OBJECT_FILE_TYPE OBJECT_FILE_PE64
#elif OS_MAC
#    define DEFAULT_OBJECT_FILE_TYPE OBJECT_FILE_MACH_O
#else
#    error This OS is not supported yet.
#endif
