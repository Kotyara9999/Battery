#include "mainwindow.h"
//комит
#include "addstatedialog.h"
#include "apiclient.h"
#include "authdialog.h"
#include "batterywidget.h"
#include "settingsdialog.h"

#include <QAction>
#include <QApplication>
#include <QCloseEvent>
#include <climits>
#include <QDateTime>
#include <QDialog>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QSpinBox>
#include <QStatusBar>
#include <QTimer>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    m_api = new ApiClient(this);
    buildUi();

    connect(m_api, &ApiClient::loggedIn, this, &MainWindow::onLoggedIn);
    connect(m_api, &ApiClient::authFailed, this, &MainWindow::onAuthFailed);
    connect(m_api, &ApiClient::batteryReceived, this, &MainWindow::onBatteryReceived);
    connect(m_api, &ApiClient::batteryUpdated, this, &MainWindow::onBatteryUpdated);
    connect(m_api, &ApiClient::statesReceived, this, &MainWindow::onStatesReceived);
    connect(m_api, &ApiClient::stateAdded, this, &MainWindow::onStateAdded);
    connect(m_api, &ApiClient::stateUpdated, this, &MainWindow::onStateUpdated);
    connect(m_api, &ApiClient::stateDeleted, this, &MainWindow::onStateDeleted);
    connect(m_api, &ApiClient::friendAdded, this, &MainWindow::onFriendAdded);
    connect(m_api, &ApiClient::friendsBatteryReceived, this, &MainWindow::onFriendsBatteryReceived);
    connect(m_api, &ApiClient::errorOccurred, this, &MainWindow::onError);

    m_friendsTimer = new QTimer(this);
    m_friendsTimer->setInterval(60 * 1000);
    connect(m_friendsTimer, &QTimer::timeout, this, &MainWindow::refreshFriends);
    connect(m_battery, &BatteryWidget::levelChanged, this, [this](int level) {
        m_levelSpin->setValue(level);
        applyStateDescription(level);
    });

    if (m_api->token().isEmpty()) {
        requireAuth();
    } else {
        m_authenticated = true;
        m_api->getBattery();
        m_api->getStates();
        refreshFriends();
        m_friendsTimer->start();
    }
}

