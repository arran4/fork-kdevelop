/*
    SPDX-FileCopyrightText: 2024 Author <author@example.com>

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "ghtreemodel.h"

#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QIcon>

namespace gh
{

TreeItem::TreeItem(const ItemData &data)
    : QStandardItem(), m_data(data)
{
    QString prefix = (m_data.type == ItemType::Issue) ? QStringLiteral("Issue") : QStringLiteral("PR");
    setText(QStringLiteral("%1 #%2: %3").arg(prefix).arg(m_data.number).arg(m_data.title));
    setEditable(false);
}

QVariant TreeItem::data(int role) const
{
    if (role == Qt::UserRole + 1)
        return m_data.url;
    if (role == Qt::UserRole + 2)
        return QVariant::fromValue(m_data.number);
    return QStandardItem::data(role);
}

TreeModel::TreeModel(QObject *parent)
    : QStandardItemModel(parent)
{
}

void TreeModel::populate(const QByteArray &jsonData, ItemType type)
{
    QJsonParseError error;
    QJsonDocument doc = QJsonDocument::fromJson(jsonData, &error);

    if (error.error == QJsonParseError::NoError) {
        m_allItems.clear();
        const QJsonArray array = doc.array();
        for (const QJsonValue& val : array) {
            const QJsonObject obj = val.toObject();

            // Github issues API returns PRs as well, we need to filter them out if type is Issue
            if (type == ItemType::Issue && obj.contains(QLatin1String("pull_request"))) {
                continue;
            }

            ItemData data;
            data.title = obj.value(QStringLiteral("title")).toString();
            data.number = obj.value(QStringLiteral("number")).toInt();
            data.state = obj.value(QStringLiteral("state")).toString();
            data.url = QUrl(obj.value(QStringLiteral("html_url")).toString());
            data.creator = obj.value(QStringLiteral("user")).toObject().value(QStringLiteral("login")).toString();
            data.type = type;

            const QJsonArray assignees = obj.value(QStringLiteral("assignees")).toArray();
            for (const QJsonValue& assignee : assignees) {
                data.assignee = assignee.toObject().value(QStringLiteral("login")).toString();
                break; // Just taking the first assignee for simplicity
            }

            m_allItems.append(data);
        }
        applyFilter();
    }
}

void TreeModel::setFilter(const QString &filter)
{
    m_filter = filter;
    applyFilter();
}

void TreeModel::applyFilter()
{
    clear();
    for (const ItemData &data : qAsConst(m_allItems)) {
        if (!m_filter.isEmpty() && m_filter != QLatin1String("all")) {
            const QString createdPrefix = QStringLiteral("created:");
            const QString assignedPrefix = QStringLiteral("assigned:");

            if (m_filter.startsWith(createdPrefix)) {
                QString username = m_filter.mid(createdPrefix.length());
                if (data.creator != username) continue;
            } else if (m_filter.startsWith(assignedPrefix)) {
                QString username = m_filter.mid(assignedPrefix.length());
                if (data.assignee != username) continue;
            }
        }
        auto *item = new TreeItem(data);
        appendRow(item);
    }
}

} // End of namespace gh
