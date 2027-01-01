@echo off
setlocal

set ERROR_ON=1

set ENABLE_ASAN=1
set USE_CLANG=1

REM FIXME: Remove no-c23-extensions suppression. AFAIK we only need to remove __VA_OPT__ in 'macros.h'.
set "clang_warnings=-pedantic -Wall -Wextra -Werror -Wconversion -Wshadow -Wunreachable-code -Wno-c23-extensions -Wno-error=unused-function -Wno-error=unused-variable -Wno-error=unused-parameter"
set "clang_common_flags=-std=gnu11 -I. -ferror-limit=0 -O0 -fno-omit-frame-pointer -g -gcodeview"

set "cl_warnings=/W4 /WX /wd4146 /wd4210 /wd4310"
set "cl_common_flags=/std:c11 /Od /Zi /Zo /I. /nologo"
set "cl_link_flags=/link /INCREMENTAL:NO"

if exist build rmdir /S /Q build
if not exist build mkdir build
if not exist build\grammar mkdir build\grammar
if not exist build\utils mkdir build\utils
if not exist build\tests mkdir build\tests
if not exist build\tests\eon mkdir build\tests\eon
if not exist build\tests\eon\sanitizers mkdir build\tests\eon\sanitizers

if %ENABLE_ASAN% EQU 1 (
   REM NOTE: '-D_WIN32_WINNT=0x0501' forces compiler to use APIs that are compatible with Windows XP.
   REM @ref: https://www.yoctopuce.com/EN/article/running-on-an-antique-windows-xp
   set "clang_common_flags=%clang_common_flags% -fsanitize=address -DEON_WITH_CRT=1 -fuse-ld=lld -D_DLL -D_WIN32_WINNT=0x0501 -lmsvcrt"
   set "cl_common_flags=%cl_common_flags% /fsanitize=address /DEON_WITH_CRT=1"
) else (
   set "clang_common_flags=%clang_common_flags% -nostartfiles -nostdlib -nodefaultlibs -fno-builtin -lkernel32 eon\platform\win32\clang\chkstk.s -Wl,/ENTRY:platform_entry_point -Wl,/SUBSYSTEM:CONSOLE"

   if %USE_CLANG% EQU 0 (
      echo Compiling 'chkstk.asm'
      pushd build\
      ml64 /nologo ..\eon\platform\win32\msvc\chkstk.asm /c
      popd

      set "cl_common_flags=%cl_common_flags% /Zl /GS-"
      set "cl_link_flags=%cl_link_flags% /NODEFAULTLIB /ENTRY:platform_entry_point /SUBSYSTEM:CONSOLE kernel32.lib build\chkstk.obj"
   )
)

call :compile grammar\check_grammar_soundness.c build\grammar\check_grammar_soundness || exit /B 1
call :compile utils\inspect-executable.c build\utils\inspect-executable || exit /B 1
call :compile eon.c build\eon || exit /B 1

build\grammar\check_grammar_soundness.exe grammar\eon-grammar || exit /B 1

call :compile_and_run_unit_test eon\argument_parser_ut.c || exit /B 1
call :compile_and_run_unit_test eon\containers_ut.c || exit /B 1
call :compile_and_run_unit_test eon\diff_ut.c || exit /B 1
call :compile_and_run_unit_test eon\hash_table_ut.c || exit /B 1
call :compile_and_run_unit_test eon\memory_ut.c || exit /B 1
call :compile_and_run_unit_test eon\string_ut.c || exit /B 1

if %ENABLE_ASAN% EQU 1 (
   call :compile_and_run_unit_test eon\sanitizers\asan_ut.c 2>NUL || exit /B 1
)

echo.
echo === Running parser tests ===

if not exist build\tests\parser mkdir build\tests\parser
call :compile tests\parser\run_parser_test.c build\tests\parser\run_parser_test || exit /B 1

call :run_parser_test tests\parser\expressions || exit /B 1
call :run_parser_test tests\parser\function-definitions || exit /B 1
call :run_parser_test tests\parser\statements || exit /B 1

echo.
echo === Running unit tests ===

