#pragma once

#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QMainWindow>
#include <QMap>
#include <QPair>
#include <QPointer>
#include <QStringList>
#include <QVariantMap>
#include <QVector>

#include "datasetmodel.h"

QT_BEGIN_NAMESPACE
class QLineEdit;
class QPushButton;
class QSpinBox;
class QComboBox;
class QTextEdit;
class QTableView;
class QGroupBox;
class QLabel;
class QNetworkAccessManager;
class QNetworkReply;
QT_END_NAMESPACE

namespace QtCharts {
class QChartView;
}

namespace DataCommon {
QString variantToString(const QVariant &value);
}

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void loadData();
    void handleNetworkFinished();
    void computeStats();
    void computeGrouping();
    void saveCsv();
    void cancelLoading();
    void saveChartImage();
    void applySorting();

private:
    void setupUi();
    QGroupBox *createSourceBox(QWidget *parent);
    QWidget *createToolsPanel(QWidget *parent);
    QGroupBox *createStatsBox(QWidget *parent);
    QGroupBox *createGroupingBox(QWidget *parent);
    QGroupBox *createSortingBox(QWidget *parent);
    void connectSignals();
    void initializeShortcuts();
    void updateTable(const QVector<QVariantMap> &rows);
    void updateColumnSelectors();
    QVector<QVariantMap> parseRows(const QJsonArray &array) const;
    QVariantMap normalizeRow(const QJsonObject &object) const;
    void setBusy(bool busy);
    void updateChart(const QList<QPair<QString, double>> &entries, double remainderValue = 0.0, bool integerValues = false);
    void appendLog(const QString &text);
    void showNetworkError(QNetworkReply *reply);
    void setDisplayedRows(const QVector<QVariantMap> &rows);
    void updateStatusCounters(int displayedCount) const;
    void handleStatisticsResult(const QString &column, const QVector<double> &numbers);
    void refreshGroupingValueState();

    QVector<QVariantMap> m_originalRows;
    QStringList m_columnOrder;

    QLineEdit *datasetIdEdit = nullptr;
    QLineEdit *apiKeyEdit = nullptr;
    QSpinBox *limitSpin = nullptr;
    QSpinBox *offsetSpin = nullptr;
    QPushButton *loadButton = nullptr;
    QComboBox *statsColumnCombo = nullptr;
    QPushButton *statsButton = nullptr;
    QComboBox *groupColumnCombo = nullptr;
    QComboBox *groupValueCombo = nullptr;
    QComboBox *groupModeCombo = nullptr;
    QPushButton *groupButton = nullptr;
    QPushButton *cancelButton = nullptr;
    QPushButton *saveChartButton = nullptr;
    QSpinBox *groupTopSpin = nullptr;
    QComboBox *sortColumnCombo = nullptr;
    QComboBox *sortOrderCombo = nullptr;
    QSpinBox *topCountSpin = nullptr;
    QPushButton *sortButton = nullptr;
    QTextEdit *analyticsOutput = nullptr;
    QTableView *tableView = nullptr;
    DatasetModel *datasetModel = nullptr;
    QLabel *statusLabel = nullptr;
    QtCharts::QChartView *chartView = nullptr;

    QNetworkAccessManager *networkManager = nullptr;
    QPointer<QNetworkReply> activeReply;
};
