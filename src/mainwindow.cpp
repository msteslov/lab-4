#include "mainwindow.h"

#include "datacommon.h"

#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QPieSeries>
#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QGridLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLabel>
#include <QLineEdit>
#include <QMap>
#include <QMessageBox>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPushButton>
#include <QKeySequence>
#include <QSet>
#include <QSpinBox>
#include <QSplitter>
#include <QStatusBar>
#include <QTableView>
#include <QTextEdit>
#include <QTextStream>
#include <QUrl>
#include <QUrlQuery>
#include <QVBoxLayout>

#include <algorithm>
#include <numeric>

using namespace QtCharts;

namespace {
QString trimmedText(const QLineEdit *edit) {
    return edit ? edit->text().trimmed() : QString();
}
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), datasetModel(new DatasetModel(this)), networkManager(new QNetworkAccessManager(this)) {
    setupUi();
    tableView->setModel(datasetModel);
    connectSignals();
    initializeShortcuts();

    statusLabel->setText(tr("Загрузите набор данных"));
}

void MainWindow::setupUi() {
    setWindowTitle(tr("Аналитика городских данных"));
    resize(1280, 720);

    auto *central = new QWidget(this);
    auto *mainLayout = new QVBoxLayout(central);

    mainLayout->addWidget(createSourceBox(central));

    auto *splitter = new QSplitter(Qt::Horizontal, central);

    tableView = new QTableView(splitter);
    tableView->setAlternatingRowColors(true);
    tableView->setSortingEnabled(true);
    tableView->horizontalHeader()->setStretchLastSection(true);

    splitter->addWidget(tableView);
    splitter->addWidget(createToolsPanel(splitter));
    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 2);

    mainLayout->addWidget(splitter, 1);

    setCentralWidget(central);

    statusLabel = new QLabel(this);
    statusBar()->addPermanentWidget(statusLabel);
}

QGroupBox *MainWindow::createSourceBox(QWidget *parent) {
    auto *box = new QGroupBox(tr("Источник данных"), parent);
    auto *layout = new QGridLayout(box);

    datasetIdEdit = new QLineEdit(box);
    datasetIdEdit->setPlaceholderText(tr("Например: 1881"));
    datasetIdEdit->setText(QStringLiteral("62101"));

    apiKeyEdit = new QLineEdit(box);
    apiKeyEdit->setPlaceholderText(tr("API token с data.mos.ru"));
    apiKeyEdit->setEchoMode(QLineEdit::Password);

    limitSpin = new QSpinBox(box);
    limitSpin->setRange(1, 1000);
    limitSpin->setValue(200);

    offsetSpin = new QSpinBox(box);
    offsetSpin->setRange(0, 100000);
    offsetSpin->setValue(0);

    loadButton = new QPushButton(tr("Загрузить"), box);

    layout->addWidget(new QLabel(tr("ID набора"), box), 0, 0);
    layout->addWidget(datasetIdEdit, 0, 1);
    layout->addWidget(new QLabel(tr("API token"), box), 0, 2);
    layout->addWidget(apiKeyEdit, 0, 3);
    layout->addWidget(new QLabel(tr("Количество"), box), 1, 0);
    layout->addWidget(limitSpin, 1, 1);
    layout->addWidget(new QLabel(tr("Смещение"), box), 1, 2);
    layout->addWidget(offsetSpin, 1, 3);
    layout->addWidget(loadButton, 0, 4, 2, 1);
    layout->setColumnStretch(1, 1);
    layout->setColumnStretch(3, 1);

    return box;
}

QWidget *MainWindow::createToolsPanel(QWidget *parent) {
    auto *widget = new QWidget(parent);
    auto *layout = new QVBoxLayout(widget);

    layout->addWidget(createFilterBox(widget));
    layout->addWidget(createStatsBox(widget));
    layout->addWidget(createGroupingBox(widget));
    layout->addWidget(new QLabel(tr("Лог аналитики"), widget));

    analyticsOutput = new QTextEdit(widget);
    analyticsOutput->setReadOnly(true);
    analyticsOutput->setPlaceholderText(tr("Здесь появятся результаты расчётов"));
    layout->addWidget(analyticsOutput, 1);
    layout->addStretch();

    return widget;
}

