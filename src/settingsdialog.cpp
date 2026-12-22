#include "settingsdialog.h"
#include "timecode.h"
#include <QButtonGroup>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QRadioButton>

static QButtonGroup *addChoice(QFormLayout *form, const QString &title, const QStringList &labels, int current)
{
    auto *group = new QButtonGroup(form->parentWidget());
    auto *row = new QHBoxLayout;
    for (int i = 0; i < labels.size(); ++i) {
        auto *button = new QRadioButton(labels[i]);
        button->setChecked(i == current);
        group->addButton(button, i);
        row->addWidget(button);
    }
    row->addStretch();
    form->addRow(title, row);
    return group;
}

SettingsDialog::SettingsDialog(const Options &o, QWidget *parent) : QDialog(parent)
{
    setWindowTitle("TC SLATE 스크린세이버 설정");
    auto *form = new QFormLayout(this);
    m_theme = addChoice(form, "테마", {"자동 (일출·일몰)", "항상 주간", "항상 야간"}, int(o.theme));
    m_backlight = addChoice(form, "백라이트", {"자동 (야간에 켜짐)", "항상 켜기", "항상 끄기"}, int(o.backlight));
    m_open = addChoice(form, "슬레이트", {"항상 닫기", "항상 열기"}, o.open);

    m_fps = new QComboBox;
    for (const FpsMode &mode : FPS_MODES)
        m_fps->addItem(mode.label);
    m_fps->setCurrentIndex(o.fpsIndex);
    form->addRow("FPS", m_fps);

    auto *memo = new QGroupBox("메모 (슬레이트에 손글씨로 표시)");
    auto *memoForm = new QFormLayout(memo);
    for (int i = 0; i < FIELD_COUNT; ++i) {
        m_fields[i] = new QLineEdit(o.fields[i]);
        memoForm->addRow(FIELD_DEFS[i].label, m_fields[i]);
    }
    form->addRow(memo);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
    buttons->button(QDialogButtonBox::Save)->setText("저장");
    buttons->button(QDialogButtonBox::Cancel)->setText("취소");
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
        QMessageBox::warning(this, windowTitle(), "설정을 저장하지 못했습니다. 홈 폴더의 .config 쓰기 권한과 남은 용량을 확인해 주세요.");
}
