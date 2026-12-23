#!/usr/bin/env bash
# 윈도우에서 빌드하고 시험해 dist/TC SLATE.scr를 만든다 (Git Bash에서 실행). 도구가 없으면 tools/ 안에만 설치한다 (약 4GB)
set -euo pipefail
cd "$(dirname "$0")"
root=$(pwd -W)
msys=msys2-base-x86_64-20261216.sfx.exe
msys_sha256=a05733f07e50a41649316ed7d850f50ecaf1750b2a1bfba3fd31f9d9dfe41024

# 다른 프로그램의 PATH와 섞이지 않게 tools/의 도구만 쓴다. qmake는 COMSPEC이 없으면 컴파일러를 찾지 못한다
run() {
  "$root/tools/msys64/usr/bin/env.exe" MSYSTEM=UCRT64 LC_ALL=C COMSPEC='C:\Windows\System32\cmd.exe' \
    PATH=/ucrt64/qt6-static/bin:/ucrt64/bin:/usr/bin:/c/Windows/System32 TMP="$root/build/tmp" TEMP="$root/build/tmp" \
    /usr/bin/bash -c "cd '$root' && $1"
}

mkdir -p tools/download build/{tmp,app,tests} dist
if [[ ! -e tools/msys64/usr/bin/bash.exe ]]; then
  curl -fL --retry 3 -o "tools/download/$msys" "https://repo.msys2.org/distrib/x86_64/$msys"
  echo "$msys_sha256  tools/download/$msys" | sha256sum -c -
  "./tools/download/$msys" -y -o"$(cygpath -w "$PWD/tools")" >/dev/null
  MSYSTEM=UCRT64 tools/msys64/usr/bin/bash.exe -lc true # 첫 실행 초기화 (서명 열쇠)
  run 'pacman -Sy'
fi
if [[ ! -e tools/msys64/ucrt64/lib/libbz2.a || ! -e tools/msys64/ucrt64/qt6-static/bin/qmake6.exe ]]; then
  run 'p=mingw-w64-ucrt-x86_64; pacman -S --needed --noconfirm --noprogressbar $p-{qt6-static,gcc,make,libb2,brotli,bzip2,openssl,freetype,glib2,graphite2,harfbuzz,pcre2,libpng}'
fi

# MSYS2 qt6-static은 파일 위치가 qmake 기본값과 달라서 알려 준다
cat >tools/qt-static.conf <<CONF
[Paths]
Prefix=$root/tools/msys64/ucrt64/qt6-static
ArchData=share/qt6
Data=share/qt6
Headers=include/qt6
LibraryExecutables=share/qt6/bin
Plugins=share/qt6/plugins
HostPrefix=$root/tools/msys64/ucrt64/qt6-static
HostData=share/qt6
HostLibraryExecutables=share/qt6/bin
CONF

build() { # <폴더> <.pro>
  run "cd build/$1 && qmake6 -qtconf ../../tools/qt-static.conf ../../$2 && mingw32-make -j8" >"build/$1.log" 2>&1 ||
    { tail -30 "build/$1.log" >&2; return 1; }
}
build app tc-slate-screensaver.pro &
app_build=$!
build tests tests/tests.pro
wait $app_build
cp build/app/release/tc-slate-screensaver.scr "dist/TC SLATE.scr"

# 창을 띄우지 않고, 화면 배율과 관계없이 시험한다
rc=0
QT_QPA_PLATFORM=offscreen build/tests/release/tests.exe -o build/tests-result.txt,txt || rc=$?
grep -E '^(FAIL|Totals)' build/tests-result.txt
exit $rc
