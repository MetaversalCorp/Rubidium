@echo off
rem Combined Jenkins job (workspace sneeze-rubidium).
rem Git SCM checks out Rubidium into %WORKSPACE%\Rubidium.
rem Bind SNEEZE_CI_SSH_KEY (+ SNEEZE_CI_SSH_PASSPHRASE).
rem Extra args go to ci-windows.ps1 (e.g. -Deploy).
rem cmd does not stop on a failed pwsh unless we check errorlevel.
rem
rem Sneeze is always Verify then Sync (only if Verify is non-zero), then
rem cmake --build. -Incremental is that path. Missing Sneeze.lib is handled
rem inside ci-sneeze-windows.ps1 (one configure), not by a second -All pass.
rem commit-manifest.cmd is a separate Jenkins step after this bat.

if "%WORKSPACE%"=="" (
   echo ERROR: WORKSPACE is not set
   exit /b 1
)

pwsh -ExecutionPolicy Bypass -File "%WORKSPACE%\Rubidium\scripts\jenkins-sync-sneeze.ps1"
if errorlevel 1 exit /b %ERRORLEVEL%

pwsh -ExecutionPolicy Bypass -File "%WORKSPACE%\Sneeze\scripts\ci-sneeze-windows.ps1" -Config Release -SkipSync -Incremental
if errorlevel 1 exit /b %ERRORLEVEL%

set SNEEZE_DIR=%WORKSPACE%\Sneeze
set SKIP_SNEEZE_SYNC=1
set SKIP_SNEEZE_BUILD=1
pwsh -ExecutionPolicy Bypass -File "%WORKSPACE%\Rubidium\scripts\ci-windows.ps1" -Config Release %*
exit /b %ERRORLEVEL%
