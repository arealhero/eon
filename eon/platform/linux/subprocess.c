#if !EON_PLATFORM_SUBPROCESS_INCLUDED
#    error Do not use this file directly. Include "<eon/platform/subprocess.h>" instead.
#endif

#include <eon/assert.h>
#include <eon/io.h>

#include "linux_interface.h"
#include "environment.h"

internal String
read_from_fd_until_done(Arena* arena, const int fd)
{
    String result = {0};

    enum { BUFFER_SIZE = KiB(1), };
    char buffer[BUFFER_SIZE] = {0};

    Size bytes_read = 0;
    while ((bytes_read = read(fd, buffer, BUFFER_SIZE)) > 0)
    {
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

        const char* executable_as_c_string = NULL;

        if (starts_with(executable, "/"))
        {
            executable_as_c_string = to_c_string(arena, executable);
        }
        else
        {
            Bool executable_filename_contains_a_slash = false;
            for (Index i = 0;
                 i < executable.length;
                 ++i)
            {
                if (executable.data[i] == '/')
                {
                    executable_filename_contains_a_slash = true;
                    break;
                }
            }

            if (executable_filename_contains_a_slash)
            {
                // NOTE(vlad): This is a relative path, so we need to get
                //             the current working directory and prepend the
                //             executable filename with it.

                const Size initial_cwd_size_in_bytes = 128;

                char* cwd_buffer = NULL;
                Size old_buffer_size = 0;

                while (true)
                {
                    const Size new_buffer_size = MAX(old_buffer_size * 2, initial_cwd_size_in_bytes);
                    cwd_buffer = reallocate(arena, cwd_buffer, char, old_buffer_size, new_buffer_size);

                    const long result = getcwd(cwd_buffer, (unsigned long)(new_buffer_size));

                    if (result >= 0)
                    {
                        break;
                    }
                    else if (result != -ERANGE)
                    {
                        println("Error: getcwd() failed with error code {}", result);
                        FAIL("[subprocess] getcwd() failed");
                    }

                    old_buffer_size = new_buffer_size;
                }

                const String_View cwd = string_view(cwd_buffer);

                char* candidate_executable = allocate_array(arena,
                                                            cwd.length + 1 + executable.length + 1,
                                                            char);
                copy_memory(as_bytes(candidate_executable),
                            as_bytes(cwd.data),
                            cwd.length);

                candidate_executable[cwd.length] = '/';

                copy_memory(as_bytes(candidate_executable) + cwd.length + 1,
                            as_bytes(executable.data),
                            executable.length);

                candidate_executable[cwd.length + 1 + executable.length] = '\0';

                if (access(candidate_executable, X_OK) == 0)
                {
                    // NOTE(vlad): Executable found.
                    executable_as_c_string = candidate_executable;
                }
                else
                {
                    println("Error: executable '{}' was not found in the current working directory '{}'.",
                            executable,
                            cwd);
                    FAIL("[subprocess] Failed to find executable.");
                }
            }
            else
            {
                // NOTE(vlad): This is not a relative path, so we need to
                //             search the PATH env variable to find the executable.

                const String_View path = find_variable_in_environment(string_view("PATH"));

                if (strings_are_equal(path, ""))
                {
                    println("Error: PATH env variable is either not set or empty.\n"
                            "\n"
                            "That said, we won't be able to find the requested program '{}' to execute it.\n"
                            "\n"
                            "To fix this error, either provide the PATH variable to the program "
                            "or use the relative/absoulte executable filename.",
                            executable);
                    INTERNAL_abort();
                }

                Index directory_start_index = 0;
                while (directory_start_index < path.length)
                {
                    Index semicolon_index = directory_start_index;

                    while (semicolon_index < path.length && path.data[semicolon_index] != ':')
                    {
                        semicolon_index += 1;
                    }

                    String_View candidate_directory = {0};
                    candidate_directory.data = path.data + directory_start_index;
                    candidate_directory.length = semicolon_index - directory_start_index;

                    if (candidate_directory.length == 0)
                    {
                        String highlight_string = {0};
                        highlight_string.data = allocate_array(arena, directory_start_index + 1, char);
                        highlight_string.length = directory_start_index + 1;

                        for (Index i = 0;
                             i < highlight_string.length - 1;
                             ++i)
                        {
                            highlight_string.data[i] = ' ';
                        }
                        highlight_string.data[highlight_string.length - 1] = '^';

                        println("Error: empty PATH entry detected:\n"
                                "  {}\n"
                                "  {}\n"
                                "That is a legacy POSIX feature: empty PATH entry is treated like the current working "
                                "directory. This feature is considered harmful: for example, it can be used to invoke "
                                "the './ls' even if the plain 'ls' was provided.\n"
                                "\n"
                                "That said, we decided to explicitly remove its support.\n"
                                "\n"
                                "To fix this issue, please remove this entry from the PATH env variable of this program. "
                                "If you really want to include the cwd into the PATH, use something like this:\n"
                                "\n"
                                "    PATH=\"$PATH:$(pwd)\" <program> [arguments...]",
                                path,
                                highlight_string);

                        INTERNAL_abort();
                    }

                    char* candidate_executable = allocate_array(arena,
                                                                candidate_directory.length + 1 + executable.length + 1,
                                                                char);
                    copy_memory(as_bytes(candidate_executable),
                                as_bytes(candidate_directory.data),
                                candidate_directory.length);

                    candidate_executable[candidate_directory.length] = '/';

                    copy_memory(as_bytes(candidate_executable) + candidate_directory.length + 1,
                                as_bytes(executable.data),
                                executable.length);

                    candidate_executable[candidate_directory.length + 1 + executable.length] = '\0';

                    if (access(candidate_executable, X_OK) == 0)
                    {
                        executable_as_c_string = candidate_executable;
                        break;
                    }

                    directory_start_index = semicolon_index + 1;
                }
            }
        }

        ASSERT(executable_as_c_string != NULL);

        const char** arguments_as_c_strings = allocate_array(arena,
                                                             arguments_count + 2,
                                                             const char*);

        arguments_as_c_strings[0] = executable_as_c_string;
        for (Index argument_index = 0;
             argument_index < arguments_count;
             ++argument_index)
        {
            arguments_as_c_strings[argument_index + 1] = to_c_string(arena, arguments[argument_index]);
        }
        arguments_as_c_strings[arguments_count + 1] = NULL;

        const char* const* environment = get_current_environment();

        if (execve(executable_as_c_string,
                   arguments_as_c_strings,
                   environment) < 0)
        {
            FAIL("[subprocess] execve() failed.");
        }

        UNREACHABLE();
    }
    else if (command_process_id == -1)
    {
        FAIL("[subprocess] fork() failed.");
    }

    // NOTE(vlad): Parent process.

    // NOTE(vlad): We won't write to stdout and stderr of the child.
    close(stdout_pipe[1]);
    close(stderr_pipe[1]);

    const String child_stdout = read_from_fd_until_done(arena,
                                                        stdout_pipe[0]);
    const String child_stderr = read_from_fd_until_done(arena,
                                                        stderr_pipe[0]);

    s32 status = 0;
    {
        const pid_t result = waitpid(command_process_id, &status, 0);
        if (result != command_process_id)
        {
            println("Error: waitpid() failed with error code {}", result);
            FAIL("[subprocess] waitpid() failed");
        }
    }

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
