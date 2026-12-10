#!/usr/bin/env bash
# One-command release: ./tools/release.sh "short commit message"
# Version comes from xmake.lua; must match the top CHANGELOG heading. Commits everything, (re)tags vX.Y.Z, pushes main + tag.
# CI builds on the tag and publishes the release with CHANGELOG.md as notes. If the release/tag already exists it is replaced.
set -euo pipefail
cd "$(dirname "$0")/.."
msg="${1:?usage: tools/release.sh \"commit message\"}"
ver=$(sed -n 's/^set_version("\(.*\)")/\1/p' xmake.lua)
tag="v$ver"
grep -q "^## $ver\$" CHANGELOG.md || { echo "CHANGELOG.md has no '## $ver' heading"; exit 1; }
git add -A
git diff --cached --quiet || git commit -q -m "$tag: $msg" -m "Co-Authored-By: Claude Sonnet 5.5 <noreply@anthropic.com>"
if git ls-remote --exit-code --tags origin "$tag" >/dev/null 2>&1; then
  gh release delete "$tag" --yes --cleanup-tag 2>/dev/null || git push -q origin ":refs/tags/$tag"
fi
git tag -f "$tag" >/dev/null
git push -q origin main "$tag" --force-with-lease
echo "pushed $tag -> https://github.com/$(gh repo view --json nameWithOwner -q .nameWithOwner)/actions"
