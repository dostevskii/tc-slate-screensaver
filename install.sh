#!/usr/bin/env bash
# TC SLATE 스크린세이버를 빌드해 설치하고 xfce4-screensaver에 지정한다
set -euo pipefail
cd "$(dirname "$0")"

if ! pkg-config --exists Qt6Svg; then
  echo "qt6-svg가 필요합니다: sudo pacman -S qt6-svg" >&2
  exit 1
fi

data="${XDG_DATA_HOME:-$HOME/.local/share}"
app="$data/tc-slate-screensaver"
# xfce4-screensaver는 시스템 폴더에 있는 프로그램만 실행한다
bin=/usr/lib/xfce4-screensaver

mkdir -p build "$app" "$data/applications/screensavers"
(cd build && qmake6 ../tc-slate-screensaver.pro && make -j"$(nproc)")
echo "${bin}에 설치하기 위해 관리자 비밀번호가 필요합니다."
sudo install -o root -g root -m755 build/tc-slate-screensaver "$bin/tc-slate-screensaver"
sudo install -o root -g root -m644 clap.wav "$bin/tc-slate-clap.wav"
rm -f "$app"/{tc-slate-screensaver,clap.wav} # 이전 버전의 설치 위치
install -m644 icon.svg "$app/"

cat > "$data/applications/screensavers/tc-slate.desktop" <<DESKTOP
[Desktop Entry]
Type=Application
Name=TC SLATE
Exec=$bin/tc-slate-screensaver
TryExec=$bin/tc-slate-screensaver
Categories=Screensaver;
OnlyShowIn=XFCE;
DESKTOP

cat > "$data/applications/tc-slate-screensaver-settings.desktop" <<DESKTOP
[Desktop Entry]
Type=Application
Name=TC SLATE Screensaver Settings
Name[ko]=TC SLATE 스크린세이버 설정
Exec=$bin/tc-slate-screensaver --settings
Icon=$app/icon.svg
Categories=Settings;
DESKTOP

xfconf-query -c xfce4-screensaver -p /saver/themes/list -n -a -t string -s screensavers-tc-slate
xfconf-query -c xfce4-screensaver -p /saver/mode -n -t int -s 2

echo "설치했습니다. 처음 설치했다면 다시 로그인하거나 아래 명령으로 xfce4-screensaver를 다시 시작해 주세요."
echo "  xfce4-screensaver-command --exit; sleep 1; (setsid xfce4-screensaver >/dev/null 2>&1 &)"
