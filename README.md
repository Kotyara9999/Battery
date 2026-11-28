# Трекер социальной батарейки

Клиент-серверное приложение для отслеживания уровня «социальной батарейки» в кругу друзей.

## Структура проекта

```
Battery/
├── Plan.md              # Техническое задание
├── server/              # Сервер (Python / FastAPI)
│   ├── app/
│   │   ├── app.py       # FastAPI-приложение
│   │   ├── auth.py      # JWT + bcrypt
│   │   ├── config.py    # Конфигурация
│   │   ├── db.py        # Модели SQLAlchemy + SQLite
│   │   ├── main.py      # Роутеры (все эндпоинты)
│   │   └── schemas.py   # Pydantic-схемы
│   ├── tests/
│   │   └── test_api.py  # Тесты (6 шт.)
│   ├── requirements.txt
│   └── run.py           # Точка входа
└── client/              # Клиент (C++ / Qt 6 Widgets)
    ├── CMakeLists.txt
    ├── resources/
    │   ├── app.qrc
    │   └── icon.svg
    └── src/
        ├── main.cpp
        ├── mainwindow.h / .cpp
        ├── batterywidget.h / .cpp
        ├── apiclient.h / .cpp
        ├── authdialog.h / .cpp
        ├── addstatedialog.h / .cpp
        └── settingsdialog.h / .cpp
```

## Запуск сервера

```bash
cd server
pip install -r requirements.txt
python run.py
```

Сервер слушает `0.0.0.0:8000`. Порт переопределяется переменной `BATTERY_PORT`:

```bash
set BATTERY_PORT=8100
python run.py
```

Документация: `http://<адрес>:8000/docs`

### Тесты

```bash
cd server
python -m pytest tests -v
```

## Сборка клиента

Требуется:
- Qt 6 (Widgets, Network, Svg)
- CMake ≥ 3.21
- Компилятор C++17 (MinGW или MSVC)

```bash
cd client
cmake -B build -G Ninja ^
  -DCMAKE_PREFIX_PATH=C:/my/Programs/Qt/6.12.1/mingw_64 ^
  -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

Деплой зависимостей (один раз после сборки):

```bash
C:\my\Programs\Qt\6.12.1\mingw_64\bin\windeployqt.exe --release --no-translations build\battery_client.exe
```

## Использование

1. Запустите сервер.
2. Запустите `battery_client.exe`.
3. При первом запуске откроется окно авторизации — зарегистрируйтесь или войдите.
4. Настройте адрес сервера: меню «Приложение → Настройки сервера» (по умолчанию `http://127.0.0.1:8000`).
5. Установите уровень заряда (перетаскивание по батарейке, колесо мыши или спинбокс).
6. Нажмите «Сохранить» для отправки на сервер.
7. Добавьте состояния (порог + описание) кнопкой «Добавить состояние».
8. Добавьте друга по имени — список друзей отображается справа, его заряд и состояние обновляются каждые 60 секунд или кнопкой «Обновить».

## Переменные окружения сервера

| Переменная | По умолчанию | Описание |
|---|---|---|
| `BATTERY_DB_PATH` | `server/app/battery.db` | Путь к SQLite-файлу |
| `BATTERY_JWT_SECRET` | (встроенный) | Секрет для подписи JWT |
| `BATTERY_JWT_EXPIRE_MINUTES` | `60` | Время жизни токена |
| `BATTERY_HOST` | `0.0.0.0` | Адрес прослушивания |
| `BATTERY_PORT` | `8000` | Порт |

## Технологии

- **Сервер:** FastAPI, Uvicorn, SQLAlchemy, SQLite, PyJWT, bcrypt
- **Клиент:** C++17, Qt 6 Widgets/Network/Svg, CMake, QNetworkAccessManager, QSettings

## Возможности расширения

- Перенести выбор сервера в меню регистрации.
- Добавить поддержку смайликов.
- Добавить совместимость с Telegramm. Добавлять текущий статус из приложения в статус в месенджере.
- Проверить на безопасность. В некоторых местах обнаружены возможные места для SQL-инъекций.
- Портировать на Android