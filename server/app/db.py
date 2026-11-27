"""Модели SQLAlchemy и работа с БД."""

from __future__ import annotations

from datetime import datetime, timezone

from sqlalchemy import (
    CheckConstraint,
    Column,
    DateTime,
    ForeignKey,
    Integer,
    String,
    Table,
    UniqueConstraint,
    create_engine,
    select,
)
from sqlalchemy.orm import DeclarativeBase, Mapped, Session, mapped_column, sessionmaker

from .config import DB_PATH


class Base(DeclarativeBase):
    pass


friends_table = Table(
    "friends",
    Base.metadata,
    Column("user_id", ForeignKey("users.id"), primary_key=True),
    Column("friend_id", ForeignKey("users.id"), primary_key=True),
)


class User(Base):
    __tablename__ = "users"

    id: Mapped[int] = mapped_column(Integer, primary_key=True)
    username: Mapped[str] = mapped_column(String(64), unique=True, nullable=False, index=True)
    password_hash: Mapped[str] = mapped_column(String(255), nullable=False)


class Battery(Base):
    __tablename__ = "battery"
    __table_args__ = (CheckConstraint("level >= 0 AND level <= 100", name="ck_battery_level"),)

    user_id: Mapped[int] = mapped_column(
        ForeignKey("users.id"), primary_key=True, unique=True
    )
    level: Mapped[int] = mapped_column(Integer, nullable=False, default=0)
    updated_at: Mapped[datetime] = mapped_column(
        DateTime(timezone=True), default=lambda: datetime.now(timezone.utc), nullable=False
    )


class State(Base):
    __tablename__ = "states"

    id: Mapped[int] = mapped_column(Integer, primary_key=True)
    user_id: Mapped[int] = mapped_column(ForeignKey("users.id"), nullable=False, index=True)
    threshold: Mapped[int] = mapped_column(Integer, nullable=False)
    threshold_to: Mapped[int | None] = mapped_column(Integer, nullable=True)
    description: Mapped[str] = mapped_column(String(500), nullable=False)


engine = create_engine(f"sqlite:///{DB_PATH}", connect_args={"check_same_thread": False})
SessionLocal = sessionmaker(bind=engine, expire_on_commit=False)


def init_db() -> None:
    Base.metadata.create_all(engine)


def get_session() -> Session:
    return SessionLocal()


def get_or_create_battery(session: Session, user_id: int) -> Battery:
    battery = session.get(Battery, user_id)
    if battery is None:
        battery = Battery(user_id=user_id, level=0)
        session.add(battery)
        session.commit()
        session.refresh(battery)
    return battery


def are_friends(session: Session, user_id: int, friend_id: int) -> bool:
    row = session.execute(
        select(friends_table).where(
            friends_table.c.user_id == user_id,
            friends_table.c.friend_id == friend_id,
        )
    ).first()
    return row is not None