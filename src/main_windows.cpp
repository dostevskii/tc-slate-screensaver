#include "settingsdialog.h"
#include "slate.h"
#include <QApplication>
#include <QFile>
#include <QLineF>
#include <QMouseEvent>
#include <QScreen>
#include <algorithm>
#include <memory>
#include <thread>
#include <vector>
#include <windows.h>
#include <mmsystem.h>

constexpr double MOVE_LIMIT_PX = 10; // 책상 진동 같은 작은 움직임은 무시한다
constexpr DWORD EXIT_LIMIT_MS = 2000;
constexpr int PARENT_CHECK_MS = 100, INDICATOR_CHECK_MS = 100;

static void play(const QByteArray &wav)
{
    PlaySoundW(reinterpret_cast<LPCWSTR>(wav.constData()), nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
}

static const QByteArray &clapWav() // 재생이 끝날 때까지 남아 있어야 한다
{
    static const QByteArray wav = [] {
        QFile f(":/clap.wav");
        return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
    }();
    return wav;
}

static void playClap()
{
    play(clapWav());
}

// 첫 재생은 소리 기능을 불러오느라 약 0.03초 더 늦으므로(실측) 무음을 한 번 재생해 둔다
static void warmUpSound()
{
    static QByteArray silence = clapWav();
    std::fill(silence.begin() + silence.indexOf("data") + 8, silence.end(), 0);
    play(silence);
}

// 비밀번호를 쓰는 화면에서 윈도우가 띄우는 한/영 표시가 슬레이트를 가리지 않게 한다
static void hideInputIndicator()
{
    for (const wchar_t *name : {L"UAC Input Indicator", L"UAC_InputIndicatorOverlayWnd"})
        for (HWND w = nullptr; (w = FindWindowExW(nullptr, w, name, nullptr));)
            if (IsWindowVisible(w))
                ShowWindow(w, SW_HIDE);
}

// 모든 화면을 슬레이트로 덮고, 사용자가 돌아오면 함께 닫는다
class Saver : public QObject
{
public:
    Saver()
    {
        const Options options = Options::load();
        for (QScreen *screen : QGuiApplication::screens()) {
            auto &slate = m_slates.emplace_back(std::make_unique<SlateWidget>(options));
            slate->setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool);
            slate->setCursor(Qt::BlankCursor);
            slate->setMouseTracking(true);
            slate->setGeometry(screen->geometry());
            slate->show();
        }
        m_slates.front()->activateWindow();
        connect(m_slates.front().get(), &SlateWidget::clapSound, playClap); // 소리는 한 번만
        connect(m_slates.front().get(), &SlateWidget::finished, qApp, [] { QCoreApplication::exit(); });
        warmUpSound();
        connect(&m_indicatorTimer, &QTimer::timeout, hideInputIndicator);
        m_indicatorTimer.start(INDICATOR_CHECK_MS);
        qApp->installEventFilter(this);
    }

protected:
    bool eventFilter(QObject *object, QEvent *event) override
    {
        switch (event->type()) {
        case QEvent::MouseMove: {
            // 창이 뜰 때 움직이지 않아도 신호가 올 수 있어서 처음 위치와 비교한다
            const QPointF pos = static_cast<QMouseEvent *>(event)->globalPosition();
            if (!m_start)
                m_start = pos;
            if (QLineF(*m_start, pos).length() > MOVE_LIMIT_PX)
                leave();
            break;
        }
        case QEvent::MouseButtonPress:
        case QEvent::Wheel:
        case QEvent::KeyPress:
        case QEvent::TouchBegin:
            leave();
            break;
        default:
            break;
        }
        return QObject::eventFilter(object, event);
    }

private:
    void leave()
    {
        if (m_leaving)
            return;
        m_leaving = true;
        // 화면이 멈춰도 끝나도록 별도 스레드에서 강제 종료한다
        std::thread([] {
            Sleep(EXIT_LIMIT_MS);
            TerminateProcess(GetCurrentProcess(), 0);
        }).detach();
        for (auto &slate : m_slates)
            slate->playExit();
    }

    std::vector<std::unique_ptr<SlateWidget>> m_slates;
    QTimer m_indicatorTimer;
    std::optional<QPointF> m_start;
    bool m_leaving = false;
};

// 설정 창의 작은 미리보기. 연출과 소리 없이 부모 창과 함께 끝난다
static int runPreview(HWND parent)
{
    RECT area;
    if (!GetClientRect(parent, &area))
        return 1;
    SlateWidget slate(Options::load());
    slate.setWindowFlags(Qt::FramelessWindowHint);
    const HWND window = HWND(slate.winId());
    SetWindowLongPtrW(window, GWL_STYLE, WS_CHILD | WS_CLIPSIBLINGS);
    if (!SetParent(window, parent))
        return 1;
    slate.show();
    SetWindowPos(window, nullptr, 0, 0, area.right, area.bottom, SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
    QTimer parentCheck;
    QObject::connect(&parentCheck, &QTimer::timeout, [parent] {
        if (!IsWindow(parent))
            QCoreApplication::exit();
    });
    parentCheck.start(PARENT_CHECK_MS);
    return QApplication::exec();
}

int main(int argc, char **argv)
{
    // "/s", "/p 123", "/p:123", "/c:123" 모두 받는다. 인자가 없으면 옵션 창
    const QByteArray arg = QByteArray(argc > 1 ? argv[1] : "").toLower();
    const char mode = arg.size() > 1 && (arg[0] == '/' || arg[0] == '-') ? arg[1] : 'c';
    const bool saver = mode == 's', preview = mode == 'p';
    if (saver || preview)
        qputenv("QT_ENABLE_HIGHDPI_SCALING", "0"); // 창 크기를 픽셀 그대로 쓴다

    QApplication app(argc, argv);
    if (saver) {
        const Saver slates;
        return app.exec();
    }
    if (preview) {
        const int colon = arg.indexOf(':');
        const QByteArray id = colon >= 0 ? arg.mid(colon + 1) : QByteArray(argc > 2 ? argv[2] : "");
        return runPreview(HWND(id.toULongLong()));
    }
    return SettingsDialog(Options::load()).exec() == QDialog::Accepted ? 0 : 1;
}
