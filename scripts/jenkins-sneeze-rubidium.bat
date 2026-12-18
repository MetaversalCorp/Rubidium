@echo off
rem Jenkins build step for Rubidium.
rem Git SCM checks out Rubidium into %WORKSPACE%\Rubidium.
rem Sneeze is a separate Jenkins job. This step does not clone, fetch, or
rem build it, and it does not use SNEEZE_CI_SSH_KEY.
rem SNEEZE_DIR is %WORKSPACE%\Sneeze, next to Rubidium, Artemis, and Gezundheit.
rem The Sneeze job workspace is moved there. Requires Sneeze.lib already built.
rem -Deploy publishes to \\prod-web0\inetpub\cdn.rp1.com\rubidium.
rem ci-windows.ps1 checks out pkg\manifest.json from origin/main before
rem register. commit-manifest.cmd pushes that file back. Bind GITHUB_TOKEN.
rem Extra args go to ci-windows.ps1.
rem cmd does not stop on a failed pwsh unless we check errorlevel.

if "%WORKSPACE%"=="" (
   echo ERROR: WORKSPACE is not set
   exit /b 1
)

set SNEEZE_DIR=%WORKSPACE%\Sneeze
set SKIP_SNEEZE_SYNC=1
set SKIP_SNEEZE_BUILD=1
pwsh -ExecutionPolicy Bypass -File "%WORKSPACE%\Rubidium\scripts\ci-windows.ps1" -Config Release -Deploy -CdnRoot "\\prod-web0\inetpub\cdn.rp1.com\rubidium" %*
if errorlevel 1 exit /b %ERRORLEVEL%
call "%WORKSPACE%\Rubidium\scripts\commit-manifest.cmd"
exit /b %ERRORLEVEL%
