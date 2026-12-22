#include "settingsdialog.h"
#include "slate.h"
#include "suntheme.h"
#include <QComboBox>
#include <QElapsedTimer>
#include <QFile>
#include <QLineEdit>
#include <QRegularExpression>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QTextLayout>
#include <QGlyphRun>
#include <QRawFont>

class Tests : public QObject
{
    Q_OBJECT
    QTemporaryDir m_config;

    static void writeOption(const QString &key, const QVariant &value)
    {
        QSettings(QSettings::IniFormat, QSettings::UserScope, "tc-slate-screensaver", "options").setValue(key, value);
    }
    static QImage shot(const Options &o)
    {
        SlateWidget w(o);
        w.resize(1440, 1024);
        w.freezeAt(0);
        return w.grab().toImage();
    }

private slots:
    void initTestCase() { QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, m_config.path()); }

    void startsOpenByDefault() // 저장된 옵션이 없을 때 (다른 시험보다 먼저 실행)
    {
        QVERIFY(Options::load().open);
    }

    void timecodeMatchesOriginal()
    {
        QFile f(SRC_DIR "/timecode_golden.txt");
        QVERIFY(f.open(QIODevice::ReadOnly));
        int count = 0;
        while (!f.atEnd()) {
            const auto v = f.readLine().trimmed().split(' ');
            const Tc want{v[2].toInt(), v[3].toInt(), v[4].toInt(), v[5].toInt()};
            const Tc got = computeTc(v[0].toInt(), FPS_MODES[v[1].toInt()]);
            QVERIFY2(got == want, v.join(' ').constData());
            ++count;
        }
        QVERIFY(count > 7000);
    }

    void geoParsing()
    {
        QCOMPARE(parseGeo(R"({"latitude":37.5,"longitude":127})")->latitude, 37.5);
        QCOMPARE(parseGeo(R"({"latitude":"37.5","longitude":"127.0"})")->longitude, 127.0);
        for (const char *bad : {"", "<html>", "[]", R"({"latitude":1})", R"({"latitude":null,"longitude":null})"})
            QVERIFY2(!parseGeo(bad), bad);
    }

    void sunBoundaries()
    {
        const auto sun = parseSun(R"({"daily":{"sunrise":[100,1100],"sunset":[500,1500]}})");
        QVERIFY(sun);
        QVERIFY(sun->isNightAt(99999));
        QVERIFY(!sun->isNightAt(100000));
        QVERIFY(!sun->isNightAt(499999));
        QVERIFY(sun->isNightAt(500000));
        QVERIFY(!sun->isNightAt(1100000));
        QVERIFY(!sun->endedBy(1499999));
        QVERIFY(sun->endedBy(1500000));
        for (const char *bad : {"", "{}", R"({"daily":{"sunrise":[],"sunset":[]}})", R"({"daily":{"sunrise":[1,2],"sunset":[3]}})",
                                R"({"daily":{"sunrise":[null],"sunset":[3]}})"})
            QVERIFY2(!parseSun(bad), bad);
        QVERIFY(isNightHour(6) && !isNightHour(7) && !isNightHour(18) && isNightHour(19));
    }

    void optionsRoundTripThroughDialog()
    {
        Options o;
        o.theme = Theme::Night;
        o.backlight = Backlight::Off;
        o.open = false;
        o.fpsIndex = 4;
        for (int i = 0; i < FIELD_COUNT; ++i)
            o.fields[i] = QString("메모, \"%1\"; a=b").arg(i);
        SettingsDialog(o).accept();
        const Options r = Options::load();
        QVERIFY(r.theme == o.theme && r.backlight == o.backlight && !r.open && r.fpsIndex == 4);
        QCOMPARE(r.fields, o.fields);
    }

    void languageDefaultsToEnglish()
    {
        // 창에 보이는 모든 글자 (언어 선택 목록의 "한국어"는 제외)
        const auto texts = [](const SettingsDialog &d) {
            QStringList all{d.windowTitle()};
            for (const QWidget *w : d.findChildren<QWidget *>())
                if (!qobject_cast<const QLineEdit *>(w) && !qobject_cast<const QComboBox *>(w))
                    all << w->property("text").toString() << w->property("title").toString();
            return all.join('|');
        };
        const QRegularExpression hangul("[가-힣]");
        SettingsDialog d{Options()};
        QVERIFY2(!texts(d).contains(hangul), qPrintable(texts(d)));
        auto *language = d.findChild<QComboBox *>(); // 첫 번째 목록이 언어
        language->setCurrentIndex(1);
        QVERIFY(d.windowTitle().contains("설정") && texts(d).contains("항상 야간") && texts(d).contains("저장"));
        d.accept();
        QVERIFY(Options::load().korean);
        language->setCurrentIndex(0);
        QVERIFY(!texts(d).contains(hangul));
        d.accept();
        QVERIFY(!Options::load().korean);
    }

    void badOptionsFallBack()
    {
        writeOption("theme", 9);
        writeOption("backlight", "abc");
        writeOption("fps", -1);
        const Options o = Options::load();
        QVERIFY(o.theme == Theme::Auto && o.backlight == Backlight::Auto);
        QCOMPARE(o.fpsIndex, 1);
    }

    void themesAndBacklight()
    {
        const QPoint stage(100, 900), panel(700, 640);
        Options o;
        o.theme = Theme::Day;
        QCOMPARE(shot(o).pixelColor(stage), QColor("#FAFAFA"));
        QCOMPARE(shot(o).pixelColor(panel), QColor("#EEEEEE"));
        o.backlight = Backlight::On;
        QCOMPARE(shot(o).pixelColor(panel), QColor("#D4EEF4"));
        o.theme = Theme::Night;
        o.backlight = Backlight::Auto;
        QCOMPARE(shot(o).pixelColor(stage), QColor("#202020"));
        QCOMPARE(shot(o).pixelColor(panel), QColor("#A2EEFF"));
        o.backlight = Backlight::Off;
        QCOMPARE(shot(o).pixelColor(panel), QColor("#707070"));
    }

    void longMemoStaysInItsBox()
    {
        Options o;
        o.theme = Theme::Day;
        const QImage empty = shot(o);
        o.fields[4] = QString("긴 메모 ").repeated(40); // PROD: x 292~847
        const QImage filled = shot(o);
        QVERIFY(empty.copy(292, 602, 555, 80) != filled.copy(292, 602, 555, 80));
        QCOMPARE(filled.copy(849, 602, 591, 80), empty.copy(849, 602, 591, 80));
    }

    void hangulMemoUsesMarkerFont()
    {
        QFont font;
        font.setFamilies(markerFamilies());
        font.setPixelSize(38);
        QTextLayout layout("봄", font);
        layout.beginLayout();
        layout.createLine();
        layout.endLayout();
        QCOMPARE(layout.glyphRuns().value(0).rawFont().familyName(), markerFamilies().at(1));
        QVERIFY(markerFamilies().at(1).startsWith("Nanum Pen"));
    }

    void exitSequence_data()
    {
        QTest::addColumn<bool>("open");
        QTest::addColumn<int>("impactMs");
        QTest::newRow("closed") << false << 580;
        QTest::newRow("open") << true << 130;
    }
    void exitSequence()
    {
        QFETCH(bool, open);
        QFETCH(int, impactMs);
        Options o;
        o.theme = Theme::Day;
        o.open = open;
        SlateWidget w(o);
        w.resize(720, 512);
        w.show();
        QSignalSpy sound(&w, &SlateWidget::clapSound), finished(&w, &SlateWidget::finished);
        QElapsedTimer t;
        t.start();
        w.playExit();
        QVERIFY(sound.wait(1500));
        QVERIFY2(qAbs(t.elapsed() - (impactMs - 90)) < 100, qPrintable(QString::number(t.elapsed())));
        QTest::qWait(200); // 스틱이 닿은 뒤
        const QImage frozen = w.grab().toImage();
        QVERIFY(finished.wait(1500));
        QCOMPARE(w.grab().toImage(), frozen); // 클랩 뒤에는 타임코드가 멈춘다
        QVERIFY2(qAbs(t.elapsed() - impactMs - 700) < 200, qPrintable(QString::number(t.elapsed())));
        QCOMPARE(sound.count(), 1);
        QCOMPARE(finished.count(), 1);
    }
};

QTEST_MAIN(Tests)
#include "tests.moc"
