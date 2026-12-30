#!/bin/sh
# Launch the existing Python GUI with the isolated development reader.
set -eu
[ "$#" -ge 1 ] || { echo "Usage: sh java/launch-ripper.sh /path/to/ripper.py [arguments...]" >&2; exit 2; }
private="$HOME/.local/share/java-cdparanoia/bin"
[ -x "$private/cdparanoia" ] || { echo "Run sh java/build.sh --install first." >&2; exit 1; }
PATH="$private:$PATH" exec python3 "$@"
