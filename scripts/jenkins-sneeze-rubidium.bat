@echo off
rem Jenkins build step for Rubidium.
rem Git SCM checks out Rubidium into %WORKSPACE%\Rubidium.
rem Sneeze is a separate Jenkins job. This step does not clone, fetch, or
rem build it. ci-windows.ps1 uses the sibling directory ..\Sneeze
rem (the Sneeze job's tree) and requires Sneeze.lib to already be there.
rem Extra args go to ci-windows.ps1 (e.g. -Deploy).
rem cmd does not stop on a failed pwsh unless we check errorlevel.

if "%WORKSPACE%"=="" (
   echo ERROR: WORKSPACE is not set
   exit /b 1
)

set SKIP_SNEEZE_SYNC=1
set SKIP_SNEEZE_BUILD=1
pwsh -ExecutionPolicy Bypass -File "%WORKSPACE%\Rubidium\scripts\ci-windows.ps1" -Config Release %*
exit /b %ERRORLEVEL%
