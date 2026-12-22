#pragma once
#include "options.h"
#include <QDialog>

class QButtonGroup;
class QComboBox;
class QLineEdit;

class SettingsDialog : public QDialog
{
    Q_OBJECT
public:
    explicit SettingsDialog(const Options &options, QWidget *parent = nullptr);
    Options options() const;
    void accept() override;

private:
    QButtonGroup *m_theme, *m_backlight, *m_open;
    QComboBox *m_fps;
    std::array<QLineEdit *, FIELD_COUNT> m_fields;
};
