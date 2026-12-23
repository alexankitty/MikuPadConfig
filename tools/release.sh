#!/usr/bin/env bash
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
HERE=$ROOT/tools/release
MOD=MikuPadConfig
cd "$ROOT"

usage() {
    cat <<'EOF'
usage: tools/release/release-padcfg.sh [options]
Builds, tests and packs the MikuPadConfig mod for DivaModLoader (docs/release.md#mikupadconfig).
  --version <v>    version in the file name and the packed config.toml (default: the one in mods/MikuPadConfig/config.toml)
  --allow-dirty    package with uncommitted changes to the mod
  --out <dir>      output folder (default dist/): MikuPadConfig/ in it
  --jobs <n>       build jobs (default 8)
  --no-smoke       skip the load test under wine
  --scratch <dir>  work folder (default build/release)
EOF
}
die() { echo "release-padcfg: $*" >&2; exit 1; }
say() { echo "== $*"; }
have() { command -v "$1" >/dev/null 2>&1; }

VERSION="" ALLOW_DIRTY=0 OUT=$ROOT/dist JOBS=8 SMOKE=1 SCRATCH=$ROOT/build/release
while [ $# -gt 0 ]; do
    case $1 in
        --version) VERSION=${2:?}; shift ;;
        --allow-dirty) ALLOW_DIRTY=1 ;;
        --out) OUT=${2:?}; shift ;;
        --jobs) JOBS=${2:?}; shift ;;
        --no-smoke) SMOKE=0 ;;
        --scratch) SCRATCH=${2:?}; shift ;;
        -h | --help) usage; exit 0 ;;
        *) usage >&2; die "unknown argument $1" ;;
    esac
    shift
done
for t in x86_64-w64-mingw32-g++ x86_64-w64-mingw32-objdump g++ make python3; do have "$t" || die "$t is needed"; done

SOURCES=("native/$MOD" "mods/$MOD" LICENSE ":!mods/$MOD/diva_padcfg.dll")
COMMIT=$(git log -1 --format=%H -- "${SOURCES[@]}")
DIRTY=$(git status --porcelain -- "${SOURCES[@]}")
if [ -n "$DIRTY" ] && [ $ALLOW_DIRTY = 0 ]; then
    echo "$DIRTY" >&2
    die "uncommitted changes to the mod (commit them or pass --allow-dirty)"
fi
MOD_VERSION=${VERSION:-$(sed -n 's/^version = "\(.*\)"$/\1/p' "mods/$MOD/config.toml")}
[[ $MOD_VERSION =~ ^[0-9A-Za-z.+-]+$ ]] || die "bad version '$MOD_VERSION'"
if [ -z "$VERSION" ]; then
    VERSION=$MOD_VERSION
    git diff --quiet "refs/tags/$MOD-v$MOD_VERSION" HEAD -- "${SOURCES[@]}" 2>/dev/null || VERSION+=-$(git rev-parse --short=8 "$COMMIT")
    [ -z "$DIRTY" ] || VERSION+=-dirty
fi
SOURCE_DATE_EPOCH=$(git log -1 --format=%ct "$COMMIT")
export SOURCE_DATE_EPOCH
NAME=$MOD-$VERSION
mkdir -p "$SCRATCH" "$OUT/$MOD"
OUT=$(cd "$OUT/$MOD" && pwd)
SCRATCH=$(cd "$SCRATCH" && pwd)
RUN=$(mktemp -d "$SCRATCH/padcfg.XXXXXX")
say "$NAME, out $OUT, scratch $RUN"

make -C "native/$MOD" -j "$JOBS" B="$RUN/build" "$RUN/build/diva_padcfg.dll" "$RUN/build/tests" >"$RUN/build.log" 2>&1 || { tail -n 30 "$RUN/build.log" >&2; die "build failed, see $RUN/build.log"; }
"$RUN/build/tests" "mods/$MOD/config.toml" >"$RUN/tests.log" 2>&1 || { tail -n 30 "$RUN/tests.log" >&2; die "tests failed, see $RUN/tests.log"; }
say "tests: $(tail -n 1 "$RUN/tests.log")"

