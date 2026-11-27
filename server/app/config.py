"""Конфигурация приложения."""

from __future__ import annotations

import os
from pathlib import Path

BASE_DIR = Path(__file__).resolve().parent
DB_PATH = Path(os.environ.get("BATTERY_DB_PATH", BASE_DIR / "battery.db"))
JWT_SECRET = os.environ.get("BATTERY_JWT_SECRET", "change-me-in-production-please")
JWT_ALGORITHM = "HS256"
JWT_EXPIRE_MINUTES = int(os.environ.get("BATTERY_JWT_EXPIRE_MINUTES", "60"))
FRIEND_BATTERY_STALE_MINUTES = 15