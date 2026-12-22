#!/usr/bin/env bash
# Claude Code runs this when a session starts. It only installs things in cloud sessions.
[ "${CLAUDE_CODE_REMOTE:-}" = "true" ] || exit 0
exec "$(dirname "$0")/setup.sh"
