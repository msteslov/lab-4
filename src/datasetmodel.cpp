#include "datasetmodel.h"

#include "datacommon.h"

#include <algorithm>

DatasetModel::DatasetModel(QObject *parent) : QAbstractTableModel(parent) {
}

int DatasetModel::rowCount(const QModelIndex &parent) const {
    return parent.isValid() ? 0 : m_rows.size();
}

int DatasetModel::columnCount(const QModelIndex &parent) const {
    return parent.isValid() ? 0 : m_columns.size();
}

QVariant DatasetModel::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || role != Qt::DisplayRole) {
        return {};
    }
    return valueForIndex(index);
}

QVariant DatasetModel::headerData(int section, Qt::Orientation orientation, int role) const {
    if (role != Qt::DisplayRole) {
        return {};
    }

    if (orientation == Qt::Horizontal && section >= 0 && section < m_columns.size()) {
        return m_columns.at(section);
    }
    if (orientation == Qt::Vertical) {
        return section + 1;
    }
    return {};
}

Qt::ItemFlags DatasetModel::flags(const QModelIndex &index) const {
    if (!index.isValid()) {
        return Qt::NoItemFlags;
    }
    return Qt::ItemIsEnabled | Qt::ItemIsSelectable;
}

void DatasetModel::sort(int column, Qt::SortOrder order) {
    if (column < 0 || column >= m_columns.size()) {
        return;
    }
    beginResetModel();
    const QString columnName = m_columns.at(column);
    std::sort(m_rows.begin(), m_rows.end(), [&](const QVariantMap &left, const QVariantMap &right) {
        const QString leftValue = DataCommon::variantToString(left.value(columnName));
        const QString rightValue = DataCommon::variantToString(right.value(columnName));
        if (order == Qt::AscendingOrder) {
            return leftValue.localeAwareCompare(rightValue) < 0;
        }
        return leftValue.localeAwareCompare(rightValue) > 0;
    });
    endResetModel();
}

void DatasetModel::setDataset(const QStringList &columns, const QVector<QVariantMap> &rows) {
    beginResetModel();
    m_columns = columns;
    m_rows = rows;
    endResetModel();
}

QString DatasetModel::valueForIndex(const QModelIndex &index) const {
    if (!index.isValid()) {
        return {};
    }
    const QVariantMap row = m_rows.value(index.row());
    const QString columnName = m_columns.value(index.column());
    return DataCommon::variantToString(row.value(columnName));
}