QGroupBox *MainWindow::createFilterBox(QWidget *parent) {
    auto *box = new QGroupBox(tr("Фильтрация"), parent);
    auto *layout = new QGridLayout(box);

    filterColumnCombo = new QComboBox(box);
    filterValueEdit = new QLineEdit(box);
    filterValueEdit->setPlaceholderText(tr("Часть значения"));
    filterButton = new QPushButton(tr("Применить"), box);
    resetFilterButton = new QPushButton(tr("Сброс"), box);

    layout->addWidget(new QLabel(tr("Колонка"), box), 0, 0);
    layout->addWidget(filterColumnCombo, 0, 1, 1, 2);
    layout->addWidget(new QLabel(tr("Искать"), box), 1, 0);
    layout->addWidget(filterValueEdit, 1, 1, 1, 2);
    layout->addWidget(filterButton, 2, 1);
    layout->addWidget(resetFilterButton, 2, 2);

    return box;
}

QGroupBox *MainWindow::createStatsBox(QWidget *parent) {
    auto *box = new QGroupBox(tr("Числовая аналитика"), parent);
    auto *layout = new QGridLayout(box);

    statsColumnCombo = new QComboBox(box);
    statsButton = new QPushButton(tr("Рассчитать"), box);

    layout->addWidget(new QLabel(tr("Колонка"), box), 0, 0);
    layout->addWidget(statsColumnCombo, 0, 1);
    layout->addWidget(statsButton, 1, 1);

    return box;
}

QGroupBox *MainWindow::createGroupingBox(QWidget *parent) {
    auto *box = new QGroupBox(tr("Группировка"), parent);
    auto *layout = new QGridLayout(box);

    groupColumnCombo = new QComboBox(box);
    groupButton = new QPushButton(tr("Построить"), box);
    chartView = new QChartView(new QChart(), box);
    chartView->setVisible(false);
    chartView->setRenderHint(QPainter::Antialiasing);
    chartView->setMinimumHeight(240);

    layout->addWidget(new QLabel(tr("Колонка"), box), 0, 0);
    layout->addWidget(groupColumnCombo, 0, 1);
    layout->addWidget(groupButton, 1, 1);
    layout->addWidget(chartView, 2, 0, 1, 2);

    return box;
}

void MainWindow::connectSignals() {
    connect(loadButton, &QPushButton::clicked, this, &MainWindow::loadData);
    connect(filterButton, &QPushButton::clicked, this, &MainWindow::applyFilter);
    connect(resetFilterButton, &QPushButton::clicked, this, &MainWindow::resetFilter);
    connect(statsButton, &QPushButton::clicked, this, &MainWindow::computeStats);
    connect(groupButton, &QPushButton::clicked, this, &MainWindow::computeGrouping);
}

void MainWindow::initializeShortcuts() {
    auto *saveAction = new QAction(tr("Экспорт в CSV"), this);
    saveAction->setShortcut(QKeySequence::Save);
    connect(saveAction, &QAction::triggered, this, &MainWindow::saveCsv);
    addAction(saveAction);
}

void MainWindow::loadData() {
    const QString datasetId = trimmedText(datasetIdEdit);
    if (datasetId.isEmpty()) {
        QMessageBox::warning(this, tr("Неверные параметры"), tr("Укажите идентификатор набора."));
        return;
    }

    if (activeReply) {
        activeReply->abort();
    }

    chartView->setVisible(false);

    QUrl url(QStringLiteral("https://apidata.mos.ru/v1/datasets/%1/rows").arg(datasetId));
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("$top"), QString::number(limitSpin->value()));
    query.addQueryItem(QStringLiteral("$skip"), QString::number(offsetSpin->value()));
    const QString token = trimmedText(apiKeyEdit);
    if (!token.isEmpty()) {
        query.addQueryItem(QStringLiteral("api_key"), token);
    }
    url.setQuery(query);

    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("QtAnalyticsClient/1.0"));
    request.setAttribute(QNetworkRequest::FollowRedirectsAttribute, true);

    activeReply = networkManager->get(request);
    connect(activeReply, &QNetworkReply::finished, this, &MainWindow::handleNetworkFinished);

    appendLog(tr("\n→ Запрошен набор %1").arg(datasetId));
    statusBar()->showMessage(tr("Загрузка данных..."));
    setBusy(true);
}