void MainWindow::buildUi() {
    setWindowTitle(tr("Социальная батарейка"));
    resize(900, 560);

    m_battery = new BatteryWidget(this);
    m_battery->setToolTip(tr("Тяните мышью или крутите колесо, чтобы изменить заряд"));
    m_levelSpin = new QSpinBox(this);
    m_levelSpin->setRange(0, 100);
    m_levelSpin->setSuffix(tr(" %"));
    connect(m_levelSpin, QOverload<int>::of(&QSpinBox::valueChanged), m_battery,
            &BatteryWidget::setLevel);
    connect(m_levelSpin, QOverload<int>::of(&QSpinBox::valueChanged), this,
            [this](int level) { applyStateDescription(level); });
    m_stateDescription = new QLabel(this);
    m_stateDescription->setWordWrap(true);
    m_stateDescription->setStyleSheet(QStringLiteral("padding: 6px; color: #333;"));

    auto *saveButton = new QPushButton(tr("Сохранить"), this);
    auto *addStateButton = new QPushButton(tr("Добавить состояние"), this);
    auto *refreshFriendsButton = new QPushButton(tr("Обновить"), this);
    auto *addFriendButton = new QPushButton(tr("Добавить друга"), this);

    auto *batteryLayout = new QVBoxLayout;
    batteryLayout->addWidget(m_battery, 0, Qt::AlignCenter);
    batteryLayout->addWidget(m_levelSpin, 0, Qt::AlignCenter);
    batteryLayout->addWidget(m_stateDescription, 0, Qt::AlignCenter);
    batteryLayout->addWidget(saveButton);
    batteryLayout->addWidget(addStateButton);
    batteryLayout->addStretch(1);

    m_statesList = new QListWidget(this);
    m_statesList->setContextMenuPolicy(Qt::CustomContextMenu);
    auto *statesLayout = new QVBoxLayout;
    statesLayout->addWidget(new QLabel(tr("Состояния"), this));
    statesLayout->addWidget(m_statesList, 1);

    m_friendInput = new QLineEdit(this);
    m_friendInput->setPlaceholderText(tr("Имя друга"));

    m_friendsLastUpdate = new QLabel(tr("ещё не обновлялось"), this);
    m_friendsLastUpdate->setStyleSheet(QStringLiteral("color: #666; font-size: 11px;"));

    m_friendsList = new QListWidget(this);

    auto *friendsLayout = new QVBoxLayout;
    friendsLayout->addWidget(new QLabel(tr("Друзья"), this));
    friendsLayout->addWidget(m_friendInput);
    friendsLayout->addWidget(addFriendButton);
    auto *refreshRow = new QHBoxLayout;
    refreshRow->addWidget(refreshFriendsButton);
    refreshRow->addWidget(m_friendsLastUpdate, 1);
    friendsLayout->addLayout(refreshRow);
    friendsLayout->addWidget(m_friendsList, 1);

    auto *mainLayout = new QHBoxLayout;
    mainLayout->addLayout(batteryLayout, 1);
    mainLayout->addLayout(statesLayout, 1);
    mainLayout->addLayout(friendsLayout, 1);

    auto *central = new QWidget(this);
    central->setLayout(mainLayout);
    setCentralWidget(central);

    m_statusLabel = new QLabel(this);
    statusBar()->addWidget(m_statusLabel);

    auto *fileMenu = menuBar()->addMenu(tr("&Приложение"));
    auto *settingsAction = fileMenu->addAction(tr("&Настройки сервера"));
    auto *aboutAction = fileMenu->addAction(tr("&О программе"));
    fileMenu->addSeparator();
    auto *logoutAction = fileMenu->addAction(tr("В&ыйти из аккаунта"));

    connect(settingsAction, &QAction::triggered, this, &MainWindow::openSettingsDialog);
    connect(aboutAction, &QAction::triggered, this, &MainWindow::showAbout);
    connect(logoutAction, &QAction::triggered, this, &MainWindow::logout);
    connect(saveButton, &QPushButton::clicked, this, &MainWindow::saveBattery);
    connect(addStateButton, &QPushButton::clicked, this, &MainWindow::openAddStateDialog);
    connect(refreshFriendsButton, &QPushButton::clicked, this, &MainWindow::refreshFriends);
    connect(addFriendButton, &QPushButton::clicked, this, &MainWindow::addFriend);
    connect(m_friendInput, &QLineEdit::returnPressed, this, &MainWindow::addFriend);
    connect(m_statesList, &QListWidget::customContextMenuRequested, this,
            &MainWindow::showStateContextMenu);
    connect(m_statesList, &QListWidget::itemClicked, this, [this](QListWidgetItem *item) {
        if (item == nullptr)
            return;
        bool ok = false;
        const int threshold = item->data(Qt::UserRole + 1).toInt(&ok);
        const int level = ok ? threshold : m_levelSpin->value();
        m_levelSpin->setValue(level);
        m_battery->setLevel(level);
        applyStateDescription(level);
    });
}

void MainWindow::requireAuth() {
    if (m_authDialogShown)
        return;
    m_authDialogShown = true;

    auto *dialog = new AuthDialog(this);
    connect(dialog, &AuthDialog::loginRequested, m_api, &ApiClient::login);
    connect(dialog, &AuthDialog::registerRequested, m_api, &ApiClient::registerUser);
    connect(m_api, &ApiClient::loggedIn, dialog, [this, dialog]() {
        m_rememberMe = dialog->rememberMe();
        dialog->accept();
    });
    connect(m_api, &ApiClient::authFailed, dialog, &AuthDialog::showError);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    connect(dialog, &QDialog::finished, this, [this]() { m_authDialogShown = false; });
    dialog->exec();
}

void MainWindow::onLoggedIn(const QString &token) {
    m_authenticated = true;
    if (m_rememberMe)
        m_api->setToken(token);
    else
        m_api->setTokenInMemory(token);
    m_statusLabel->setText(tr("Авторизация выполнена"));
    m_api->getBattery();
    m_api->getStates();
    refreshFriends();
    m_friendsTimer->start();
}

void MainWindow::onAuthFailed(const QString &error) {
    m_statusLabel->setText(tr("Ошибка авторизации: %1").arg(error));
    if (!m_api->token().isEmpty()) {
        m_api->setToken(QString());
        m_friendsTimer->stop();
        requireAuth();
    }
}

void MainWindow::onBatteryReceived(int level, const QString &updatedAt) {
    m_battery->setLevel(level);
    m_levelSpin->setValue(level);
    applyStateDescription(level);
    m_statusLabel->setText(tr("Заряд получен, обновлено: %1").arg(updatedAt));
}

