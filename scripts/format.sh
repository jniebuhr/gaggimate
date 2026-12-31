#!/usr/bin/env bash

# Other clang-format releases format differently, so everyone uses this one.
VERSION=23.1.8

if ! clang-format --version 2>/dev/null | grep -qF "version $VERSION"; then
  echo "scripts/format.sh needs clang-format $VERSION, found: $(clang-format --version 2>/dev/null || echo none)" >&2
  echo "Install it with: pip install clang-format==$VERSION (or pipx install --force clang-format==$VERSION)" >&2
  exit 1
fi

find src lib sim \( -iname '*.h' -o -iname '*.c' -o -iname '*.cpp' \) ! -path 'src/display/ui/*' ! -path 'src/display/drivers/*' -print0 | xargs -0 clang-format -i
