#include "batterywidget.h"

#include <QMouseEvent>
#include <QPainter>
#include <QPaintEvent>
#include <QTimer>
#include <QWheelEvent>

BatteryWidget::BatteryWidget(QWidget *parent) : QWidget(parent) {
    setMinimumSize(220, 340);
}

void BatteryWidget::setLevel(int level) {
    m_level = qBound(0, level, 100);
    update();
}

QSize BatteryWidget::sizeHint() const { return QSize(240, 340); }

int BatteryWidget::levelFromPosition(const QPoint &pos) const {
    const int innerTop = 30;
    const int innerBottom = height() - 15;
    const int usable = qMax(1, innerBottom - innerTop);
    const int filled = innerBottom - pos.y();
    return qBound(0, static_cast<int>(qRound(filled * 100.0 / usable)), 100);
}

void BatteryWidget::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        m_dragging = true;
        const int newLevel = levelFromPosition(event->pos());
        if (newLevel != m_level) {
            m_level = newLevel;
            update();
            emit levelChanged(m_level);
        }
    }
}

void BatteryWidget::mouseReleaseEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton)
        m_dragging = false;
}

void BatteryWidget::mouseMoveEvent(QMouseEvent *event) {
    if (!m_dragging)
        return;
    const int newLevel = levelFromPosition(event->pos());
    if (newLevel != m_level) {
        m_level = newLevel;
        update();
        emit levelChanged(m_level);
    }
}

void BatteryWidget::wheelEvent(QWheelEvent *event) {
    const int delta = event->angleDelta().y() > 0 ? 5 : -5;
    const int newLevel = qBound(0, m_level + delta, 100);
    if (newLevel != m_level) {
        m_level = newLevel;
        update();
        emit levelChanged(m_level);
    }
    event->accept();
}

void BatteryWidget::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QRectF body(10, 24, width() - 20, height() - 34);
    const int capWidth = 50;
    const int capHeight = 14;
    const QRectF cap(body.x() + (body.width() - capWidth) / 2.0, body.y() - capHeight,
                     capWidth, capHeight);

    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(60, 60, 70));
    painter.drawRect(cap);

    QPen outlinePen(QColor(60, 60, 70), 3);
    painter.setPen(outlinePen);
    painter.setBrush(QColor(245, 245, 248));
    painter.drawRoundedRect(body, 10, 10);

    const QRectF inner = body.adjusted(7, 7, -7, -7);
    const double fillHeight = inner.height() * (m_level / 100.0);
    const QRectF fillRect(inner.left(), inner.bottom() - fillHeight, inner.width(), fillHeight);

    QLinearGradient gradient(fillRect.topLeft(), fillRect.bottomLeft());
    if (m_level > 50) {
        gradient.setColorAt(0.0, QColor(80, 200, 120));
        gradient.setColorAt(1.0, QColor(40, 160, 90));
    } else if (m_level > 20) {
        gradient.setColorAt(0.0, QColor(250, 200, 80));
        gradient.setColorAt(1.0, QColor(230, 160, 40));
    } else {
        gradient.setColorAt(0.0, QColor(240, 100, 100));
        gradient.setColorAt(1.0, QColor(200, 50, 50));
    }

    painter.setPen(Qt::NoPen);
    painter.setBrush(gradient);
    if (fillHeight > 0)
        painter.drawRoundedRect(fillRect, 6, 6);

    painter.setPen(QColor(30, 30, 40));
    QFont font = painter.font();
    font.setPointSize(28);
    font.setBold(true);
    painter.setFont(font);
    painter.drawText(body, Qt::AlignCenter, QStringLiteral("%1%").arg(m_level));
}