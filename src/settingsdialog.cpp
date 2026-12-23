#include "settingsdialog.h"
#include "timecode.h"
#include <QButtonGroup>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QRadioButton>

#ifdef Q_OS_WIN
#define CONFIG_DIR_EN "%APPDATA%\\tc-slate-screensaver"
#define CONFIG_DIR_KO CONFIG_DIR_EN " 폴더"
#else
#define CONFIG_DIR_EN ".config in your home folder"
#define CONFIG_DIR_KO "홈 폴더의 .config"
#endif

// 언어를 바꾸면 창을 닫지 않고 글자만 바꾼다
void SettingsDialog::translate(QWidget *widget, const char *property, const Text &text)
{
    const auto apply = [=](int korean) { widget->setProperty(property, korean ? text.ko : text.en); };
    apply(m_language->currentIndex());
    connect(m_language, &QComboBox::currentIndexChanged, widget, apply);
}

QButtonGroup *SettingsDialog::addChoice(QFormLayout *form, const Text &title, const QList<Text> &labels, int current)
{
    auto *group = new QButtonGroup(this);
    auto *row = new QHBoxLayout;
    for (int i = 0; i < labels.size(); ++i) {
        auto *button = new QRadioButton;
        translate(button, "text", labels[i]);
        button->setChecked(i == current);
        group->addButton(button, i);
        row->addWidget(button);
    }
    row->addStretch();
    auto *label = new QLabel;
    translate(label, "text", title);
    form->addRow(label, row);
    return group;
}

SettingsDialog::SettingsDialog(const Options &o, QWidget *parent) : QDialog(parent)
{
    auto *form = new QFormLayout(this);
    m_language = new QComboBox;
    m_language->addItems({"English", "한국어"});
    m_language->setCurrentIndex(o.korean);
    form->addRow("Language", m_language);
    translate(this, "windowTitle", {"TC SLATE Screensaver Settings", "TC SLATE 스크린세이버 설정"});

    m_theme = addChoice(form, {"Theme", "테마"},
                        {{"Auto (sunrise/sunset)", "자동 (일출·일몰)"}, {"Always day", "항상 주간"}, {"Always night", "항상 야간"}},
                        int(o.theme));
    m_backlight = addChoice(form, {"Backlight", "백라이트"},
                            {{"Auto (on at night)", "자동 (야간에 켜짐)"}, {"Always on", "항상 켜기"}, {"Always off", "항상 끄기"}},
                            int(o.backlight));
    m_open = addChoice(form, {"Slate", "슬레이트"}, {{"Always closed", "항상 닫기"}, {"Always open", "항상 열기"}}, o.open);

    m_fps = new QComboBox;
    for (const FpsMode &mode : FPS_MODES)
        m_fps->addItem(mode.label);
    m_fps->setCurrentIndex(o.fpsIndex);
    form->addRow("FPS", m_fps);

    auto *memo = new QGroupBox;
    translate(memo, "title", {"Memo (handwritten on the slate)", "메모 (슬레이트에 손글씨로 표시)"});
    auto *memoForm = new QFormLayout(memo);
    for (int i = 0; i < FIELD_COUNT; ++i) {
        m_fields[i] = new QLineEdit(o.fields[i]);
        auto *label = new QLabel;
        const QString name = FIELD_DEFS[i].label;
        translate(label, "text", {name, QString(name).replace("bottom", "하단")});
        memoForm->addRow(label, m_fields[i]);
    }
    form->addRow(memo);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
    translate(buttons->button(QDialogButtonBox::Save), "text", {"Save", "저장"});
    translate(buttons->button(QDialogButtonBox::Cancel), "text", {"Cancel", "취소"});
    connect(buttons, &QDialogButtonBox::accepted, this, &SettingsDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &SettingsDialog::reject);
    form->addRow(buttons);
}

Options SettingsDialog::options() const
{
    Options o;
    o.theme = Theme(m_theme->checkedId());
    o.backlight = Backlight(m_backlight->checkedId());
    o.open = m_open->checkedId() == 1;
    o.korean = m_language->currentIndex() == 1;
    o.fpsIndex = m_fps->currentIndex();
    for (int i = 0; i < FIELD_COUNT; ++i)
        o.fields[i] = m_fields[i]->text();
    return o;
}

void SettingsDialog::accept()
{
    if (options().save())
        QDialog::accept();
    else
        QMessageBox::warning(this, windowTitle(), options().korean ? "설정을 저장하지 못했습니다. " CONFIG_DIR_KO " 쓰기 권한과 남은 용량을 확인해 주세요."
                                                                   : "Could not save the settings. Check that " CONFIG_DIR_EN " is writable and that there is free space.");
}
