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

rem Jenkins / local: build Rubidium without CDN upload (script default).
rem Requires sibling ../Sneeze already built. Builds Rubidium, signs, packages
rem installer. Does not git-sync Sneeze.
rem Do NOT run commit-manifest.cmd after this. For CDN publish use -Deploy
rem (see jenkins-server3.bat / Prod job).
pwsh -ExecutionPolicy Bypass -File "%~dp0ci-windows.ps1" -Config Release
exit /b %ERRORLEVEL%