call :compile_and_run_unit_test eon_lexer_ut.c || exit /B 1
call :compile_and_run_unit_test eon_ast_ut.c || exit /B 1
call :compile_and_run_unit_test eon_lexical_scopes_ut.c || exit /B 1
call :compile_and_run_unit_test eon_types_ut.c || exit /B 1
call :compile_and_run_unit_test eon_tac_ut.c || exit /B 1
call :compile_and_run_unit_test eon_cfg_ut.c || exit /B 1
call :compile_and_run_unit_test eon_ssa_ut.c || exit /B 1

echo.
echo === Running pipeline tests ===

if not exist build\tests\pipeline mkdir build\tests\pipeline
call :compile tests\pipeline\run_pipeline_test.c build\tests\pipeline\run_pipeline_test || exit /B 1

call :run_pipeline_test tests\pipeline\bitwise-operations || exit /B 1
call :run_pipeline_test tests\pipeline\cast-constant-folding || exit /B 1
call :run_pipeline_test tests\pipeline\casts || exit /B 1
call :run_pipeline_test tests\pipeline\constant-folding || exit /B 1
call :run_pipeline_test tests\pipeline\fibonacci-with-recursion || exit /B 1
call :run_pipeline_test tests\pipeline\foreign-functions || exit /B 1
call :run_pipeline_test tests\pipeline\foreign-functions-abi-normalization || exit /B 1
call :run_pipeline_test tests\pipeline\general-cases || exit /B 1
call :run_pipeline_test tests\pipeline\loops || exit /B 1
call :run_pipeline_test tests\pipeline\parallel-copy || exit /B 1
call :run_pipeline_test tests\pipeline\pointers-basic || exit /B 1

call :run_pipeline_test tests\pipeline\regressions\if-statement-with-return || exit /B 1
call :run_pipeline_test tests\pipeline\regressions\nested-if-statement || exit /B 1
call :run_pipeline_test tests\pipeline\regressions\while-loop-with-break-and-continue || exit /B 1
call :run_pipeline_test tests\pipeline\regressions\while-loop-with-dead-code-before-it || exit /B 1

echo.
echo === Running general tests ===

if not exist build\tests\general mkdir build\tests\general
call :compile tests\general\run_general_test.c build\tests\general\run_general_test || exit /B 1

call :run_general_test tests\general\bitwise-operations || exit /B 1
call :run_general_test tests\general\expressions || exit /B 1
call :run_general_test tests\general\factorial-with-recursion || exit /B 1
call :run_general_test tests\general\factorial-without-recursion || exit /B 1
call :run_general_test tests\general\fibonacci-with-recursion || exit /B 1
call :run_general_test tests\general\fibonacci-without-recursion || exit /B 1
call :run_general_test tests\general\integer-abi-call-result-normalization || exit /B 1
call :run_general_test tests\general\integer-abi-parameter-normalization || exit /B 1
call :run_general_test tests\general\integer-comparisons || exit /B 1
call :run_general_test tests\general\integer-literal-negations || exit /B 1
call :run_general_test tests\general\integer-negations || exit /B 1
call :run_general_test tests\general\integer-signed-loads || exit /B 1
call :run_general_test tests\general\integer-signed-wraparounds || exit /B 1
call :run_general_test tests\general\integer-unsigned-wraparounds || exit /B 1
call :run_general_test tests\general\pointers-basic || exit /B 1
call :run_general_test tests\general\stack-slots-basic || exit /B 1

call :run_general_test tests\general\casts\integer-16-bit-casts || exit /B 1
call :run_general_test tests\general\casts\integer-32-bit-boundary || exit /B 1
call :run_general_test tests\general\casts\integer-8-bit-zero-extension || exit /B 1
call :run_general_test tests\general\casts\integer-negative-number-truncation || exit /B 1
call :run_general_test tests\general\casts\integer-sign-extension || exit /B 1
call :run_general_test tests\general\casts\integer-sign-extension-chain || exit /B 1
call :run_general_test tests\general\casts\integer-truncate || exit /B 1
call :run_general_test tests\general\casts\integer-unsigned-comparisons || exit /B 1
call :run_general_test tests\general\casts\sum-with-u8-counter || exit /B 1

call :run_error_test tests\general\errors\syntax\empty-file || exit /B 1
call :run_error_test tests\general\errors\syntax\sole-identifier || exit /B 1
call :run_error_test tests\general\errors\syntax\unexpected-identifier || exit /B 1
call :run_error_test tests\general\errors\syntax\wildcard-in-expressions || exit /B 1