void MainWindow::handleNetworkFinished() {
    auto *reply = qobject_cast<QNetworkReply *>(sender());
    if (!reply) {
        return;
    }
    reply->deleteLater();

    if (reply != activeReply) {
        return;
    }
    activeReply = nullptr;
    setBusy(false);

    if (reply->error() != QNetworkReply::NoError) {
        showNetworkError(reply);
        return;
    }

    const QByteArray payload = reply->readAll();
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(payload, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isArray()) {
        QMessageBox::critical(this, tr("Ошибка формата"),
                              tr("Ответ сервера невозможно прочитать: %1").arg(parseError.errorString()));
        return;
    }

    const QVector<QVariantMap> rows = parseRows(doc.array());
    m_originalRows = rows;

    m_columnOrder = extractColumns(rows);

    updateColumnSelectors();
    updateTable(rows);

    appendLog(tr("Получено %1 строк").arg(rows.size()));
    statusBar()->showMessage(tr("Данные обновлены"), 4000);
}

QVector<QVariantMap> MainWindow::parseRows(const QJsonArray &array) const {
    QVector<QVariantMap> rows;
    rows.reserve(array.size());
    for (const QJsonValue &value : array) {
        if (value.isObject()) {
            rows.push_back(normalizeRow(value.toObject()));
        }
    }
    return rows;
}

QStringList MainWindow::extractColumns(const QVector<QVariantMap> &rows) const {
    QSet<QString> columnSet;
    for (const QVariantMap &row : rows) {
        for (auto it = row.constBegin(); it != row.constEnd(); ++it) {
            columnSet.insert(it.key());
        }
    }
    QStringList result = columnSet.values();
    std::sort(result.begin(), result.end(), [](const QString &left, const QString &right) {
        return left.localeAwareCompare(right) < 0;
    });
    return result;
}

void MainWindow::updateColumnSelectors() {
    const bool hasColumns = !m_columnOrder.isEmpty();
    const auto populateCombo = [&](QComboBox *combo) {
        combo->clear();
        if (hasColumns) {
            combo->addItems(m_columnOrder);
        }
        combo->setEnabled(hasColumns);
    };

    populateCombo(filterColumnCombo);
    populateCombo(statsColumnCombo);
    populateCombo(groupColumnCombo);

    filterValueEdit->setEnabled(hasColumns);
    filterButton->setEnabled(hasColumns);
    resetFilterButton->setEnabled(hasColumns);
    statsButton->setEnabled(hasColumns);
    groupButton->setEnabled(hasColumns);
}

void MainWindow::updateTable(const QVector<QVariantMap> &rows) {
    setDisplayedRows(rows);
    tableView->resizeColumnsToContents();
}

void MainWindow::setDisplayedRows(const QVector<QVariantMap> &rows) {
    datasetModel->setDataset(m_columnOrder, rows);
    updateStatusCounters(rows.size());
}

void MainWindow::updateStatusCounters(int displayedCount) const {
    statusLabel->setText(tr("Строк: %1 из %2").arg(displayedCount).arg(m_originalRows.size()));
}

