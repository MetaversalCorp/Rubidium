#!/usr/bin/env bash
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

# Run codesign with a wall-clock timeout (GHA has no GNU timeout by default).
# Usage: codesign-with-timeout.sh <seconds> codesign [args...]

set -euo pipefail

_date() {
   date -u '+%Y-%m-%dT%H:%M:%SZ'
}

TIMEOUT_SEC="${1:?timeout seconds required}"
shift

if [ "$#" -lt 1 ]
then
   echo "::error::codesign-with-timeout: missing codesign command"
   exit 1
fi

_label="codesign $*"
echo "[$(_date)] starting (${TIMEOUT_SEC}s max): ${_label}"

"$@" &
_pid=$!
_killer="$(mktemp)"
trap 'rm -f "$_killer"; kill "$_pid" 2>/dev/null || true' EXIT

(
   sleep "$TIMEOUT_SEC"
   if kill -0 "$_pid" 2>/dev/null
   then
      echo "::error::timed out after ${TIMEOUT_SEC}s: ${_label}"
      kill -9 "$_pid" 2>/dev/null || true
   fi
) &
echo $! > "$_killer"

set +e
wait "$_pid"
_rc=$?
set -e

kill "$(cat "$_killer")" 2>/dev/null || true
rm -f "$_killer"
trap - EXIT

if [ "$_rc" -eq 0 ]
then
   echo "[$(_date)] finished: ${_label}"
fi

exit "$_rc"
