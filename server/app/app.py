"""Точка входа FastAPI-приложения."""

from __future__ import annotations

from contextlib import asynccontextmanager

from fastapi import FastAPI
from fastapi.middleware.cors import CORSMiddleware

from .db import init_db
from .main import router


@asynccontextmanager
async def lifespan(app: FastAPI):
    init_db()
    yield


app = FastAPI(title="Social Battery API", version="1.0.0", lifespan=lifespan)

app.add_middleware(
    CORSMiddleware,
    allow_origins=["*"],
    allow_credentials=False,
    allow_methods=["*"],
    allow_headers=["*"],
)

app.include_router(router)


@app.get("/")
def root() -> dict[str, object]:
    return {
        "name": "Social Battery API",
        "docs": "/docs",
        "health": "/health",
        "endpoints": [
            "POST /auth/register",
            "POST /auth/login",
            "GET /users/me/battery",
            "PUT /users/me/battery",
            "GET /users/me/states",
            "POST /users/me/states",
            "POST /friends/add",
            "GET /friends/battery",
        ],
    }


@app.get("/health")
def health() -> dict[str, str]:
    return {"status": "ok"}