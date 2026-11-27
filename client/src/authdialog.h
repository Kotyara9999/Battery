#pragma once

#include <QDialog>

class QCheckBox;
class QLineEdit;
class QPushButton;
class QLabel;

class AuthDialog : public QDialog {
    Q_OBJECT

public:
    explicit AuthDialog(QWidget *parent = nullptr);

    QString username() const;
    bool rememberMe() const;

private slots:
    void attemptLogin();
    void attemptRegister();

public slots:
    void setBusy(bool busy);
    void showError(const QString &message);

signals:
    void loginRequested(const QString &username, const QString &password);
    void registerRequested(const QString &username, const QString &password);

private:
    QLineEdit *m_username;
    QLineEdit *m_password;
    QCheckBox *m_rememberMe;
    QLabel *m_status;
    QPushButton *m_loginButton;
    QPushButton *m_registerButton;
};