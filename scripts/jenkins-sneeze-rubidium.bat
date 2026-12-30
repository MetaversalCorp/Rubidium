@echo off
rem Copyright 2026 Metaversal Corporation
rem
rem Licensed under the Apache License, Version 2.0 (the "License");
rem you may not use this file except in compliance with the License.
rem You may obtain a copy of the License at
rem
rem     http://www.apache.org/licenses/LICENSE-2.0
rem
rem Unless required by applicable law or agreed to in writing, software
rem distributed under the License is distributed on an "AS IS" BASIS,
rem WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
rem See the License for the specific language governing permissions and
rem limitations under the License.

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
pwsh -ExecutionPolicy Bypass -File "%WORKSPACE%\Rubidium\scripts\ci-windows.ps1" -Config Release %*
exit /b %ERRORLEVEL%
