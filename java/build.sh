#!/bin/sh
# Build the checked-in Debian patch series in isolation. No sudo/package install.
set -eu
root="$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)"
cd "$root"
case "${1:-}" in
  ""|--install) ;;
  *) echo "Usage: sh java/build.sh [--install]" >&2; exit 2 ;;
esac
[ "$(uname -s)" = Linux ] || { echo "Linux only in this development version." >&2; exit 1; }
for tool in git patch make cc ar ranlib tar python3 sha256sum; do
    command -v "$tool" >/dev/null || { echo "Missing build dependency: $tool" >&2; exit 1; }
done
case "${JAVA_OPT:-O2}" in O2|O3) opt="-${JAVA_OPT:-O2}";; *) echo "JAVA_OPT must be O2 or O3" >&2; exit 2;; esac
commit="$(git rev-parse --verify HEAD)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT HUP INT TERM
# Archive one specific commit, independent of untracked files and local edits.
git archive "$commit" | tar -x -C "$work"
(
    cd "$work"
    while IFS= read -r patchfile || [ -n "$patchfile" ]; do
        case "$patchfile" in ""|\#*) continue ;; esac
        echo "Applying $patchfile"
        patch --batch --forward -p1 < "debian/patches/$patchfile"
    done < debian/patches/series
    # The Debian tree includes the generated configure script; no autoconf fetch.
    ./configure
    make -j "${JOBS:-4}" lib OPT="$opt -fsigned-char"
    # Static link keeps the fork's libraries independent of system cdparanoia.
    make cdparanoia STATIC=TRUE CFLAGS="$opt -fsigned-char"
    sh java/tests/run.sh
    cc -std=c99 "$opt" -Wall -Wextra -Werror java/ar-checksum.c -o java-ar-checksum
    python3 java/tests/test_ar.py ./java-ar-checksum
    mkdir -p "$root/build-java"
    install -m 0755 cdparanoia "$root/build-java/cdparanoia-java"
    install -m 0755 java-ar-checksum "$root/build-java/java-ar-checksum"
)
printf '%s\n' "$commit" > "$root/build-java/commit.txt"
printf '%s\n' "$opt" > "$root/build-java/optimization.txt"
(cd "$root/build-java" && sha256sum cdparanoia-java java-ar-checksum > SHA256SUMS)
if [ "${1:-}" = "--install" ]; then
    # Explicit user-local install, never replace /usr/bin/cdparanoia or its libs.
    public="$HOME/.local/bin/cdparanoia-java"
    private="$HOME/.local/share/java-cdparanoia/bin"
    mkdir -p "$(dirname "$public")" "$private"
    # O3 is deliberately separate: never replace the default O2 binary.
    if [ "$opt" = "-O3" ]; then
        install -m 0755 "$root/build-java/cdparanoia-java" "$public-0.3-O3.new"
        mv -f "$public-0.3-O3.new" "$public-0.3-O3"
        "$public-0.3-O3" -V
        echo "Installed experimental O3: $public-0.3-O3 (default unchanged)"
    else
        for ver in 0.1 0.2; do
            if [ -x "$public" ] && "$public" -V 2>&1 | grep -Fq "10.2-java.$ver " &&
               [ ! -e "$public-$ver" ]; then
                install -m 0755 "$public" "$public-$ver"
                echo "Preserved baseline: $public-$ver"
            fi
        done
        install -m 0755 "$root/build-java/cdparanoia-java" "$public-0.3.new"
        mv -f "$public-0.3.new" "$public-0.3"
        install -m 0755 "$root/build-java/cdparanoia-java" "$public.new"
        mv -f "$public.new" "$public"
        install -m 0755 "$root/build-java/cdparanoia-java" "$private/cdparanoia.new"
        mv -f "$private/cdparanoia.new" "$private/cdparanoia"
        "$public" -V
        echo "Installed: $public"
        echo "GUI opt-in PATH: $private"
    fi
    # Both builds use the same independently tested checksum algorithm.
    install -m 0755 "$root/build-java/java-ar-checksum" "$(dirname "$public")/java-ar-checksum.new"
    mv -f "$(dirname "$public")/java-ar-checksum.new" "$(dirname "$public")/java-ar-checksum"
fi
echo "Build and tests complete: $root/build-java/cdparanoia-java"
