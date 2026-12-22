#pragma once
#include "options.h"
#include <QDialog>

class QButtonGroup;
class QComboBox;
class QFormLayout;
class QLineEdit;

class SettingsDialog : public QDialog
{
    Q_OBJECT
public:
    explicit SettingsDialog(const Options &options, QWidget *parent = nullptr);
    Options options() const;
    void accept() override;

private:
    struct Text {
        QString en, ko;
    };
    void translate(QWidget *widget, const char *property, const Text &text);
    QButtonGroup *addChoice(QFormLayout *form, const Text &title, const QList<Text> &labels, int current);

    QComboBox *m_language;
    QButtonGroup *m_theme, *m_backlight, *m_open;
    QComboBox *m_fps;
    std::array<QLineEdit *, FIELD_COUNT> m_fields;
};
