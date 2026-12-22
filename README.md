# TC SLATE 스크린세이버

웹 앱 [tc-slate](https://github.com/dostevskii/tc-slate)를 옮긴 네이티브 스크린세이버입니다.
C++/Qt 6으로 만들었고, 지금은 리눅스(X11)의 `xfce4-screensaver`를 지원합니다.

## 동작
- 현재 시각 타임코드가 계속 흐릅니다.
- 접속 위치의 일출·일몰에 따라 주간/야간이 바뀌고, 야간에는 백라이트가 켜집니다. 조회에 실패하면 07~19시를 주간으로 봅니다.
- 마우스나 키보드를 쓰면 슬레이트가 열렸다 닫히며 클랩 소리가 나고, 타임코드가 멈춘 뒤 끝납니다.

위치 조회를 위해 `tc-slate.pages.dev`(실패하면 `get.geojs.io`)와 `api.open-meteo.com`에 접속합니다.
"항상 주간"이나 "항상 야간"을 고르면 접속하지 않습니다.

## 설치
```bash
sudo pacman -S qt6-svg
./install.sh
```
`xfce4-screensaver`는 시스템 폴더의 프로그램만 실행하므로 `/usr/lib/xfce4-screensaver`에 설치합니다.
그래서 설치와 제거에 관리자 비밀번호가 필요합니다. 제거는 `./uninstall.sh`입니다.

## 옵션
앱 메뉴의 **TC SLATE 스크린세이버 설정**에서 테마, 백라이트, 슬레이트, FPS, 메모를 바꿉니다.
다음에 스크린세이버가 켜질 때 적용됩니다.

## 시험
```bash
mkdir -p build/tests && cd build/tests && qmake6 ../../tests/tests.pro && make && QT_QPA_PLATFORM=offscreen ./tests
```
- `tests/timecode_golden.txt`: 원본 `timecode.ts`로 만든 정답값 (`tests/make_golden.mjs`)
- `clap.wav`: 원본의 소리 합성 공식으로 만든 파일 (`tools/make_clap.py`)

## 글꼴
Permanent Marker(Apache 2.0), Nanum Pen Script(OFL 1.1). 라이선스는 `fonts/`에 있습니다.
