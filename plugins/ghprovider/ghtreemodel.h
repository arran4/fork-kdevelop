/*
    SPDX-FileCopyrightText: 2024 Author <author@example.com>

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#ifndef GH_TREEMODEL_H
#define GH_TREEMODEL_H

#include <QStandardItemModel>
#include <QUrl>

namespace gh
{

enum class ItemType {
    Issue,
    PullRequest
};

struct ItemData {
    QString title;
    int number;
    QString state;
    QUrl url;
    QString creator;
    QString assignee;
    ItemType type;
};

class TreeItem : public QStandardItem
{
public:
    explicit TreeItem(const ItemData &data);

    QVariant data(int role = Qt::UserRole + 1) const override;
    ItemData itemData() const { return m_data; }

private:
    ItemData m_data;
};

class TreeModel : public QStandardItemModel
{
    Q_OBJECT

public:
    explicit TreeModel(QObject *parent = nullptr);

    void populate(const QByteArray &jsonData, ItemType type);
    void setFilter(const QString &filter);

private:
    QString m_filter;
    QList<ItemData> m_allItems;
    void applyFilter();
};

} // End of namespace gh

#endif // GH_TREEMODEL_H