void MainWindow::applyFilter() {
    if (m_originalRows.isEmpty()) {
        return;
    }

    const QString needle = filterValueEdit->text().trimmed();
    if (needle.isEmpty()) {
        setDisplayedRows(m_originalRows);
        return;
    }

    const QString column = filterColumnCombo->currentText();
    QVector<QVariantMap> filtered;
    filtered.reserve(m_originalRows.size());
    for (const QVariantMap &row : m_originalRows) {
        if (DataCommon::variantToString(row.value(column)).contains(needle, Qt::CaseInsensitive)) {
            filtered.push_back(row);
        }
    }

    setDisplayedRows(filtered);
    appendLog(tr("Фильтр по '%1' оставил %2 строк").arg(needle, QString::number(filtered.size())));
}

void MainWindow::resetFilter() {
    filterValueEdit->clear();
    setDisplayedRows(m_originalRows);
}

void MainWindow::computeStats() {
    const QVector<QVariantMap> rows = datasetModel->rows();
    if (rows.isEmpty()) {
        return;
    }

    const QString column = statsColumnCombo->currentText();
    QVector<double> numbers;
    numbers.reserve(rows.size());

    for (const QVariantMap &row : rows) {
        bool ok = false;
        const double number = row.value(column).toString().replace(',', '.').toDouble(&ok);
        if (ok) {
            numbers.push_back(number);
        }
    }

    handleStatisticsResult(column, numbers);
}

void MainWindow::handleStatisticsResult(const QString &column, const QVector<double> &numbers) {
    if (numbers.isEmpty()) {
        appendLog(tr("Колонка '%1' не содержит чисел").arg(column));
        return;
    }

    const auto minmax = std::minmax_element(numbers.begin(), numbers.end());
    const double minValue = *minmax.first;
    const double maxValue = *minmax.second;
    const double sum = std::accumulate(numbers.begin(), numbers.end(), 0.0);
    const double avg = sum / numbers.size();

    appendLog(tr("%1:\n  min=%2\n  max=%3\n  avg=%4\n  count=%5")
                   .arg(column)
                   .arg(minValue, 0, 'f', 2)
                   .arg(maxValue, 0, 'f', 2)
                   .arg(avg, 0, 'f', 2)
                   .arg(numbers.size()));
}

QList<MainWindow::DistributionEntry> MainWindow::buildDistribution(const QVector<QVariantMap> &rows,
                                                                                  const QString &column,
                                                                                  int &totalCount) const {
    QMap<QString, int> distribution;
    for (const QVariantMap &row : rows) {
        QString key = DataCommon::variantToString(row.value(column)).trimmed();
        if (key.isEmpty()) {
            key = tr("(пусто)");
        }
        distribution[key] += 1;
    }

    QList<DistributionEntry> entries;
    entries.reserve(distribution.size());
    totalCount = 0;
    for (auto it = distribution.constBegin(); it != distribution.constEnd(); ++it) {
        entries.append(qMakePair(it.key(), it.value()));
        totalCount += it.value();
    }

    std::sort(entries.begin(), entries.end(), [](const DistributionEntry &a, const DistributionEntry &b) {
        return a.second > b.second;
    });

    return entries;
}

void MainWindow::computeGrouping() {
    const QVector<QVariantMap> rows = datasetModel->rows();
    if (rows.isEmpty()) {
        return;
    }

    const QString column = groupColumnCombo->currentText();
    int total = 0;
    const QList<DistributionEntry> entries = buildDistribution(rows, column, total);
    if (entries.isEmpty()) {
        chartView->setVisible(false);
        appendLog(tr("Не удалось построить распределение для '%1'").arg(column));
        return;
    }

    QStringList lines;
    lines.reserve(entries.size());
    for (const auto &entry : entries) {
        const double percent = total ? (entry.second * 100.0 / total) : 0.0;
        lines << tr("%1 — %2 шт. (%3%)").arg(entry.first).arg(entry.second).arg(QString::number(percent, 'f', 1));
    }

    appendLog(tr("Распределение по '%1':\n%2").arg(column, lines.join("\n")));
    updateChart(entries, column);
}

