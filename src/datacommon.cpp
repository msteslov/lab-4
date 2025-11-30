#include "datacommon.h"

#include <QJsonDocument>
#include <QStringList>

namespace {
QString joinList(const QVariantList &list) {
    QStringList pieces;
    pieces.reserve(list.size());
    for (const QVariant &value : list) {
        if (value.type() == QVariant::Map || value.type() == QVariant::List) {
            pieces << QString::fromUtf8(QJsonDocument::fromVariant(value).toJson(QJsonDocument::Compact));
        } else {
            pieces << value.toString();
        }
    }
    return pieces.join(", ");
}
}

QString DataCommon::variantToString(const QVariant &value) {
    switch (value.type()) {
    case QVariant::List:
        return joinList(value.toList());
    case QVariant::Map:
        return QString::fromUtf8(QJsonDocument::fromVariant(value).toJson(QJsonDocument::Compact));
    default:
        return value.toString();
    }
}
