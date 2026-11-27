#pragma once

#include <QDialog>

class QLabel;
class QLineEdit;
class QPushButton;
class QSpinBox;
class QWidget;

class AddStateDialog : public QDialog {
    Q_OBJECT

public:
    explicit AddStateDialog(QWidget *parent = nullptr);

    int threshold() const;
    int thresholdTo() const;
    QString description() const;
    void setValues(int threshold, int thresholdTo, const QString &description);

private slots:
    void setModeValue();
    void setModeRange();
    void validate();

private:
    QPushButton *m_valueButton;
    QPushButton *m_rangeButton;
    QWidget *m_valueWidget;
    QWidget *m_rangeWidget;
    QSpinBox *m_threshold;
    QSpinBox *m_thresholdFrom;
    QSpinBox *m_thresholdTo;
    QLineEdit *m_description;
    QLabel *m_status;
};