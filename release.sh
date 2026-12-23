#!/usr/bin/env bash
# common.pri의 VERSION으로 GitHub 릴리즈를 만든다. 사용법: ./release.sh <릴리즈 노트.md>
# --dry-run을 붙이면 압축 파일까지만 만든다
set -euo pipefail
cd "$(dirname "$0")"
notes=$(realpath "${1:?릴리즈 노트 파일이 필요합니다}")
version=$(sed -n 's/^VERSION = //p' common.pri)
name=tc-slate-screensaver-$version-linux-x86_64

if [[ ${2:-} != --dry-run ]]; then
  git fetch -q --tags origin
  [[ -z $(git status --porcelain) && $(git rev-parse HEAD) == $(git rev-parse origin/main) ]] ||
    { echo "커밋하고 main에 푸시한 뒤 실행해 주세요." >&2; exit 1; }
  [[ -z $(git tag -l "v$version") ]] || { echo "v${version}은 이미 있습니다. common.pri의 VERSION을 올려 주세요." >&2; exit 1; }
fi

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
git archive HEAD | tar -x -C "$work"
mkdir -p "$work"/{app,test,"$name"/fonts} dist
(cd "$work/app" && qmake6 ../tc-slate-screensaver.pro && make -j2) >/dev/null &
app_build=$!
(cd "$work/test" && qmake6 ../tests/tests.pro && make -j2 && QT_QPA_PLATFORM=offscreen ./tests) >"$work/test.log" 2>&1 ||
  { tail -30 "$work/test.log" >&2; wait; exit 1; }
wait "$app_build"
grep Totals "$work/test.log"

cp "$work"/{LICENSE,THIRD-PARTY-NOTICES.txt,README.md,install.sh,uninstall.sh,clap.wav,icon.svg,app/tc-slate-screensaver} "$work/$name/"
cp "$work"/fonts/*.txt "$work/$name/fonts/"
tar -C "$work" --owner=0 --group=0 -czf "dist/$name.tar.gz" "$name"
echo "dist/$name.tar.gz"

[[ ${2:-} == --dry-run ]] ||
  gh release create "v$version" "dist/$name.tar.gz" LICENSE THIRD-PARTY-NOTICES.txt --target "$(git rev-parse HEAD)" --title "v$version" --notes-file "$notes"
