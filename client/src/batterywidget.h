#pragma once

#include <QWidget>

class QTimer;

class BatteryWidget : public QWidget {
    Q_OBJECT

public:
    explicit BatteryWidget(QWidget *parent = nullptr);

    void setLevel(int level);
    int level() const { return m_level; }

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

signals:
    void levelChanged(int level);

private:
    int levelFromPosition(const QPoint &pos) const;

    int m_level = 0;
    bool m_dragging = false;
};