void MainWindow::onBatteryUpdated(int level, const QString &updatedAt) {
    m_battery->setLevel(level);
    m_levelSpin->setValue(level);
    applyStateDescription(level);
    m_statusLabel->setText(tr("Заряд сохранён: %1% (%2)").arg(level).arg(updatedAt));
}

void MainWindow::onStatesReceived(const QJsonArray &states) {
    m_states = states;
    populateStates(states);
}

void MainWindow::onStateAdded(const QJsonObject &state) {
    m_states.append(state);
    populateStates(m_states);
    m_statusLabel->setText(tr("Состояние добавлено"));
}

void MainWindow::onFriendAdded(const QString &status) {
    if (status == QLatin1String("already_friends"))
        m_statusLabel->setText(tr("Этот пользователь уже у вас в друзьях"));
    else
        m_statusLabel->setText(tr("Друг добавлен"));
    refreshFriends();
}

void MainWindow::onFriendsBatteryReceived(const QJsonArray &friends) {
    m_friends = friends;
    populateFriends(friends);
    m_friendsLastUpdate->setText(
        QDateTime::currentDateTime().toString(QStringLiteral("dd.MM.yyyy HH:mm:ss")));
}

void MainWindow::onError(const QString &message) {
    m_statusLabel->setText(tr("Ошибка: %1").arg(message));
    QString text = message;
    if (message.contains(QLatin1String("onnection"), Qt::CaseInsensitive) ||
        message.contains(QLatin1String("connect"), Qt::CaseInsensitive))
        text += tr("\n\nПроверьте адрес сервера (Приложение → Настройки сервера). Текущий адрес: %1")
                    .arg(m_api->serverUrl());
    QMessageBox::warning(this, tr("Ошибка сети"), text);
}

void MainWindow::saveBattery() {
    const int level = m_levelSpin->value();
    if (level < 0 || level > 100) {
        QMessageBox::warning(this, tr("Валидация"), tr("Уровень заряда должен быть от 0 до 100"));
        return;
    }
    m_api->updateBattery(level);
}

void MainWindow::openAddStateDialog() {
    AddStateDialog dialog(this);
    if (dialog.exec() != QDialog::Accepted)
        return;
    if (dialog.description().isEmpty()) {
        QMessageBox::warning(this, tr("Валидация"), tr("Описание не может быть пустым"));
        return;
    }
    m_api->addState(dialog.threshold(), dialog.thresholdTo(), dialog.description());
}

void MainWindow::populateFriends(const QJsonArray &friends) {
    m_friendsList->clear();
    for (const QJsonValue &value : friends) {
        const QJsonObject obj = value.toObject();
        const QString username = obj.value(QStringLiteral("username")).toString();
        const int level = obj.value(QStringLiteral("level")).toInt(0);
        const bool stale = obj.value(QStringLiteral("stale")).toBool(false);
        const QString description = obj.value(QStringLiteral("state_description")).toString();

        QString text = tr("%1 — %2%").arg(username).arg(level);
        if (!description.isEmpty())
            text += tr(" — %1").arg(description);

        auto *item = new QListWidgetItem(text, m_friendsList);
        if (stale) {
            item->setForeground(QColor(130, 130, 130));
        } else {
            item->setForeground(level > 50 ? QColor(40, 150, 90)
                                  : level > 20 ? QColor(200, 140, 30)
                                               : QColor(200, 60, 60));
        }
    }
}

void MainWindow::openSettingsDialog() {
    SettingsDialog dialog(this);
    if (dialog.exec() == QDialog::Accepted)
        m_api->setServerUrl(dialog.serverUrl());
}

void MainWindow::addFriend() {
    const QString username = m_friendInput->text().trimmed();
    if (username.isEmpty()) {
        QMessageBox::warning(this, tr("Валидация"), tr("Введите имя пользователя"));
        return;
    }
    m_api->addFriend(username);
    m_friendInput->clear();
}

void MainWindow::refreshFriends() {
    if (m_api->token().isEmpty())
        return;
    m_api->getFriendsBattery();
}

void MainWindow::showAbout() {
    QMessageBox::about(
        this, tr("О программе"),
        tr("Социальная батарейка\n\n"
           "Клиент-серверный трекер уровня «социальной батарейки».\n"
           "Сервер: Python / FastAPI, клиент: C++ / Qt 6.\n"
           "Связь по HTTP + JSON через ZeroTier."));
}

