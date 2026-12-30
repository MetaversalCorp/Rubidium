# Copyright 2026 Metaversal Corporation
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#     http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.

# Jenkins: clone or fast-forward sibling ../Sneeze (this job's workspace).
# Lives in Rubidium so the Git SCM checkout can run it when Sneeze is
# missing or still on an old SHA (clone-if-missing never pulled new files).
#
# Bind SNEEZE_CI_SSH_KEY (+ SNEEZE_CI_SSH_PASSPHRASE). This script only
# clones/fetches -- it does not build Sneeze.lib. Prefer one Jenkins step:
#   call "%WORKSPACE%\Rubidium\scripts\jenkins-sneeze-rubidium.bat"
# That syncs, then ci-sneeze-windows.ps1 (-Incremental), then ci-windows.ps1,
# and stops if any of those fail.

[CmdletBinding()]
param ()

$ErrorActionPreference = 'Stop'

if (-not $env:SNEEZE_CI_SSH_KEY) {
   throw 'SNEEZE_CI_SSH_KEY is not bound'
}
if ([string]::IsNullOrWhiteSpace($env:WORKSPACE)) {
   throw 'WORKSPACE is not set (run this from Jenkins)'
}

$keySrc = $env:SNEEZE_CI_SSH_KEY.Trim()
if (-not (Test-Path -LiteralPath $keySrc)) {
   throw "SNEEZE_CI_SSH_KEY file not found: $keySrc"
}

$keyDir = Join-Path $env:TEMP ("sneeze-ci-ssh-" + $PID)
New-Item -ItemType Directory -Force -Path $keyDir | Out-Null
$keyPath = Join-Path $keyDir 'id_ci'
$raw = [IO.File]::ReadAllText($keySrc)
$norm = ($raw -replace "`r`n", "`n" -replace "`r", "`n").TrimEnd() + "`n"
[IO.File]::WriteAllText($keyPath, $norm, (New-Object System.Text.UTF8Encoding $false))

$user = [System.Security.Principal.WindowsIdentity]::GetCurrent().Name
$acl = Get-Acl -LiteralPath $keyPath
$acl.SetAccessRuleProtection($true, $false)
foreach ($rule in @($acl.Access)) {
   [void]$acl.RemoveAccessRule($rule)
}
$acl.AddAccessRule((New-Object System.Security.AccessControl.FileSystemAccessRule($user, 'Read', 'Allow')))
Set-Acl -LiteralPath $keyPath -AclObject $acl

$keyFwd = ($keyPath -replace '\\', '/')
$pass = $env:SNEEZE_CI_SSH_PASSPHRASE
$looksEncrypted = ($norm -match '(?m)^Proc-Type:\s*4,ENCRYPTED') -or
   ($norm -match 'openssh-key-v1' -and $norm -match 'bcrypt')
if ($looksEncrypted -and [string]::IsNullOrEmpty($pass)) {
   throw 'SNEEZE_CI_SSH_KEY is passphrase-protected but SNEEZE_CI_SSH_PASSPHRASE is empty.'
}

if (-not [string]::IsNullOrEmpty($pass)) {
   $passFile = Join-Path $keyDir 'passphrase'
   [IO.File]::WriteAllText($passFile, $pass, (New-Object System.Text.UTF8Encoding $false))
   $passAcl = Get-Acl -LiteralPath $passFile
   $passAcl.SetAccessRuleProtection($true, $false)
   foreach ($rule in @($passAcl.Access)) { [void]$passAcl.RemoveAccessRule($rule) }
   $passAcl.AddAccessRule((New-Object System.Security.AccessControl.FileSystemAccessRule($user, 'Read', 'Allow')))
   Set-Acl -LiteralPath $passFile -AclObject $passAcl
   $askpass = Join-Path $keyDir 'askpass.cmd'
   "@echo off`r`ntype `"$passFile`"`r`n" | Set-Content -LiteralPath $askpass -Encoding Ascii
   $env:SSH_ASKPASS = $askpass
   $env:SSH_ASKPASS_REQUIRE = 'force'
   $env:GIT_TERMINAL_PROMPT = '0'
   $env:GIT_SSH_COMMAND = "ssh -i `"$keyFwd`" -o IdentitiesOnly=yes -o StrictHostKeyChecking=accept-new -o NumberOfPasswordPrompts=1"
}
else {
   $env:GIT_SSH_COMMAND = "ssh -i `"$keyFwd`" -o IdentitiesOnly=yes -o BatchMode=yes -o StrictHostKeyChecking=accept-new"
}

$sz = Join-Path $env:WORKSPACE 'Sneeze'
Write-Host "  Sneeze = $sz"
if (-not (Test-Path (Join-Path $sz '.git'))) {
   Write-Host '  git clone MetaversalCorp/Sneeze'
   git clone git@github.com:MetaversalCorp/Sneeze.git $sz
   if ($LASTEXITCODE -ne 0) { throw "git clone Sneeze failed ($LASTEXITCODE)" }
}
else {
   Write-Host '  git fetch + reset origin/main'
   git -C $sz fetch origin main
   if ($LASTEXITCODE -ne 0) { throw "git fetch Sneeze failed ($LASTEXITCODE)" }
   git -C $sz reset --hard origin/main
   if ($LASTEXITCODE -ne 0) { throw "git reset Sneeze failed ($LASTEXITCODE)" }
}

$sHead = (git -C $sz rev-parse --short HEAD).Trim()
Write-Host "  Sneeze HEAD = $sHead ($(git -C $sz log -1 --format='%s'))"