call :run_error_test tests\general\errors\type-system || exit /B 1

call :run_general_test tests\general\win32-foreign-functions || exit /B 1

exit /B %ERRORLEVEL%

REM Usage: call :compile <source-file> <output-file>
:compile

setlocal

echo.
echo Compiling '%1'

set source=%~1
set output=%~2

set starttime="%TIME%"
for /f "tokens=1-4 delims=:., " %%a in ("%starttime%") do (
  set /a start_h=1%%a-100
  set /a start_m=1%%b-100
  set /a start_s=1%%c-100
  set start_ms=%%d
)
set /a start_total_ms = (start_h*3600 + start_m*60 + start_s) * 1000 + start_ms

if %USE_CLANG% EQU 1 (
  clang "%source%" -o "%output%.exe" %clang_warnings% %clang_common_flags% || exit /B 1
) else (
  cl %cl_common_flags% %cl_warnings% "%source%" /Fo:"%output%.obj" /Fe:"%output%.exe" /Fd:"%output%.pdb" %cl_link_flags% || exit /B 1
)

set endtime="%TIME%"
for /f "tokens=1-4 delims=:., " %%a in ("%endtime%") do (
  set /a end_h=1%%a-100
  set /a end_m=1%%b-100
  set /a end_s=1%%c-100
  set end_ms=%%d
)
set /a end_total_ms = (end_h*3600 + end_m*60 + end_s) * 1000 + end_ms
set /a delta_ms = end_total_ms - start_total_ms

set /a secs = delta_ms / 1000
set /a rem_ms = delta_ms %% 1000

echo Compilation took %secs%.%rem_ms% seconds

endlocal

goto :eof

REM Usage: call :compile_and_run_unit_test <test-file> [extra arguments]
:compile_and_run_unit_test
setlocal EnableDelayedExpansion

set test_filename=%~1
shift
REM FIXME: Pass additional args to :compile.
set additional_args=%*

set "test_name=!test_filename!"
if "!test_name:~-5!"=="_ut.c" (
    set "test_name=!test_name:~0,-5!"
) else (
    for %%E in ("!test_name!") do set "test_name=%%~nE"
)

call :compile !test_filename! build\tests\!test_name! || exit /B 1

echo Running tests in '%test_name%'

pushd build\tests
!test_name!.exe --hide-stats || exit /B 1
popd

endlocal
goto :eof

REM Usage: call :run_parser_test <test-directory>.
:run_parser_test
setlocal

set test_directory=%~1

echo.
echo Running parser test '%test_directory%'
build\tests\parser\run_parser_test.exe %test_directory% || exit /B 1

endlocal
goto :eof
REM NOTE: End of ':run_parser_test'.

REM Usage: call :run_pipeline_test <test-directory>.
:run_pipeline_test
setlocal

set test_directory=%~1

:: Remove trailing backslash if it exists
if "%test_directory:~-1%"=="\" set "test_directory=%test_directory:~0,-1%"

:: Extract the last folder
for %%I in ("%test_directory:\=" "%") do set "test_name=%%~I"

echo.
echo Running pipeline test '%test_name%'

build\tests\pipeline\run_pipeline_test.exe %test_directory% || exit /B 1

endlocal

goto :eof
REM NOTE: End of ':run_pipeline_test'.

REM Usage: call :run_general_test <test-directory>.
:run_general_test
setlocal

set test_directory=%~1

shift
set additional_args=%*

:: Remove trailing backslash if it exists
if "%test_directory:~-1%"=="\" set "test_directory=%test_directory:~0,-1%"

:: Extract the last folder
for %%I in ("%test_directory:\=" "%") do set "test_name=%%~I"

echo.
echo Running general test '%test_name%'

if not exist build\%test_directory% mkdir build\%test_directory%

build\tests\general\run_general_test.exe --compiler build\eon %test_directory% %additional_args% || exit /B 1

endlocal

goto :eof
REM NOTE: End of ':run_general_test'.

REM Usage: call :run_error_test <test-directory>.
:run_error_test
setlocal

set test_directory=%~1

call :run_general_test %test_directory% --expect-compilation-failure

endlocal

goto :eof
REM NOTE: End of ':run_error_test'.
