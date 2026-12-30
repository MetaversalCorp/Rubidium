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

rem Server3-Rubidium Jenkins build step (Execute Windows batch command).
rem Replaces hand-rolled ci-windows.ps1 args; drop -DefaultHome from the job.
rem -Deploy is required to publish to the CDN (upload is off by default).
pwsh -ExecutionPolicy Bypass -File "%~dp0ci-windows.ps1" ^
  -Deploy ^
  -CdnRoot \\la2-rdweb0\cdn-server3.rp1.dev\rubidium\ ^
  -Config Release ^
  -ManifestCdnUrl "https://cdn-server3.rp1.dev/rubidium/"
