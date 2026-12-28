// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "pools.h"

#include <QDialog>

class QCheckBox;
class QComboBox;
class QLineEdit;
class QSpinBox;
class QTableWidget;

namespace Fooyin::RandomPools {
class ConfigDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ConfigDialog(std::vector<PoolSet> sets, QWidget* parent = nullptr);
    [[nodiscard]] std::vector<PoolSet> sets() const;

    void accept() override;

private:
    void load(int index);
    void store();
    void addRow(const Pool& pool);

    std::vector<PoolSet> m_sets;
    int m_current{-1};

    QComboBox* m_selector;
    QLineEdit* m_playlist;
    QCheckBox* m_auto;
    QSpinBox* m_threshold;
    QSpinBox* m_poolsPerFill;
    QSpinBox* m_noRepeat;
    QTableWidget* m_table;
};
} // namespace Fooyin::RandomPools
