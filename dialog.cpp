// SPDX-License-Identifier: GPL-3.0-or-later
#include "dialog.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTableWidget>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

namespace Fooyin::RandomPools {
namespace {
enum Column
{
    Name = 0,
    Source,
    Query,
    GroupBy,
    Count,
};

QSpinBox* spinBox(QWidget* parent)
{
    auto* box = new QSpinBox(parent);
    box->setRange(0, 100000);
    return box;
}
} // namespace

ConfigDialog::ConfigDialog(std::vector<PoolSet> sets, QWidget* parent)
    : QDialog{parent}
    , m_sets{std::move(sets)}
    , m_selector{new QComboBox(this)}
    , m_playlist{new QLineEdit(this)}
    , m_auto{new QCheckBox(tr("Refill automatically"), this)}
    , m_threshold{spinBox(this)}
    , m_poolsPerFill{spinBox(this)}
    , m_noRepeat{spinBox(this)}
    , m_table{new QTableWidget(0, 5, this)}
{
    setWindowTitle(tr("Random Pools"));
    resize(950, 450);
    m_poolsPerFill->setSpecialValueText(tr("All"));

    auto* newSet    = new QPushButton(tr("New set"), this);
    auto* removeSet = new QPushButton(tr("Delete set"), this);
    auto* setRow    = new QHBoxLayout();
    setRow->addWidget(m_selector, 1);
    setRow->addWidget(newSet);
    setRow->addWidget(removeSet);

    auto* form = new QFormLayout();
    form->addRow(tr("Pool set:"), setRow);
    form->addRow(tr("Target playlist:"), m_playlist);
    form->addRow(QString{}, m_auto);
    form->addRow(tr("Refill when fewer tracks left than:"), m_threshold);
    form->addRow(tr("Random pools per refill:"), m_poolsPerFill);
    form->addRow(tr("No repeat within last N entries:"), m_noRepeat);

    m_table->setHorizontalHeaderLabels(
        {tr("Pool (tick = on)"), tr("Source playlist (empty = library)"), tr("Query"), tr("Group by"), tr("Add")});
    m_table->horizontalHeader()->setSectionResizeMode(Query, QHeaderView::Stretch);
    m_table->setColumnWidth(Name, 190);
    m_table->setColumnWidth(Source, 210);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);

    auto* addPool    = new QPushButton(tr("Add pool"), this);
    auto* removePool = new QPushButton(tr("Remove pool"), this);
    auto* buttons    = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    buttons->addButton(addPool, QDialogButtonBox::ActionRole);
    buttons->addButton(removePool, QDialogButtonBox::ActionRole);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(m_table, 1);
    layout->addWidget(buttons);

    for(const auto& set : m_sets) {
        m_selector->addItem(set.playlist);
    }

    QObject::connect(m_selector, &QComboBox::currentIndexChanged, this, [this](int index) {
        store();
        load(index);
    });
    QObject::connect(m_playlist, &QLineEdit::textEdited, this,
                     [this](const QString& text) { m_selector->setItemText(m_selector->currentIndex(), text); });
    QObject::connect(newSet, &QPushButton::clicked, this, [this] {
        PoolSet set;
        set.playlist = tr("Random Pools %1").arg(m_sets.size() + 1);
        m_sets.push_back(set);
        m_selector->addItem(set.playlist);
        m_selector->setCurrentIndex(m_selector->count() - 1);
    });
    QObject::connect(removeSet, &QPushButton::clicked, this, [this] {
        if(m_sets.size() < 2) {
            return;
        }
        const int index = m_selector->currentIndex();
        m_sets.erase(m_sets.begin() + index);
        m_current = -1;
        const QSignalBlocker blocker{m_selector};
        m_selector->removeItem(index);
        load(m_selector->currentIndex());
    });
    QObject::connect(addPool, &QPushButton::clicked, this, [this] { addRow(Pool{}); });
    QObject::connect(removePool, &QPushButton::clicked, this, [this] { m_table->removeRow(m_table->currentRow()); });
    QObject::connect(buttons, &QDialogButtonBox::accepted, this, &ConfigDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    load(m_selector->currentIndex());
}

std::vector<PoolSet> ConfigDialog::sets() const
{
    return m_sets;
}

void ConfigDialog::accept()
{
    m_table->setCurrentItem(nullptr); // commits an open cell editor
    store();
    for(const auto& set : m_sets) {
        for(const auto& pool : set.pools) {
            const QString error = queryError(pool.query);
            if(!error.isEmpty()) {
                QMessageBox::warning(this, windowTitle(),
                                     tr("Query of pool \"%1\" in \"%2\": %3").arg(pool.name, set.playlist, error));
                return;
            }
        }
    }
    QDialog::accept();
}

void ConfigDialog::load(int index)
{
    m_current = index;
    if(index < 0) {
        return;
    }
    const PoolSet& set = m_sets.at(index);
    m_playlist->setText(set.playlist);
    m_auto->setChecked(set.autoRefill);
    m_threshold->setValue(set.threshold);
    m_poolsPerFill->setValue(set.poolsPerFill);
    m_noRepeat->setValue(set.noRepeat);
    m_table->setRowCount(0);
    for(const Pool& pool : set.pools) {
        addRow(pool);
    }
}

void ConfigDialog::store()
{
    if(m_current < 0) {
        return;
    }
    PoolSet& set     = m_sets.at(m_current);
    set.playlist     = m_playlist->text().trimmed();
    set.autoRefill   = m_auto->isChecked();
    set.threshold    = m_threshold->value();
    set.poolsPerFill = m_poolsPerFill->value();
    set.noRepeat     = m_noRepeat->value();
    set.pools.clear();

    const auto text = [this](int row, int column) { return m_table->item(row, column)->text().trimmed(); };
    for(int row{0}; row < m_table->rowCount(); ++row) {
        set.pools.push_back({.name    = text(row, Name),
                             .source  = text(row, Source),
                             .query   = text(row, Query),
                             .groupBy = text(row, GroupBy),
                             .count   = text(row, Count).toInt(),
                             .enabled = m_table->item(row, Name)->checkState() == Qt::Checked});
    }
}

void ConfigDialog::addRow(const Pool& pool)
{
    const int row = m_table->rowCount();
    m_table->insertRow(row);
    const QStringList values{pool.name, pool.source, pool.query, pool.groupBy, QString::number(pool.count)};
    for(int column{0}; column < values.size(); ++column) {
        m_table->setItem(row, column, new QTableWidgetItem(values.at(column)));
    }
    m_table->item(row, Name)->setCheckState(pool.enabled ? Qt::Checked : Qt::Unchecked);
}
} // namespace Fooyin::RandomPools

#include "moc_dialog.cpp"
