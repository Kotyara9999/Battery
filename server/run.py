"""Запуск сервера: python run.py (порт переопределяется через BATTERY_PORT)"""

from __future__ import annotations

import os

import uvicorn

if __name__ == "__main__":
    host = os.environ.get("BATTERY_HOST", "0.0.0.0")
    port = int(os.environ.get("BATTERY_PORT", "8000"))
    uvicorn.run("app.app:app", host=host, port=port, reload=False)