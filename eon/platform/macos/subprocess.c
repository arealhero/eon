#if !EON_PLATFORM_SUBPROCESS_INCLUDED
#    error Do not use this file directly. Include "<eon/platform/subprocess.h>" instead.
#endif

#include <eon/assert.h>
#include <eon/io.h>

#include <unistd.h>
#include <sys/wait.h>

internal String
read_from_fd_until_done(Arena* arena, const int fd)
{
    String result = {0};

    enum { BUFFER_SIZE = KiB(1), };
    char buffer[BUFFER_SIZE] = {0};

    Size bytes_read = 0;
    while ((bytes_read = read(fd, buffer, BUFFER_SIZE)) > 0)
    {
        String_View next_chunk = {0};
        next_chunk.data = buffer;
        next_chunk.length = bytes_read;

        result.data = reallocate(arena,
                                 result.data,
                                 char,
                                 result.length,
                                 result.length + bytes_read);
        copy_memory(as_bytes(result.data + result.length),
                    as_bytes(buffer),
                    bytes_read);

        result.length += bytes_read;
    }

    return result;
}

internal Spawn_Process_Result
platform_spawn_subprocess_and_wait_until_done(Arena* arena,
                                              const String_View executable,
                                              const String_View* arguments,
                                              const Size arguments_count)
{
    int stdout_pipe[2];
    if (pipe(stdout_pipe) == -1)
    {
        FAIL("[subprocess] Failed to create stdout pipe");
    }

    int stderr_pipe[2];
    if (pipe(stderr_pipe) == -1)
    {
        FAIL("[subprocess] Failed to create stderr pipe");
    }

    const pid_t command_process_id = fork();
    if (command_process_id == 0)
    {
        // NOTE(vlad): Child process.

        if (dup2(stdout_pipe[1], STDOUT_FD) == -1)
        {
            FAIL("Failed to pipe stdout to parent process");
        }

        if (dup2(stderr_pipe[1], STDERR_FD) == -1)
        {
            FAIL("Failed to pipe stderr to parent process");
        }

        // NOTE(vlad): We won't read from stdout and stderr.
        close(stdout_pipe[0]);
        close(stderr_pipe[0]);

        // NOTE(vlad): Duplicated by STDOUT_FD and STDERR_FD, thus no longer needed.
        close(stdout_pipe[1]);
        close(stderr_pipe[1]);

        char* executable_as_c_string = to_c_string(arena, executable);
        char** arguments_as_c_strings = allocate_array(arena,
                                                       arguments_count + 2,
                                                       char*);

        arguments_as_c_strings[0] = executable_as_c_string;
        for (Index argument_index = 0;
             argument_index < arguments_count;
             ++argument_index)
        {
            arguments_as_c_strings[argument_index + 1] = to_c_string(arena, arguments[argument_index]);
        }
        arguments_as_c_strings[arguments_count + 1] = NULL;

        if (execvp(executable_as_c_string, arguments_as_c_strings) == -1)
        {
            FAIL("[subprocess] execve failed");
        }

        UNREACHABLE();
    }

    // NOTE(vlad): Parent process.

    // NOTE(vlad): We won't write to stdout and stderr of the child.
    close(stdout_pipe[1]);
    close(stderr_pipe[1]);

    const String child_stdout = read_from_fd_until_done(arena,
                                                        stdout_pipe[0]);
    const String child_stderr = read_from_fd_until_done(arena,
                                                        stderr_pipe[0]);

    s32 status;
    waitpid(command_process_id, &status, 0);

    Spawn_Process_Result result = {0};
    result.status = SPAWN_PROCESS_OK;
    result.stdout = string_view(child_stdout);
    result.stderr = string_view(child_stderr);

    if (WIFEXITED(status))
    {
        result.exit_code = WEXITSTATUS(status);
    }
    else if (WIFSIGNALED(status))
    {
        // NOTE(vlad): Subprocess crashed.
        result.exit_code = WTERMSIG(status);
    }
    else if (WIFSTOPPED(status))
    {
        // NOTE(vlad): Subprocess was stopped.
        result.exit_code = WSTOPSIG(status);
    }

    return result;
}
