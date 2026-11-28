@echo off
REM ============================================================================
REM  tools\build.bat - Long-term Windows build wrapper for Metalio-E-Ink4-Plus
REM
REM  Why this wrapper exists:
REM    Step around Windows 32 kB CreateProcess command-line limit. When the
REM    project lives under a path with spaces (e.g. ...\Default Project\...),
REM    ESP-IDF's project-elf compile rule (project_elf_src_esp32s31.c.obj)
REM    inlines every -I include flag and ninja fails:
REM      CreateProcess failed. (is the command line too long?)
REM
REM    idf.py -h build does not expose a hook between `idf.py reconfigure`
REM    (which regenerates build\CMakeFiles\rules.ninja) and the ninja
REM    invocation, so we re-patch rules.ninja in between. The patch script
REM    tools\patch_rspfile.py rewrites every Ninja compile rule to pass
REM    $INCLUDES via `@$out.rsp`. Patching is needed after each reconfigure.
REM
REM  Use this instead of `idf.py build`:
REM      tools\build.bat            -> reconfigure + patch + build
REM      tools\build.bat flash      -> reconfigure + patch + build + flash
REM      tools\build.bat app-flash  -> same + app-flash partition only
REM
REM  Args are forwarded to the final idf.py call (build / flash / app-flash / ...).
REM  Requires:
REM    - ESP-IDF environment (idf.py on PATH or IDF_PATH set), e.g. via
REM      C:\Espressif\frameworks\esp-idf-v6.1.1\export.ps1
REM    - Python from the IDF virtualenv (PYTHON env var, or auto-detect below)
REM ============================================================================

setlocal

REM -- Locate Python interpreter (IDF virtualenv if available) ---------------
if "%IDF_PYTHON_ENV_PATH%"=="" (
    if exist "C:\Users\Huang\.espressif\python_env\idf6.1_py3.13_env\Scripts\python.exe" (
        set "IDF_PYTHON_ENV_PATH=C:\Users\Huang\.espressif\python_env\idf6.1_py3.13_env"
    ) else if exist "C:\Espressif\python_env\idf6.1_py3.13_env\Scripts\python.exe" (
        set "IDF_PYTHON_ENV_PATH=C:\Espressif\python_env\idf6.1_py3.13_env"
    ) else if exist "C:\Users\Huang\.espressif\python_env\idf5.5_py3.11_env\Scripts\python.exe" (
        set "IDF_PYTHON_ENV_PATH=C:\Users\Huang\.espressif\python_env\idf5.5_py3.11_env"
    )
)
set "PY=%IDF_PYTHON_ENV_PATH%\Scripts\python.exe"

REM -- Resolve repo root (parent of tools\) ---------------------------------
set "SCRIPT_DIR=%~dp0"
pushd "%SCRIPT_DIR%.." >nul
set "REPO_ROOT=%CD%"
popd >nul

echo [build.bat] repo root : %REPO_ROOT%
echo [build.bat] python    : %PY%

REM -- 1) Reconfigure: regenerate rules.ninja from CMake --------------------
echo [build.bat] step 1/3: idf.py reconfigure
call idf.py reconfigure
if errorlevel 1 goto :fail

REM -- 2) Patch rules.ninja: move $INCLUDES to @response file ---------------
echo [build.bat] step 2/3: patch_rspfile.py
"%PY%" "%REPO_ROOT%\tools\patch_rspfile.py" "%REPO_ROOT%\build\CMakeFiles\rules.ninja"
if errorlevel 1 goto :fail

REM -- 3) Build (and forward user args like flash / app-flash / ...)
echo [build.bat] step 3/3: idf.py %*
call idf.py %*
if errorlevel 1 goto :fail

echo [build.bat] done.
endlocal
exit /b 0

:fail
echo [build.bat] FAILED at one of the steps above.
endlocal
exit /b 1
