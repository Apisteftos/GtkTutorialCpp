#!/usr/bin/env bash
# Runs every check of the repository and stops at the first failure.
#
#   scripts/test_all.sh
#
# Needs: gcc 15 (for <print>), cmake, gtkmm-4.0, xvfb-run, dpkg-deb, python3.
set -euo pipefail

root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
cd "$root"

# --- internal mode: run one app inside Xvfb (called by step 3) ---
if [ "${1:-}" = "--run-app" ]; then
    exe=$2
    log=$3
    export XDG_CONFIG_HOME=$root/build-test/xdg-config XDG_DATA_HOME=$root/build-test/xdg-data
    export GDK_BACKEND=x11 GSK_RENDERER=cairo NO_AT_BRIDGE=1 GTK_A11Y=none LIBGL_ALWAYS_SOFTWARE=1 GDK_DEBUG=no-portals
    "$exe" > "$log" 2>&1 &
    pid=$!
    sleep 5
    if ! kill -0 "$pid" 2> /dev/null; then
        echo "the program stopped before 5 seconds were over"
        cat "$log"
        exit 1
    fi
    kill "$pid"
    wait "$pid" 2> /dev/null || true
    exit 0
fi

step=""
step() {
    step="$*"
    echo ""
    echo "=== $step ==="
}
trap 'echo "" >&2; echo "FAILED in step: $step" >&2' ERR

examples=$(find . -maxdepth 1 -type d -name '[0-9][0-9]_*' | sed 's|^\./||' | sort)
build=$root/build-test

# --- 1 ---
step "1. Clean build of all examples (-Wall -Wextra -Wpedantic -Werror)"
rm -rf "$build"
cmake -S . -B "$build" -DTUTORIAL_WERROR=ON > /dev/null
cmake --build "$build" -j "$(nproc)"

# --- 2 ---
step "2. Build every folder on its own"
for dir in $examples; do
    echo "  $dir"
    rm -rf "$build-single/$dir"
    cmake -S "$dir" -B "$build-single/$dir" -DTUTORIAL_WERROR=ON > /dev/null
    cmake --build "$build-single/$dir" -j "$(nproc)" > /dev/null
done

# --- 3 ---
step "3. Start every app for 5 seconds under Xvfb"
for dir in $examples; do
    name=${dir#*_}
    exe=$build/$dir/$name
    if [ ! -x "$exe" ]; then
        # An example may set another OUTPUT_NAME: take the program that is not a test.
        exe=$(find "$build/$dir" -maxdepth 1 -type f -executable ! -name '*_test' | head -n 1)
    fi
    [ -x "$exe" ] || { echo "executable not found in $build/$dir"; false; }
    log=$build/$name.log
    echo "  $dir"
    xvfb-run -a "$0" --run-app "$exe" "$log"
    if grep -E 'WARNING|CRITICAL|\*\*:' "$log"; then
        echo "GTK or GLib warnings found in the output of $dir"
        false
    fi
done

# Every colour theme must load without CSS errors. The variable
# GTKTUTORIAL_THEME chooses the theme of a run (see common/style.hpp).
if echo "$examples" | grep -q '^07_'; then
    echo "  every colour theme in 07_css_and_themes"
    for theme in $(sed -n 's/^    {"\([a-z-]*\)".*/\1/p' common/themes.hpp); do
        log=$build/theme_$theme.log
        GTKTUTORIAL_THEME=$theme xvfb-run -a "$0" --run-app "$build/07_css_and_themes/css_and_themes" "$log"
        if grep -E 'WARNING|CRITICAL|\*\*:|[Tt]heme parser' "$log"; then
            echo "warnings found with the theme $theme"
            false
        fi
    done
fi

# --- 4 ---
step "4. Unit tests (CTest)"
ctest --test-dir "$build" --output-on-failure

# --- 5 ---
step "5. Code in the md files matches the source files"
python3 scripts/check_md.py

# --- 6 ---
step "6. Debian packages of folders 10 and 11 (inspected, not installed)"
deb_dirs=$(echo "$examples" | grep -E '^(10|11)_' || true)
if [ -z "$deb_dirs" ]; then
    echo "  folders 10 and 11 do not exist yet, skipped"
fi
for deb_dir in $deb_dirs; do
    echo "  $deb_dir"
    rm -f "$build-single/$deb_dir"/*.deb
    (cd "$build-single/$deb_dir" && cpack -G DEB > /dev/null)
    deb=$(ls "$build-single/$deb_dir"/*.deb)
    dpkg-deb -I "$deb"
    contents=$(dpkg-deb -c "$deb")
    echo "$contents"
    for wanted in 'usr/bin/' 'usr/share/applications/.*\.desktop' 'usr/share/icons/hicolor/scalable/apps/.*\.svg'; do
        echo "$contents" | grep -qE "$wanted" || { echo "the package has no file matching $wanted"; false; }
    done
done

# --- 7 ---
step "7. Personal data and forbidden words in tracked files"
files=$(git ls-files --cached --others --exclude-standard)
scan() { # scan <label> <extended regex>
    local hits
    hits=$(echo "$files" | xargs grep -InE "$2" 2> /dev/null || true)
    if [ -n "$hits" ]; then
        echo "found $1:"
        echo "$hits"
        false
    fi
}
scan "a forbidden word" '[C]laude|[A]nthropic|\b[A]I\b'
# Addresses on the reserved example domains are fine as sample data.
emails=$(echo "$files" | xargs grep -InoE '[A-Za-z0-9._%+-]+@[A-Za-z0-9-]+\.[A-Za-z.]+' 2> /dev/null \
         | grep -vE '@example\.(org|com|net)\.?$' || true)
if [ -n "$emails" ]; then
    echo "found an email address:"
    echo "$emails"
    false
fi
scan "an IP address" '\b([0-9]{1,3}\.){3}[0-9]{1,3}\b'
scan "a home folder path" '/home/[a-z]|/Users/[A-Za-z]'
for secret in "$(git config user.name || true)" "$(git config user.email | cut -d@ -f1 || true)" \
              "${USER:-}" "$(hostname)"; do
    if [ "${#secret}" -ge 3 ]; then
        scan "a private name from this machine" "$(printf '%s' "$secret" | sed 's/[][\.*^$+?(){}|/]/\\&/g')"
    fi
done

echo ""
echo "All checks passed."