void MainWindow::applyStateDescription(int level) {
    QString bestDescription;
    int bestRangeSize = INT_MAX;
    for (const QJsonValue &value : m_states) {
        const QJsonObject obj = value.toObject();
        const int threshold = obj.value(QStringLiteral("threshold")).toInt(-1);
        const QJsonValue toVal = obj.value(QStringLiteral("threshold_to"));
        const int thresholdTo = toVal.isNull() ? threshold : toVal.toInt(threshold);

        if (threshold < 0 || level < threshold || level > thresholdTo)
            continue;

        const int rangeSize = thresholdTo - threshold;
        if (rangeSize < bestRangeSize) {
            bestRangeSize = rangeSize;
            bestDescription = obj.value(QStringLiteral("description")).toString();
        }
    }
    m_stateDescription->setText(bestDescription.isEmpty()
                                    ? tr("Нет описания для этого уровня")
                                    : bestDescription);
}

void MainWindow::populateStates(const QJsonArray &states) {
    m_statesList->clear();
    for (const QJsonValue &value : states) {
        const QJsonObject obj = value.toObject();
        const int threshold = obj.value(QStringLiteral("threshold")).toInt(0);
        const QJsonValue toVal = obj.value(QStringLiteral("threshold_to"));
        const QString description = obj.value(QStringLiteral("description")).toString();

        QString label;
        if (toVal.isNull())
            label = tr("%1% — %2").arg(threshold).arg(description);
        else
            label = tr("%1–%2% — %3").arg(threshold).arg(toVal.toInt(threshold)).arg(description);

        auto *item = new QListWidgetItem(label, m_statesList);
        item->setData(Qt::UserRole, obj.value(QStringLiteral("id")).toInt());
        item->setData(Qt::UserRole + 1, threshold);
        m_statesList->addItem(item);
    }
}

void MainWindow::logout() {
    m_api->setToken(QString());
    m_authenticated = false;
    m_friendsTimer->stop();
    m_states = QJsonArray();
    m_friends = QJsonArray();
    m_statesList->clear();
    m_friendsList->clear();
    m_friendsLastUpdate->setText(tr("ещё не обновлялось"));
    m_battery->setLevel(0);
    m_levelSpin->setValue(0);
    m_stateDescription->clear();
    m_statusLabel->setText(tr("Вы вышли из аккаунта"));
    QCoreApplication::exit(0);
}

void MainWindow::showStateContextMenu(const QPoint &pos) {
    QListWidgetItem *item = m_statesList->itemAt(pos);
    if (item == nullptr)
        return;

    QMenu menu(this);
    auto *editAction = menu.addAction(tr("Изменить"));
    auto *deleteAction = menu.addAction(tr("Удалить"));

    QAction *selected = menu.exec(m_statesList->mapToGlobal(pos));
    if (selected == nullptr)
        return;

    const int stateId = item->data(Qt::UserRole).toInt();

    if (selected == editAction) {
        // Найти состояние в m_states по id
        QJsonObject stateObj;
        for (const QJsonValue &v : m_states) {
            if (v.toObject().value(QStringLiteral("id")).toInt() == stateId) {
                stateObj = v.toObject();
                break;
            }
        }

        AddStateDialog dialog(this);
        dialog.setWindowTitle(tr("Изменить состояние"));
        dialog.setValues(stateObj.value(QStringLiteral("threshold")).toInt(0),
                         stateObj.value(QStringLiteral("threshold_to")).isUndefined()
                             ? -1
                             : stateObj.value(QStringLiteral("threshold_to")).toInt(-1),
                         stateObj.value(QStringLiteral("description")).toString());
        if (dialog.exec() == QDialog::Accepted) {
            m_api->updateState(stateId, dialog.threshold(), dialog.thresholdTo(),
                               dialog.description());
        }
    } else if (selected == deleteAction) {
        m_api->deleteState(stateId);
    }
}

void MainWindow::onStateUpdated(const QJsonObject &) {
    m_statusLabel->setText(tr("Состояние обновлено"));
    m_api->getStates();
}

void MainWindow::onStateDeleted(int) {
    m_statusLabel->setText(tr("Состояние удалено"));
    m_api->getStates();
}

void MainWindow::closeEvent(QCloseEvent *event) {
    m_friendsTimer->stop();
    QMainWindow::closeEvent(event);
}