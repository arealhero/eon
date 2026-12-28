#include <eon/io.h>
#include <eon/static_assert.h>

#include <eon/compiler/builtins.h>

#include <eon/platform/linux/linux_interface.h>

// NOTE(vlad): Compiler can choose to emit a call to 'memset' when we initialize a struct
//             to zero like this: 'Struct var = {0};' (yes, even when '-fno-builtin' flag was provided).
//             Since we do not use libc, we need to provide the 'memset' ourselves.
//
//             Also we cannot mark it as internal *sigh*.
void*
memset(void* ptr,
       int value,
       const USize number_of_bytes)
{
    Byte* memory = as_bytes(ptr);

    for (USize i = 0;
         i < number_of_bytes;
         ++i)
    {
        memory[i] = (Byte)(value);
    }

    return ptr;
}

void*
memcpy(void* destination,
       const void* source,
       USize number_of_bytes)
{
    const Byte* from = (const Byte*)(source);
    Byte* to = as_bytes(destination);

    for (USize i = 0;
         i < number_of_bytes;
         ++i)
    {
        to[i] = from[i];
    }

    return destination;
}

internal int
eon_main(const String_View* arguments, const Size arguments_count);

__asm__(".globl _start                \n"
        "_start:                      \n"
        "    xor %ebp, %ebp           \n" // NOTE(vlad): Marking outermost frame (ABI requirement).
        "    mov %rsp, %rdi           \n"
        "    and $-16, %rsp           \n" // NOTE(vlad): Aligning stack to 16 bytes.
        "    call linux_runtime_start \n"
        "    int3                     \n");

global_variable const char* const* global_environment;
global_variable const unsigned long* global_kernel_aux_vector;

internal inline u64
get_value_from_kernel_aux_vector(const u64 key)
{
    SILENT_ASSERT(global_kernel_aux_vector != NULL, "Kernel aux vector was not initialized.");

    for (Index i = 0;
         global_kernel_aux_vector[i] != AT_NULL;
         i += 2)
    {
        if (global_kernel_aux_vector[i] == key)
        {
            return global_kernel_aux_vector[i + 1];
        }
    }

    return 0;
}

maybe_unused internal const char* const*
get_current_environment(void)
{
    return global_environment;
}

// NOTE(vlad): Setting up the stack protector.

struct Thread_Control_Block
{
    u64 padding[5];
    u64 stack_guard;
};
typedef struct Thread_Control_Block Thread_Control_Block;

global_variable Thread_Control_Block global_thread_control_block;

STATIC_ASSERT(compiler_offset_of(Thread_Control_Block, stack_guard) == 0x28);

without_stack_protector void
init_stack_protector(void)
{
    const u64 FALLBACK_CANARY_VALUE = 0xdeadbeefcafe0000;

    if (arch_prctl(ARCH_SET_FS, &global_thread_control_block) < 0)
    {
        print_message_directly_to_stdout("Error: arch_ptrctl(ARCH_SET_FS) failed during stack protector initialization");
        exit(1);
    }

    // NOTE(vlad): Trying to get the random value from the kernel's aux vector.
    u64 canary_value = get_value_from_kernel_aux_vector(AT_RANDOM);

    // NOTE(vlad): If that failed, we try to call the 'getrandom' syscall.
    if (canary_value == 0)
    {
        getrandom(as_bytes(&canary_value), size_of(canary_value), 0);
    }

    // NOTE(vlad): glibc convention: LSB = 0.
    canary_value &= ~(u64)(0xff);

    // NOTE(vlad): If canary value is still zero, we fall back to the hardcoded value.
    if (canary_value == 0)
    {
        canary_value = FALLBACK_CANARY_VALUE;
    }

    global_thread_control_block.stack_guard = canary_value;
}

no_return void
__stack_chk_fail(void)
{
    FAIL("*** Stack smashing detected ***\n");
    exit(127);
}

// TODO(vlad): Write a test for stack smashing: just call this function
//
//                 internal void
//                 smash_stack(void)
//                 {
//                     volatile char buffer[8];
//                      __asm__ volatile (
//                         "movq  %0, %%rdi\n"
//                         "movabsq $0x4141414141414141, %%rax\n"
//                         "movq  %%rax, (%%rdi)\n"
//                         "movq  %%rax, 8(%%rdi)\n"
//                         :
//                         : "r"(buffer)
//                         : "rax", "rdi", "memory"
//                     );
//                 }
//

internal int
platform_entry_point(const int argc, const char* const argv[])
{
    // NOTE(vlad): Initializing LINUX_PAGE_SIZE.
    LINUX_PAGE_SIZE = (Size)(get_value_from_kernel_aux_vector(AT_PAGESZ));
    SILENT_ASSERT(LINUX_PAGE_SIZE != 0, "Failed to get PAGE_SIZE");

    init_io_state(GiB(1));

    const Size number_of_bytes_to_allocate = size_of(String_View) * argc;

    String_View* arguments = mmap(NULL,
                                  (USize)number_of_bytes_to_allocate,
                                  PROT_READ | PROT_WRITE,
                                  MAP_PRIVATE|MAP_ANONYMOUS,
                                  -1,
                                  0);
    const Size arguments_count = argc;

    for (Index argument_index = 0;
         argument_index < arguments_count;
         ++argument_index)
    {
        arguments[argument_index] = string_view(argv[argument_index]);
    }
    const int return_code = eon_main(arguments, arguments_count);

    deinit_io_state();

    return return_code;
}

no_return without_stack_protector void
linux_runtime_start(long* stack_pointer)
{
    const int argc = (int)(stack_pointer[0]);
    const char* const* argv = (const char* const*)(stack_pointer + 1);

    global_environment = (const char* const*)(stack_pointer + 1 + argc + 1);

    // NOTE(vlad): Setting a pointer to the kernel aux vector.
    {
        const char* const* aux = global_environment;
        while (*aux != NULL)
        {
            aux += 1;
        }

        global_kernel_aux_vector = (const unsigned long*)(aux + 1);
    }

    init_stack_protector();
    const int return_code = platform_entry_point(argc, argv);
    exit(return_code);
}