STAGE=$RUN/stage/$MOD
mkdir -p "$STAGE"
install -m 644 "$RUN/build/diva_padcfg.dll" "mods/$MOD/README.md" "mods/$MOD/THIRD_PARTY.txt" "$STAGE/"
install -m 644 LICENSE "$STAGE/LICENSE.txt"
sed -e "s/^version = .*/version = \"$MOD_VERSION\"/" -e "s/^date = .*/date = \"$(git log -1 --date=format:%d.%m.%Y --format=%cd "$COMMIT")\"/" "mods/$MOD/config.toml" >"$STAGE/config.toml"
{
    echo "$MOD $VERSION"
    echo "commit: $COMMIT${DIRTY:+ (with uncommitted changes)}"
    echo "compiler: $(x86_64-w64-mingw32-g++ --version | head -n 1)"
} >"$STAGE/BUILD.txt"

python3 "$HERE/pack.py" zip "$RUN/$NAME.zip" "$RUN/stage" "$MOD"
mkdir "$RUN/check"
python3 -c 'import sys, zipfile; zipfile.ZipFile(sys.argv[1]).extractall(sys.argv[2])' "$RUN/$NAME.zip" "$RUN/check"
DLL=$RUN/check/$MOD/diva_padcfg.dll
cmp "$RUN/build/diva_padcfg.dll" "$DLL" || die "the packed DLL is not the one just built"
FILES=$(cd "$RUN/check" && find . -type f | LC_ALL=C sort | tr '\n' ' ')
[ "$FILES" = "./$MOD/BUILD.txt ./$MOD/LICENSE.txt ./$MOD/README.md ./$MOD/THIRD_PARTY.txt ./$MOD/config.toml ./$MOD/diva_padcfg.dll " ] || die "unexpected files in the package: $FILES"
PE=$(x86_64-w64-mingw32-objdump -p "$DLL")
IMPORTS=$(awk '/DLL Name:/ {print tolower($3)}' <<<"$PE" | grep -vE '^(kernel32|user32|ucrtbase|api-ms-win-crt-[a-z0-9-]+)\.dll$' || true)
[ -z "$IMPORTS" ] || die "the DLL needs files that Windows does not have: $IMPORTS"
for f in Init PostInit OnFrame; do grep -qE "^[[:space:]]*\[.*[[:space:]]$f\$" <<<"$PE" || die "the DLL does not export $f"; done
LEAKS=$(grep -rlaE -- "$HOME|/$(id -un)/" "$RUN/check" || true)
[ -z "$LEAKS" ] || die "build host paths in: $LEAKS"

if [ $SMOKE = 1 ] && have wine; then
    MIKU_WINEPREFIX=$SCRATCH/wine timeout 180 "$ROOT/tools/cpp-port/wine-run.sh" rundll32 "Z:${DLL//\//\\},Init" >"$RUN/wine.log" 2>&1 || true
    LOG=$RUN/check/$MOD/$MOD.log
    grep -q '^pad map: ' "$LOG" 2>/dev/null && ! grep -qE '^(ignoring|config.toml not read)' "$LOG" || die "the packed DLL did not load its config.toml under wine, see $RUN/wine.log and $LOG"
    say "wine: the packed DLL loads and reads its config.toml"
elif [ $SMOKE = 1 ]; then
    echo "release-padcfg: warning: no wine, the packed DLL was not loaded" >&2
fi

mv "$RUN/$NAME.zip" "$OUT/$NAME.zip"
(cd "$OUT" && sha256sum "$NAME.zip") >"$RUN/SHA256SUMS-$VERSION"
mv "$RUN/SHA256SUMS-$VERSION" "$OUT/SHA256SUMS-$VERSION"
python3 "$HERE/pack.py" list "$OUT/$NAME.zip"
say "done: $OUT/$NAME.zip"
