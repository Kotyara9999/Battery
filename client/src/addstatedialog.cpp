#include "addstatedialog.h"
//test
#include <QButtonGroup>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>
#include <QWidget>

AddStateDialog::AddStateDialog(QWidget *parent) : QDialog(parent) {
    setWindowTitle(tr("Новое состояние"));
    setModal(true);
    setMinimumWidth(400);

    m_valueButton = new QPushButton(tr("Значение"), this);
    m_rangeButton = new QPushButton(tr("Диапазон"), this);
    m_valueButton->setCheckable(true);
    m_rangeButton->setCheckable(true);
    m_valueButton->setChecked(true);

    auto *modeGroup = new QButtonGroup(this);
    modeGroup->addButton(m_valueButton);
    modeGroup->addButton(m_rangeButton);
    modeGroup->setExclusive(true);

    auto *modeLayout = new QHBoxLayout;
    modeLayout->addWidget(m_valueButton);
    modeLayout->addWidget(m_rangeButton);

    m_threshold = new QSpinBox(this);
    m_threshold->setRange(0, 100);
    m_threshold->setSuffix(tr(" %"));
    m_threshold->setValue(50);

    auto *valueForm = new QFormLayout;
    valueForm->addRow(tr("Порог заряда"), m_threshold);
    m_valueWidget = new QWidget(this);
    m_valueWidget->setLayout(valueForm);

    m_thresholdFrom = new QSpinBox(this);
    m_thresholdFrom->setRange(0, 100);
    m_thresholdFrom->setSuffix(tr(" %"));
    m_thresholdFrom->setValue(0);

    m_thresholdTo = new QSpinBox(this);
    m_thresholdTo->setRange(0, 100);
    m_thresholdTo->setSuffix(tr(" %"));
    m_thresholdTo->setValue(100);

    auto *rangeForm = new QFormLayout;
    rangeForm->addRow(tr("От"), m_thresholdFrom);
    rangeForm->addRow(tr("До"), m_thresholdTo);
    m_rangeWidget = new QWidget(this);
    m_rangeWidget->setLayout(rangeForm);
    m_rangeWidget->setVisible(false);

    m_description = new QLineEdit(this);
    m_description->setPlaceholderText(tr("Например: хочется тишины и чая"));

    m_status = new QLabel(this);
    m_status->setStyleSheet(QStringLiteral("color: #b00020;"));

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    buttons->button(QDialogButtonBox::Ok)->setText(tr("Добавить"));

    auto *layout = new QVBoxLayout(this);
    layout->addLayout(modeLayout);
    layout->addWidget(m_valueWidget);
    layout->addWidget(m_rangeWidget);

    auto *descForm = new QFormLayout;
    descForm->addRow(tr("Описание"), m_description);
    layout->addLayout(descForm);

    layout->addWidget(m_status);
    layout->addWidget(buttons);

    connect(m_valueButton, &QPushButton::clicked, this, &AddStateDialog::setModeValue);
    connect(m_rangeButton, &QPushButton::clicked, this, &AddStateDialog::setModeRange);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(m_description, &QLineEdit::textChanged, this, &AddStateDialog::validate);
    connect(m_thresholdFrom, QOverload<int>::of(&QSpinBox::valueChanged), this, &AddStateDialog::validate);
    connect(m_thresholdTo, QOverload<int>::of(&QSpinBox::valueChanged), this, &AddStateDialog::validate);
    validate();
}

int AddStateDialog::threshold() const {
    return m_valueButton->isChecked() ? m_threshold->value() : m_thresholdFrom->value();
}

int AddStateDialog::thresholdTo() const {
    return m_rangeButton->isChecked() ? m_thresholdTo->value() : -1;
}

QString AddStateDialog::description() const { return m_description->text().trimmed(); }

void AddStateDialog::setModeValue() {
    m_valueWidget->setVisible(true);
    m_rangeWidget->setVisible(false);
}

void AddStateDialog::setModeRange() {
    m_valueWidget->setVisible(false);
    m_rangeWidget->setVisible(true);
}

void AddStateDialog::setValues(int threshold, int thresholdTo, const QString &description) {
    m_description->setText(description);
    if (thresholdTo >= 0) {
        m_rangeButton->setChecked(true);
        m_valueButton->setChecked(false);
        m_valueWidget->hide();
        m_rangeWidget->show();
        m_thresholdFrom->setValue(threshold);
        m_thresholdTo->setValue(thresholdTo);
    } else {
        m_valueButton->setChecked(true);
        m_rangeButton->setChecked(false);
        m_rangeWidget->hide();
        m_valueWidget->show();
        m_threshold->setValue(threshold);
    }
    validate();
}

void AddStateDialog::validate() {
    QString error;
    if (m_description->text().trimmed().isEmpty())
        error = tr("Описание не может быть пустым");
    else if (m_rangeButton->isChecked() && m_thresholdTo->value() < m_thresholdFrom->value())
        error = tr("Верхняя граница должна быть >= нижней");

    m_status->setText(error);
    m_status->setVisible(!error.isEmpty());
}