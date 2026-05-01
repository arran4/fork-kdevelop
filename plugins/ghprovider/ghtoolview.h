/*
    SPDX-FileCopyrightText: 2024 Author <author@example.com>

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#ifndef GH_TOOLVIEW_H
#define GH_TOOLVIEW_H

#include <QWidget>
#include <QTreeView>
#include <QComboBox>
#include <QVBoxLayout>

#include "ghtreemodel.h"

namespace KDevelop {
    class IProject;
}

namespace gh
{
class Resource;

class ToolView : public QWidget
{
    Q_OBJECT

public:
    explicit ToolView(ItemType type, QWidget *parent = nullptr);
    ~ToolView() override;

    void updateProject(KDevelop::IProject *project, Resource *resource, const QString &token, const QString &username);

private Q_SLOTS:
    void onDoubleClicked(const QModelIndex &index);
    void onCustomContextMenuRequested(const QPoint &pos);
    void onFilterChanged(int index);
    void onDataUpdated(const QByteArray &data);

private:
    void checkoutPR(int number);
    bool checkGitDirty(const QString &repoPath);
    void stashAndCheckout(const QString &repoPath, int number);
    void performCheckout(const QString &repoPath, int number);

    ItemType m_type;
    QTreeView *m_treeView;
    QComboBox *m_filterCombo;
    TreeModel *m_model;

    QString m_username;
    QString m_owner;
    QString m_repo;
    QString m_currentPath;
};

} // End of namespace gh

#endif // GH_TOOLVIEW_H
