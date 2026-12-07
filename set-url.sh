#!/bin/bash
#
# garden-remote.sh - point the "origin" remote at the right GARDEN repo
#                    for whoever is running it.
#
#   user sdo     -> /media/sdo/FLAT/GARDEN/git
#   anyone else  -> /mnt/usb/GARDEN/git
#
# Only URLs that exactly match one of the two GARDEN paths are changed.
# Any other URL (e.g. the GitHub push URL) is left alone.
#
# Usage: garden-remote.sh [-n] [remote-name]
#   -n           dry run: show what would change, change nothing
#   remote-name  defaults to "origin"

set -euo pipefail

SDO_URL="/media/sdo/FLAT/GARDEN/git"
OTHER_URL="/mnt/usb/GARDEN/git"

DRY_RUN=0
if [[ "${1:-}" == "-n" ]]; then
    DRY_RUN=1
    shift
fi
REMOTE="${1:-origin}"

if ! git rev-parse --git-dir >/dev/null 2>&1; then
    echo "Error: not inside a git working directory." >&2
    exit 1
fi

if ! git remote | grep -qx "$REMOTE"; then
    echo "Error: no remote named '$REMOTE'." >&2
    exit 1
fi

if [[ "$(id -un)" == "sdo" ]]; then
    WANT="$SDO_URL"
    OLD="$OTHER_URL"
else
    WANT="$OTHER_URL"
    OLD="$SDO_URL"
fi

run() {
    echo "+ $*"
    if [[ $DRY_RUN -eq 0 ]]; then
        "$@"
    fi
}

changed=0

# Fetch URL
fetch_url="$(git config --get "remote.$REMOTE.url" || true)"
if [[ "$fetch_url" == "$OLD" ]]; then
    run git remote set-url "$REMOTE" "$WANT" "$OLD"
    changed=1
fi

# Push URLs (there may be several; only the GARDEN one is touched)
while IFS= read -r push_url; do
    if [[ "$push_url" == "$OLD" ]]; then
        run git remote set-url --push "$REMOTE" "$WANT" "$OLD"
        changed=1
    fi
done < <(git config --get-all "remote.$REMOTE.pushurl" || true)

if [[ $changed -eq 0 ]]; then
    echo "Already set for user $(id -un); nothing to change."
fi

echo
git remote -v | grep "^$REMOTE[[:space:]]"
