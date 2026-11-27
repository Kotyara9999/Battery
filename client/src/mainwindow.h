#pragma once

#include <QJsonArray>
#include <QJsonObject>
#include <QMainWindow>

class ApiClient;
class AddStateDialog;
class AuthDialog;
class BatteryWidget;
class QLabel;
class QLineEdit;
class QListWidget;
class QListWidgetItem;
class QSpinBox;
class QTimer;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

    bool isAuthenticated() const { return m_authenticated; }

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void onLoggedIn(const QString &token);
    void onAuthFailed(const QString &error);
    void onBatteryReceived(int level, const QString &updatedAt);
    void onBatteryUpdated(int level, const QString &updatedAt);
    void onStatesReceived(const QJsonArray &states);
    void onStateAdded(const QJsonObject &state);
    void onFriendAdded(const QString &status);
    void onFriendsBatteryReceived(const QJsonArray &friends);
    void onError(const QString &message);

    void saveBattery();
    void openAddStateDialog();
    void openSettingsDialog();
    void addFriend();
    void refreshFriends();
    void showAbout();
    void logout();
    void showStateContextMenu(const QPoint &pos);
    void onStateUpdated(const QJsonObject &state);
    void onStateDeleted(int stateId);

private:
    void buildUi();
    void applyStateDescription(int level);
    void populateStates(const QJsonArray &states);
    void populateFriends(const QJsonArray &friends);
    void requireAuth();

    ApiClient *m_api;
    BatteryWidget *m_battery;
    QListWidget *m_statesList;
    QListWidget *m_friendsList;
    QSpinBox *m_levelSpin;
    QLabel *m_stateDescription;
    QLabel *m_statusLabel;
    QLabel *m_friendsLastUpdate;
    QLineEdit *m_friendInput;
    QTimer *m_friendsTimer;
    QJsonArray m_states;
    QJsonArray m_friends;
    bool m_authDialogShown = false;
    bool m_authenticated = false;
    bool m_rememberMe = true;
};