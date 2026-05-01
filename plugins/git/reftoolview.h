/*
    SPDX-FileCopyrightText: 2024 Your Name <your.email@example.com>

    SPDX-License-Identifier: LGPL-2.0-or-later
*/

#ifndef KDEVPLATFORM_PLUGIN_REF_TOOLVIEW_H
#define KDEVPLATFORM_PLUGIN_REF_TOOLVIEW_H

#include <interfaces/iuicontroller.h>
#include <interfaces/iproject.h>

#include <QWidget>
#include <memory>

class GitPlugin;

class QStandardItemModel;
class QTreeView;
class QAction;
class QModelIndex;
class QMenu;
class QVBoxLayout;

/**
 * This implements a toolview for browsing and switching git refs (branches, HEAD).
 */
class RefToolView : public QWidget
{
    Q_OBJECT

public:
    explicit RefToolView(GitPlugin* plugin, QWidget* parent = nullptr);
    ~RefToolView() override;

public Q_SLOTS:
    void refresh();
    void popupContextMenu(const QPoint& pos);
    void dblClicked(const QModelIndex& idx);
    void switchBranch(const QModelIndex& idx);

private:
    GitPlugin* m_plugin;
    QTreeView* m_view;
    QStandardItemModel* m_model;

    QMenu* m_contextMenu;
    QAction* m_refreshAct;
    QAction* m_switchAct;
};

/**
 * A factory for creating RefToolViews.
 */
class RefToolViewFactory : public KDevelop::IToolViewFactory
{
public:
    explicit RefToolViewFactory(GitPlugin* plugin);
    QWidget* create(QWidget* parent = nullptr) override;
    Qt::DockWidgetArea defaultPosition() const override;
    QString id() const override;

private:
    GitPlugin* m_plugin;
};

#endif
