#include "apiclient.h"

#include <QJsonDocument>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSettings>
#include <QStringList>
#include <QUrl>

namespace {

QString detailMessage(const QJsonObject &obj, int status) {
    const QJsonValue detail = obj.value(QStringLiteral("detail"));
    if (detail.isString())
        return detail.toString();
    if (detail.isArray()) {
        QStringList parts;
        for (const QJsonValue &item : detail.toArray())
            parts << item.toObject().value(QStringLiteral("msg")).toString();
        parts.removeAll(QString());
        if (!parts.isEmpty())
            return parts.join(QStringLiteral("; "));
    }
    return QStringLiteral("HTTP %1").arg(status);
}

} // namespace

ApiClient::ApiClient(QObject *parent)
    : QObject(parent), m_manager(new QNetworkAccessManager(this)) {
    QSettings settings;
    m_serverUrl = settings.value("server/url", QStringLiteral("http://127.0.0.1:8100")).toString();
    m_token = settings.value("auth/token", QString()).toString();
}

void ApiClient::setServerUrl(const QString &url) {
    QString normalized = url.trimmed();
    if (!normalized.isEmpty() && !normalized.endsWith('/'))
        normalized += '/';
    m_serverUrl = normalized;
    QSettings().setValue("server/url", normalized);
}

QString ApiClient::serverUrl() const { return m_serverUrl; }

void ApiClient::setToken(const QString &token) {
    m_token = token;
    QSettings().setValue("auth/token", token);
}

void ApiClient::setTokenInMemory(const QString &token) {
    m_token = token;
    QSettings().remove("auth/token");
}

QString ApiClient::token() const { return m_token; }

QUrl ApiClient::apiUrl(const QString &path) const {
    QString base = m_serverUrl;
    if (base.isEmpty())
        base = QStringLiteral("http://127.0.0.1:8100/");
    if (!base.endsWith('/'))
        base += '/';
    return QUrl(base + path);
}

void ApiClient::sendRequest(const QString &method, const QString &path,
                            const QJsonObject &body, bool requiresAuth) {
    QNetworkRequest request(apiUrl(path));
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    request.setTransferTimeout(15000);
    if (requiresAuth && !m_token.isEmpty())
        request.setRawHeader("Authorization", QByteArray("Bearer ") + m_token.toUtf8());

    QByteArray payload;
    if (!body.isEmpty())
        payload = QJsonDocument(body).toJson(QJsonDocument::Compact);

    QNetworkReply *reply = m_manager->sendCustomRequest(request, method.toUtf8(), payload);
    connect(reply, &QNetworkReply::finished, this, [this, reply, path, method]() {
        reply->deleteLater();

        const QByteArray data = reply->readAll();
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();

        const QJsonDocument doc = QJsonDocument::fromJson(data);
        const QJsonObject obj = doc.isObject() ? doc.object() : QJsonObject();
        const QJsonArray arr = doc.isArray() ? doc.array() : QJsonArray();

        // На HTTP-ошибках QNetworkReply тоже выставляет error(), поэтому статус проверяем первым.
        if (status >= 400) {
            const QString detail = detailMessage(obj, status);
            if (status == 401)
                emit authFailed(detail);
            else
                emit errorOccurred(QStringLiteral("%1 (%2 %3)")
                                       .arg(detail, method, reply->url().toString()));
            return;
        }
        if (reply->error() != QNetworkReply::NoError) {
            emit errorOccurred(QStringLiteral("%1\nЗапрос: %2 %3")
                                   .arg(reply->errorString(), method,
                                        reply->url().toString()));
            return;
        }

        if (path == QLatin1String("auth/login") || path == QLatin1String("auth/register")) {
            const QString token = obj.value(QStringLiteral("token")).toString();
            if (token.isEmpty()) {
                emit authFailed(QStringLiteral("Сервер не вернул токен"));
            } else {
                emit loggedIn(token);
            }
        } else if (path == QLatin1String("users/me/battery")) {
            const int level = obj.value(QStringLiteral("level")).toInt(-1);
            const QString updatedAt = obj.value(QStringLiteral("updated_at")).toString();
            if (method == QLatin1String("PUT"))
                emit batteryUpdated(level, updatedAt);
            else
                emit batteryReceived(level, updatedAt);
        } else if (path.startsWith(QLatin1String("users/me/states"))) {
            if (method == QLatin1String("GET"))
                emit statesReceived(arr);
            else if (method == QLatin1String("POST"))
                emit stateAdded(obj);
            else if (method == QLatin1String("PUT"))
                emit stateUpdated(obj);
            else if (method == QLatin1String("DELETE")) {
                const int id = path.mid(path.lastIndexOf('/') + 1).toInt();
                emit stateDeleted(id);
            }
        } else if (path == QLatin1String("friends/add")) {
            emit friendAdded(obj.value(QStringLiteral("status")).toString());
        } else if (path == QLatin1String("friends/battery")) {
            emit friendsBatteryReceived(arr);
        }
    });
}

void ApiClient::login(const QString &username, const QString &password) {
    sendRequest(QStringLiteral("POST"), QStringLiteral("auth/login"),
                {{QStringLiteral("username"), username}, {QStringLiteral("password"), password}},
                false);
}

void ApiClient::registerUser(const QString &username, const QString &password) {
    sendRequest(QStringLiteral("POST"), QStringLiteral("auth/register"),
                {{QStringLiteral("username"), username}, {QStringLiteral("password"), password}},
                false);
}

void ApiClient::getBattery() {
    sendRequest(QStringLiteral("GET"), QStringLiteral("users/me/battery"));
}

void ApiClient::updateBattery(int level) {
    sendRequest(QStringLiteral("PUT"), QStringLiteral("users/me/battery"),
                {{QStringLiteral("level"), level}});
}

void ApiClient::getStates() {
    sendRequest(QStringLiteral("GET"), QStringLiteral("users/me/states"));
}

void ApiClient::addState(int threshold, int thresholdTo, const QString &description) {
    QJsonObject body;
    body[QStringLiteral("threshold")] = threshold;
    if (thresholdTo >= 0)
        body[QStringLiteral("threshold_to")] = thresholdTo;
    body[QStringLiteral("description")] = description;
    sendRequest(QStringLiteral("POST"), QStringLiteral("users/me/states"), body);
}

void ApiClient::updateState(int id, int threshold, int thresholdTo, const QString &description) {
    QJsonObject body;
    body[QStringLiteral("threshold")] = threshold;
    if (thresholdTo >= 0)
        body[QStringLiteral("threshold_to")] = thresholdTo;
    body[QStringLiteral("description")] = description;
    sendRequest(QStringLiteral("PUT"), QStringLiteral("users/me/states/%1").arg(id), body);
}

void ApiClient::deleteState(int id) {
    sendRequest(QStringLiteral("DELETE"), QStringLiteral("users/me/states/%1").arg(id));
}

void ApiClient::addFriend(const QString &username) {
    sendRequest(QStringLiteral("POST"), QStringLiteral("friends/add"),
                {{QStringLiteral("username"), username}});
}

void ApiClient::getFriendsBattery() {
    sendRequest(QStringLiteral("GET"), QStringLiteral("friends/battery"));
}