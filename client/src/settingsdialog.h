#pragma once

#include <QDialog>

class QLineEdit;
class QLabel;

class SettingsDialog : public QDialog {
    Q_OBJECT

public:
    explicit SettingsDialog(QWidget *parent = nullptr);

    QString serverUrl() const;

private slots:
    void validate();

private:
    QLineEdit *m_serverUrl;
    QLabel *m_status;
};