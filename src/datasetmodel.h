#pragma once

#include <QAbstractTableModel>
#include <QVariantMap>
#include <QStringList>
#include <QVector>

class DatasetModel : public QAbstractTableModel {
    Q_OBJECT

public:
    explicit DatasetModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;
    Qt::ItemFlags flags(const QModelIndex &index) const override;
    void sort(int column, Qt::SortOrder order = Qt::AscendingOrder) override;

    void setDataset(const QStringList &columns, const QVector<QVariantMap> &rows);
    const QVector<QVariantMap> &rows() const { return m_rows; }
    QStringList columns() const { return m_columns; }

private:
    QString valueForIndex(const QModelIndex &index) const;
    QStringList m_columns;
    QVector<QVariantMap> m_rows;
};
