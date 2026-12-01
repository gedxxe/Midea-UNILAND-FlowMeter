#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
compiler=${CXX:-c++}

"$compiler" -std=c++11 -Wall -Wextra -Werror -Iinclude tests/test_model.cpp -o "$tmp/model"
"$tmp/model"

"$compiler" -std=c++17 -Wall -Wextra -Werror -Itests/stubs -Iinclude \
    tests/test_app.cpp src/*.cpp -o "$tmp/app"
"$tmp/app"
