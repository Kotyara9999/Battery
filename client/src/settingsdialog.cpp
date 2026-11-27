#include "settingsdialog.h"

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSettings>
#include <QVBoxLayout>

SettingsDialog::SettingsDialog(QWidget *parent) : QDialog(parent) {
    setWindowTitle(tr("Настройки сервера"));
    setModal(true);
    setMinimumWidth(420);

    m_serverUrl = new QLineEdit(this);
    m_serverUrl->setPlaceholderText(QStringLiteral("http://10.147.17.2:8000"));
    m_serverUrl->setText(QSettings().value(QStringLiteral("server/url"),
                                           QStringLiteral("http://127.0.0.1:8100"))
                             .toString());

    m_status = new QLabel(this);
    m_status->setStyleSheet(QStringLiteral("color: #b00020;"));

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
    buttons->button(QDialogButtonBox::Save)->setText(tr("Сохранить"));

    auto *form = new QFormLayout;
    form->addRow(tr("Адрес сервера (ZeroTier IP)"), m_serverUrl);

    auto *layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(m_status);
    layout->addWidget(buttons);

    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(m_serverUrl, &QLineEdit::textChanged, this, &SettingsDialog::validate);
    validate();
}

QString SettingsDialog::serverUrl() const { return m_serverUrl->text().trimmed(); }

void SettingsDialog::validate() {
    const QString url = m_serverUrl->text().trimmed();
    const bool ok = url.startsWith(QStringLiteral("http://")) || url.startsWith(QStringLiteral("https://"));
    m_status->setText(ok ? QString() : tr("Адрес должен начинаться с http:// или https://"));
    m_status->setVisible(!ok);
}