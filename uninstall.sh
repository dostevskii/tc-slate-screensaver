#!/usr/bin/env bash
# install.sh가 만든 것을 지우고 스크린세이버를 빈 화면으로 되돌린다. 저장한 옵션은 남긴다
set -euo pipefail
data="${XDG_DATA_HOME:-$HOME/.local/share}"
app="$data/tc-slate-screensaver"

if xfconf-query -c xfce4-screensaver -p /saver/themes/list 2>/dev/null | grep -qx screensavers-tc-slate; then
  xfconf-query -c xfce4-screensaver -p /saver/mode -s 0
  xfconf-query -c xfce4-screensaver -p /saver/themes/list -r
fi
sudo rm -f /usr/lib/xfce4-screensaver/{tc-slate-screensaver,tc-slate-clap.wav}
rm -f "$app/icon.svg" \
  "$data/applications/screensavers/tc-slate.desktop" "$data/applications/tc-slate-screensaver-settings.desktop"
rmdir --ignore-fail-on-non-empty "$app" "$data/applications/screensavers" 2>/dev/null || true
echo "제거했습니다. 저장한 옵션은 ~/.config/tc-slate-screensaver에 남아 있습니다."
