#pragma once

#include <QJsonObject>
#include <QJsonArray>
#include <QNetworkAccessManager>
#include <QObject>
#include <QString>

class QNetworkReply;
class QSettings;

class ApiClient : public QObject {
    Q_OBJECT

public:
    explicit ApiClient(QObject *parent = nullptr);

    void setServerUrl(const QString &url);
    QString serverUrl() const;
    void setToken(const QString &token);
    void setTokenInMemory(const QString &token);
    QString token() const;

    void login(const QString &username, const QString &password);
    void registerUser(const QString &username, const QString &password);
    void getBattery();
    void updateBattery(int level);
    void getStates();
    void addState(int threshold, int thresholdTo, const QString &description);
    void updateState(int id, int threshold, int thresholdTo, const QString &description);
    void deleteState(int id);
    void addFriend(const QString &username);
    void getFriendsBattery();

signals:
    void loggedIn(const QString &token);
    void authFailed(const QString &error);
    void batteryReceived(int level, const QString &updatedAt);
    void batteryUpdated(int level, const QString &updatedAt);
    void statesReceived(const QJsonArray &states);
    void stateAdded(const QJsonObject &state);
    void stateUpdated(const QJsonObject &state);
    void stateDeleted(int stateId);
    void friendAdded(const QString &status);
    void friendsBatteryReceived(const QJsonArray &friends);
    void errorOccurred(const QString &message);

private:
    void sendRequest(const QString &method, const QString &path,
                     const QJsonObject &body = QJsonObject(),
                     bool requiresAuth = true);
    QUrl apiUrl(const QString &path) const;

    QNetworkAccessManager *m_manager;
    QString m_serverUrl;
    QString m_token;
};