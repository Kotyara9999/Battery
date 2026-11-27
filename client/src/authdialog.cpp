#include "authdialog.h"

#include <QCheckBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

AuthDialog::AuthDialog(QWidget *parent) : QDialog(parent) {
    setWindowTitle(tr("Вход в социальную батарейку"));
    setModal(true);
    setMinimumWidth(360);

    m_username = new QLineEdit(this);
    m_username->setPlaceholderText(tr("Имя пользователя"));

    m_password = new QLineEdit(this);
    m_password->setPlaceholderText(tr("Пароль"));
    m_password->setEchoMode(QLineEdit::Password);

    m_status = new QLabel(this);
    m_status->setWordWrap(true);
    m_status->setStyleSheet(QStringLiteral("color: #b00020;"));

    m_rememberMe = new QCheckBox(tr("Запомнить меня"), this);
    m_rememberMe->setChecked(true);

    m_loginButton = new QPushButton(tr("Войти"), this);
    m_registerButton = new QPushButton(tr("Регистрация"), this);

    auto *buttons = new QHBoxLayout;
    buttons->addWidget(m_loginButton);
    buttons->addWidget(m_registerButton);

    auto *layout = new QVBoxLayout(this);
    auto *form = new QFormLayout;
    form->addRow(tr("Имя"), m_username);
    form->addRow(tr("Пароль"), m_password);
    layout->addLayout(form);
    layout->addWidget(m_rememberMe);
    layout->addWidget(m_status);
    layout->addLayout(buttons);

    connect(m_loginButton, &QPushButton::clicked, this, &AuthDialog::attemptLogin);
    connect(m_registerButton, &QPushButton::clicked, this, &AuthDialog::attemptRegister);
    connect(m_username, &QLineEdit::returnPressed, this, &AuthDialog::attemptLogin);
    connect(m_password, &QLineEdit::returnPressed, this, &AuthDialog::attemptLogin);
}

QString AuthDialog::username() const { return m_username->text().trimmed(); }

bool AuthDialog::rememberMe() const { return m_rememberMe->isChecked(); }

void AuthDialog::setBusy(bool busy) {
    m_loginButton->setEnabled(!busy);
    m_registerButton->setEnabled(!busy);
    m_username->setEnabled(!busy);
    m_password->setEnabled(!busy);
    m_rememberMe->setEnabled(!busy);
}

void AuthDialog::showError(const QString &message) {
    m_status->setText(message);
    setBusy(false);
}

void AuthDialog::attemptLogin() {
    if (m_username->text().trimmed().isEmpty() || m_password->text().isEmpty()) {
        m_status->setText(tr("Заполните имя и пароль"));
        return;
    }
    m_status->clear();
    setBusy(true);
    emit loginRequested(m_username->text().trimmed(), m_password->text());
}

void AuthDialog::attemptRegister() {
    if (m_username->text().trimmed().length() < 3) {
        m_status->setText(tr("Имя должно быть не короче 3 символов"));
        return;
    }
    if (m_password->text().length() < 6) {
        m_status->setText(tr("Пароль должен быть не короче 6 символов"));
        return;
    }
    m_status->clear();
    setBusy(true);
    emit registerRequested(m_username->text().trimmed(), m_password->text());
}