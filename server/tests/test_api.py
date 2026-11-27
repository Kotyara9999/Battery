"""Тесты API социальной батарейки."""

from __future__ import annotations

import os
import tempfile

import pytest
from fastapi.testclient import TestClient

TMP_DB = os.path.join(tempfile.mkdtemp(), "test.db")
os.environ["BATTERY_DB_PATH"] = TMP_DB

from app.app import app  # noqa: E402
from app.db import init_db  # noqa: E402

init_db()
client = TestClient(app)


def auth(token: str) -> dict[str, str]:
    return {"Authorization": f"Bearer {token}"}


def register(username: str, password: str = "secret123") -> str:
    response = client.post("/auth/register", json={"username": username, "password": password})
    assert response.status_code == 201, response.text
    return response.json()["token"]


def test_health():
    assert client.get("/health").json() == {"status": "ok"}


def test_register_and_login():
    token = register("alice")
    assert token

    duplicate = client.post("/auth/register", json={"username": "alice", "password": "secret123"})
    assert duplicate.status_code == 409

    login = client.post("/auth/login", json={"username": "alice", "password": "secret123"})
    assert login.status_code == 200

    bad = client.post("/auth/login", json={"username": "alice", "password": "wrong"})
    assert bad.status_code == 401


def test_battery_flow():
    token = register("bob")

    battery = client.get("/users/me/battery", headers=auth(token))
    assert battery.status_code == 200
    assert battery.json()["level"] == 0

    updated = client.put("/users/me/battery", json={"level": 42}, headers=auth(token))
    assert updated.status_code == 200
    assert updated.json()["level"] == 42

    invalid = client.put("/users/me/battery", json={"level": 150}, headers=auth(token))
    assert invalid.status_code == 422


def test_states_flow():
    token = register("carol")

    created = client.post(
        "/users/me/states",
        json={"threshold": 70, "description": "Улыбаюсь"},
        headers=auth(token),
    )
    assert created.status_code == 201
    assert created.json()["description"] == "Улыбаюсь"

    duplicate = client.post(
        "/users/me/states",
        json={"threshold": 70, "description": "Другое"},
        headers=auth(token),
    )
    assert duplicate.status_code == 409

    empty = client.post(
        "/users/me/states",
        json={"threshold": 10, "description": ""},
        headers=auth(token),
    )
    assert empty.status_code == 422

    states = client.get("/users/me/states", headers=auth(token))
    assert states.status_code == 200
    assert len(states.json()) == 1
    assert states.json()[0]["threshold_to"] is None


def test_state_ranges():
    token = register("frank")

    ranged = client.post(
        "/users/me/states",
        json={"threshold": 20, "threshold_to": 60, "description": "Нормально"},
        headers=auth(token),
    )
    assert ranged.status_code == 201
    assert ranged.json()["threshold"] == 20
    assert ranged.json()["threshold_to"] == 60

    other = client.post(
        "/users/me/states",
        json={"threshold": 20, "threshold_to": 90, "description": "Шире"},
        headers=auth(token),
    )
    assert other.status_code == 201

    duplicate = client.post(
        "/users/me/states",
        json={"threshold": 20, "threshold_to": 60, "description": "Повтор"},
        headers=auth(token),
    )
    assert duplicate.status_code == 409

    reversed_range = client.post(
        "/users/me/states",
        json={"threshold": 80, "threshold_to": 40, "description": "Неверный"},
        headers=auth(token),
    )
    assert reversed_range.status_code == 422

    out_of_bounds = client.post(
        "/users/me/states",
        json={"threshold": 10, "threshold_to": 120, "description": "Вне диапазона"},
        headers=auth(token),
    )
    assert out_of_bounds.status_code == 422


def test_friends_flow():
    token_a = register("dave")
    token_b = register("erin")

    client.put("/users/me/battery", json={"level": 88}, headers=auth(token_b))

    added = client.post("/friends/add", json={"username": "erin"}, headers=auth(token_a))
    assert added.status_code == 200
    assert added.json()["status"] == "ok"

    again = client.post("/friends/add", json={"username": "erin"}, headers=auth(token_a))
    assert again.json()["status"] == "already_friends"

    missing = client.post("/friends/add", json={"username": "nobody"}, headers=auth(token_a))
    assert missing.status_code == 404

    friends = client.get("/friends/battery", headers=auth(token_a))
    assert friends.status_code == 200
    body = friends.json()
    assert len(body) == 1
    assert body[0]["username"] == "erin"
    assert body[0]["level"] == 88
    assert body[0]["stale"] is False

    # Add a state for erin and verify state_description appears
    client.post(
        "/users/me/states",
        json={"threshold": 80, "threshold_to": 100, "description": "На подъёме"},
        headers=auth(token_b),
    )
    friends2 = client.get("/friends/battery", headers=auth(token_a))
    assert friends2.json()[0]["state_description"] == "На подъёме"


def test_auth_required():
    assert client.get("/users/me/battery").status_code == 401
    assert client.get("/users/me/battery", headers=auth("garbage")).status_code == 401