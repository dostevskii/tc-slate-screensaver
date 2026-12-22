#include "settingsdialog.h"
#include "slate.h"
#include <QApplication>
#include <QProcess>
#include <QSocketNotifier>
#include <X11/Xlib.h>
#include <csignal>
#include <cstdio>
#include <pwd.h>
#include <sys/prctl.h>
#include <sys/socket.h>
#include <unistd.h>

constexpr int PREVIEW_MAX_WIDTH = 640; // 이보다 좁으면 설정 창의 미리보기로 본다
constexpr unsigned EXIT_LIMIT_SEC = 2;

static int termPipe[2];

static void onTerm(int)
{
    alarm(EXIT_LIMIT_SEC); // 연출이 멈춰도 스크린세이버 해제를 막지 않도록 강제 종료
    [[maybe_unused]] const auto n = write(termPipe[0], "x", 1);
}

static void playClap()
{
    QProcess::startDetached("pw-play", {QCoreApplication::applicationDirPath() + "/tc-slate-clap.wav"});
}

int main(int argc, char **argv)
{
    if (argc > 1 && qstrcmp(argv[1], "--version") == 0)
        return puts("TC SLATE Screensaver " APP_VERSION) < 0;

    // xfce4-screensaver는 HOME을 넘기지 않는다 (설정 파일 위치에 필요)
    if (!qEnvironmentVariableIsSet("HOME"))
        if (const passwd *pw = getpwuid(getuid()))
            qputenv("HOME", pw->pw_dir);

    const WId saverId = qEnvironmentVariable("XSCREENSAVER_WINDOW").toULongLong(nullptr, 0);
    if (saverId) {
        prctl(PR_SET_PDEATHSIG, SIGTERM); // 스크린세이버 데몬이 죽으면 함께 끝낸다
        qputenv("QT_QPA_PLATFORM", "xcb");
        qputenv("QT_ENABLE_HIGHDPI_SCALING", "0"); // X11 창 크기를 픽셀 그대로 쓴다
    }

    QApplication app(argc, argv);
    if (app.arguments().contains("--settings"))
        return SettingsDialog(Options::load()).exec() == QDialog::Accepted ? 0 : 1;

    SlateWidget slate(Options::load());
    if (!saverId) {
        slate.resize(1440, 900);
        slate.show();
        return app.exec();
    }

    Display *display = app.nativeInterface<QNativeInterface::QX11Application>()->display();
    Window root, child;
    int x, y, rootX, rootY;
    unsigned width, height, border, depth, mask;
    if (!XGetGeometry(display, saverId, &root, &x, &y, &width, &height, &border, &depth))
        return 1;
    // 창 관리자를 거치지 않고 스크린세이버 창 안에 직접 끼워 넣는다
    slate.setWindowFlags(Qt::FramelessWindowHint | Qt::BypassWindowManagerHint);
    slate.setGeometry(0, 0, int(width), int(height));
    XReparentWindow(display, slate.winId(), saverId, 0, 0);
    XSync(display, False);
    slate.setCursor(Qt::BlankCursor);
    slate.show();

    QObject::connect(&slate, &SlateWidget::clapSound, playClap);
    QObject::connect(&slate, &SlateWidget::finished, &app, [] { QCoreApplication::exit(); });

    if (socketpair(AF_UNIX, SOCK_STREAM, 0, termPipe) != 0)
        return 1;
    QSocketNotifier notifier(termPipe[1], QSocketNotifier::Read);
    QObject::connect(&notifier, &QSocketNotifier::activated, &app, [&] {
        notifier.setEnabled(false);
        // 모니터가 여러 대면 마우스가 있는 화면에서만 재생한다
        const bool pointerHere = XQueryPointer(display, saverId, &root, &child, &rootX, &rootY, &x, &y, &mask)
                                 && x >= 0 && y >= 0 && x < int(width) && y < int(height);
        if (width < PREVIEW_MAX_WIDTH || !pointerHere)
            app.exit();
        else
            slate.playExit();
    });
    std::signal(SIGTERM, onTerm);
    return app.exec();
}
