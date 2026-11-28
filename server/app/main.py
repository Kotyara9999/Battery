"""Роутеры FastAPI: аутентификация, батарея, состояния, друзья."""

from __future__ import annotations

from datetime import datetime, timedelta, timezone

from fastapi import APIRouter, Depends, HTTPException, status
from sqlalchemy import func, select
from sqlalchemy.orm import Session

from .auth import create_access_token, get_current_user, get_db, hash_password, verify_password
from .config import FRIEND_BATTERY_STALE_MINUTES
from .db import (
    Battery,
    State,
    User,
    are_friends,
    friends_table,
    get_or_create_battery,
)
from .schemas import (
    BatteryResponse,
    BatteryUpdateRequest,
    FriendAddRequest,
    FriendBatteryResponse,
    LoginRequest,
    RegisterRequest,
    StateCreateRequest,
    StateResponse,
    StatusResponse,
    TokenResponse,
)

router = APIRouter()


def _is_stale(updated_at: datetime) -> bool:
    if updated_at.tzinfo is None:
        updated_at = updated_at.replace(tzinfo=timezone.utc)
    return datetime.now(timezone.utc) - updated_at > timedelta(minutes=FRIEND_BATTERY_STALE_MINUTES)


@router.post("/auth/register", response_model=TokenResponse, status_code=status.HTTP_201_CREATED)
def register(payload: RegisterRequest, db: Session = Depends(get_db)) -> TokenResponse:
    username = payload.username.strip()
    if not username:
        raise HTTPException(status_code=400, detail="Имя пользователя не может быть пустым")
    #проверить на sql инъекцию
    exists = db.execute(select(User).where(User.username == username)).scalar_one_or_none()
    if exists is not None:
        raise HTTPException(status_code=409, detail="Пользователь уже существует")

    user = User(username=username, password_hash=hash_password(payload.password))
    db.add(user)
    db.commit()
    db.refresh(user)

    get_or_create_battery(db, user.id)
    return TokenResponse(token=create_access_token(user.id))


@router.post("/auth/login", response_model=TokenResponse)
def login(payload: LoginRequest, db: Session = Depends(get_db)) -> TokenResponse:
    #проверить на sql инъекцию
    user = db.execute(select(User).where(User.username == payload.username)).scalar_one_or_none()
    if user is None or not verify_password(payload.password, user.password_hash):
        raise HTTPException(
            status_code=status.HTTP_401_UNAUTHORIZED,
            detail="Неверное имя пользователя или пароль",
        )
    return TokenResponse(token=create_access_token(user.id))


@router.get("/users/me/battery", response_model=BatteryResponse)
def get_my_battery(
    user: User = Depends(get_current_user), db: Session = Depends(get_db)
) -> Battery:
    return get_or_create_battery(db, user.id)


@router.put("/users/me/battery", response_model=BatteryResponse)
def update_my_battery(
    payload: BatteryUpdateRequest,
    user: User = Depends(get_current_user),
    db: Session = Depends(get_db),
) -> Battery:
    battery = get_or_create_battery(db, user.id)
    battery.level = payload.level
    battery.updated_at = datetime.now(timezone.utc)
    db.commit()
    db.refresh(battery)
    return battery


@router.get("/users/me/states", response_model=list[StateResponse])
def get_my_states(
    user: User = Depends(get_current_user), db: Session = Depends(get_db)
) -> list[State]:
    rows = db.execute(
        select(State).where(State.user_id == user.id).order_by(State.threshold.desc())
    ).scalars()
    return list(rows)


