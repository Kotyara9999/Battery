"""Pydantic-схемы запросов и ответов."""

from __future__ import annotations

from datetime import datetime

from pydantic import BaseModel, ConfigDict, Field


class RegisterRequest(BaseModel):
    username: str = Field(min_length=3, max_length=64)
    password: str = Field(min_length=6, max_length=128)


class LoginRequest(BaseModel):
    username: str
    password: str


class TokenResponse(BaseModel):
    token: str
    token_type: str = "bearer"


class BatteryResponse(BaseModel):
    model_config = ConfigDict(from_attributes=True)

    level: int
    updated_at: datetime


class BatteryUpdateRequest(BaseModel):
    level: int = Field(ge=0, le=100)


class StateResponse(BaseModel):
    model_config = ConfigDict(from_attributes=True)

    id: int
    threshold: int = Field(ge=0, le=100)
    threshold_to: int | None = Field(default=None, ge=0, le=100)
    description: str = Field(min_length=1, max_length=500)


class StateCreateRequest(BaseModel):
    threshold: int = Field(ge=0, le=100)
    threshold_to: int | None = Field(default=None, ge=0, le=100)
    description: str = Field(min_length=1, max_length=500)


class FriendAddRequest(BaseModel):
    username: str


class FriendBatteryResponse(BaseModel):
    username: str
    level: int
    updated_at: datetime
    stale: bool = False
    state_description: str | None = None


class StatusResponse(BaseModel):
    status: str