void MainWindow::updateChart(const QList<DistributionEntry> &entries, const QString &columnLabel) {
    QChart *chart = chartView->chart();
    chart->removeAllSeries();

    if (entries.isEmpty()) {
        chartView->setVisible(false);
        return;
    }

    auto *series = new QPieSeries(chart);
    constexpr int maxSlices = 5;
    int other = 0;
    for (int i = 0; i < entries.size(); ++i) {
        const auto &entry = entries.at(i);
        if (i < maxSlices) {
            series->append(QStringLiteral("%1 (%2)").arg(entry.first, QString::number(entry.second)), entry.second);
        } else {
            other += entry.second;
        }
    }
    if (other > 0) {
        series->append(tr("Другие"), other);
    }

    chart->addSeries(series);
    chart->setTitle(tr("Распределение: %1").arg(columnLabel));
    chart->legend()->setVisible(true);
    chart->legend()->setAlignment(Qt::AlignBottom);
    chartView->setVisible(true);
}


QVariantMap MainWindow::normalizeRow(const QJsonObject &object) const {
    QVariantMap result;
    for (auto it = object.begin(); it != object.end(); ++it) {
        if (it.key() == QStringLiteral("Cells") && it->isObject()) {
            const QJsonObject cells = it->toObject();
            for (auto cellIt = cells.begin(); cellIt != cells.end(); ++cellIt) {
                result.insert(cellIt.key(), cellIt.value().toVariant());
            }
        } else {
            result.insert(it.key(), it.value().toVariant());
        }
    }
    return result;
}

void MainWindow::setBusy(bool busy) {
    loadButton->setEnabled(!busy);
    datasetIdEdit->setEnabled(!busy);
    apiKeyEdit->setEnabled(!busy);
    limitSpin->setEnabled(!busy);
    offsetSpin->setEnabled(!busy);
    if (busy) {
        QApplication::setOverrideCursor(Qt::BusyCursor);
    } else {
        QApplication::restoreOverrideCursor();
    }
}

void MainWindow::appendLog(const QString &text) {
    if (text.trimmed().isEmpty()) {
        return;
    }
    analyticsOutput->append(text);
    analyticsOutput->ensureCursorVisible();
}

void MainWindow::showNetworkError(QNetworkReply *reply) {
    const int statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    const QString reason = reply->attribute(QNetworkRequest::HttpReasonPhraseAttribute).toString();
    const QString body = QString::fromUtf8(reply->readAll());
    const QString message = statusCode > 0 ? tr("HTTP %1 %2").arg(statusCode).arg(reason) : reply->errorString();

    statusBar()->showMessage(message, 5000);
    QMessageBox::critical(this, tr("Не удалось загрузить"), message + '\n' + body.left(200));
}

void MainWindow::saveCsv() {
    const QVector<QVariantMap> rows = datasetModel->rows();
    if (rows.isEmpty()) {
        QMessageBox::information(this, tr("Нет данных"), tr("Сначала загрузите и отобразите записи."));
        return;
    }

    const QString fileName =
        QFileDialog::getSaveFileName(this, tr("Сохранить как"), QDir::homePath() + "/dataset.csv", tr("CSV файлы (*.csv)"));
    if (fileName.isEmpty()) {
        return;
    }

    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::critical(this, tr("Ошибка"), tr("Не удалось сохранить файл."));
        return;
    }

    QTextStream stream(&file);
    stream.setCodec("UTF-8");

    const auto escape = [](const QString &text) {
        QString copy = text;
        copy.replace('"', "\"\"");
        return QStringLiteral("\"%1\"").arg(copy);
    };

    QStringList headers;
    for (const QString &header : m_columnOrder) {
        headers << escape(header);
    }
    stream << headers.join(';') << '\n';

    for (const QVariantMap &row : rows) {
        QStringList values;
        values.reserve(m_columnOrder.size());
        for (const QString &column : m_columnOrder) {
            values << escape(DataCommon::variantToString(row.value(column)));
        }
        stream << values.join(';') << '\n';
    }

    statusBar()->showMessage(tr("Файл сохранён: %1").arg(QFileInfo(file).fileName()), 5000);
}