@router.post("/users/me/states", response_model=StateResponse, status_code=status.HTTP_201_CREATED)
def add_my_state(
    payload: StateCreateRequest,
    user: User = Depends(get_current_user),
    db: Session = Depends(get_db),
) -> State:
    if payload.threshold_to is not None and payload.threshold_to < payload.threshold:
        raise HTTPException(status_code=422, detail="Верхняя граница должна быть >= нижней")

    duplicate = db.execute(
        select(State).where(
            State.user_id == user.id,
            State.threshold == payload.threshold,
            State.threshold_to == payload.threshold_to,
        )
    ).scalar_one_or_none()
    if duplicate is not None:
        raise HTTPException(status_code=409, detail="Такое состояние уже существует")

    state = State(
        user_id=user.id,
        threshold=payload.threshold,
        threshold_to=payload.threshold_to,
        description=payload.description.strip(),
    )
    db.add(state)
    db.commit()
    db.refresh(state)
    return state


@router.put("/users/me/states/{state_id}", response_model=StateResponse)
def update_my_state(
    state_id: int,
    payload: StateCreateRequest,
    user: User = Depends(get_current_user),
    db: Session = Depends(get_db),
) -> State:
    if payload.threshold_to is not None and payload.threshold_to < payload.threshold:
        raise HTTPException(status_code=422, detail="Верхняя граница должна быть >= нижней")

    state = db.get(State, state_id)
    if state is None or state.user_id != user.id:
        raise HTTPException(status_code=404, detail="Состояние не найдено")

    state.threshold = payload.threshold
    state.threshold_to = payload.threshold_to
    state.description = payload.description.strip()
    db.commit()
    db.refresh(state)
    return state


@router.delete("/users/me/states/{state_id}", response_model=StatusResponse)
def delete_my_state(
    state_id: int,
    user: User = Depends(get_current_user),
    db: Session = Depends(get_db),
) -> StatusResponse:
    state = db.get(State, state_id)
    if state is None or state.user_id != user.id:
        raise HTTPException(status_code=404, detail="Состояние не найдено")

    db.delete(state)
    db.commit()
    return StatusResponse(status="deleted")


@router.post("/friends/add", response_model=StatusResponse)
def add_friend(
    payload: FriendAddRequest,
    user: User = Depends(get_current_user),
    db: Session = Depends(get_db),
) -> StatusResponse:
    username = payload.username.strip()
    friend = db.execute(select(User).where(User.username == username)).scalar_one_or_none()
    if friend is None:
        raise HTTPException(status_code=404, detail="Пользователь не найден")
    if friend.id == user.id:
        raise HTTPException(status_code=400, detail="Нельзя добавить себя в друзья")

    if are_friends(db, user.id, friend.id):
        return StatusResponse(status="already_friends")

    db.execute(friends_table.insert().values(user_id=user.id, friend_id=friend.id))
    db.execute(friends_table.insert().values(user_id=friend.id, friend_id=user.id))
    db.commit()
    return StatusResponse(status="ok")


def _find_state_description(db: Session, user_id: int, level: int) -> str | None:
    states = db.execute(
        select(State).where(State.user_id == user_id)
    ).scalars().all()
    best_description = None
    best_range_size = None
    for state in states:
        threshold_to = state.threshold_to if state.threshold_to is not None else state.threshold
        if state.threshold > level or threshold_to < level:
            continue
        range_size = threshold_to - state.threshold
        if best_range_size is None or range_size < best_range_size:
            best_range_size = range_size
            best_description = state.description
    return best_description


@router.get("/friends/battery", response_model=list[FriendBatteryResponse])
def get_friends_battery(
    user: User = Depends(get_current_user), db: Session = Depends(get_db)
) -> list[FriendBatteryResponse]:
    friend_ids = db.execute(
        select(friends_table.c.friend_id).where(friends_table.c.user_id == user.id)
    ).scalars()

    result: list[FriendBatteryResponse] = []
    for friend_id in friend_ids:
        friend = db.get(User, friend_id)
        if friend is None:
            continue
        battery = db.get(Battery, friend_id)
        if battery is None:
            battery = get_or_create_battery(db, friend_id)
        result.append(
            FriendBatteryResponse(
                username=friend.username,
                level=battery.level,
                updated_at=battery.updated_at,
                stale=_is_stale(battery.updated_at),
                state_description=_find_state_description(db, friend_id, battery.level),
            )
        )

    result.sort(key=lambda item: item.username.lower())
    return result