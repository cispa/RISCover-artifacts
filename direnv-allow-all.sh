#!/usr/bin/env bash
set -Eeuo pipefail

# discover all .envrc files
mapfile -d '' ENVRCS < <(find . -type f -name '.envrc' -print0 | sort -z)

if (( ${#ENVRCS[@]} == 0 )); then
  echo "No .envrc files found under $(pwd)"
  exit 0
fi

echo "Discovered ${#ENVRCS[@]} .envrc file(s). Processing…"
echo

ok_count=0
fail_count=0

# Iterate, trust and build
for envrc in "${ENVRCS[@]}"; do
  dir="$(dirname -- "$envrc")"
  pretty_dir="${dir#./}"

  echo "==> $pretty_dir"

  # Step 1: allow
  if ! direnv allow "$dir" >/dev/null; then
    echo "    ✗ direnv allow failed"
    ((fail_count++)) || true
    echo
    continue
  fi
  echo "    ✓ allowed"

  # Step 2: build & wait
  # `direnv exec DIR CMD` loads the env for DIR, then runs CMD.
  # Using a no-op ':' via a login shell to mimic typical evaluation path.
  if direnv exec "$dir" ls 2>&1 | grep -E -i 'error|fail'; then
    echo "    ✗ environment build failed"
    ((fail_count++)) || true
  else
    echo "    ✓ environment built"
    ((ok_count++)) || true
  fi

  echo
done

echo "Done. Success: $ok_count  Failed: $fail_count"
exit $(( fail_count > 0 ? 1 : 0 ))
