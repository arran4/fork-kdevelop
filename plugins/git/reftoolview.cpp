/*
    SPDX-FileCopyrightText: 2024 Your Name <your.email@example.com>

    SPDX-License-Identifier: LGPL-2.0-or-later
*/

#include "reftoolview.h"
#include "gitplugin.h"

#include <interfaces/icore.h>
#include <interfaces/iprojectcontroller.h>
#include <interfaces/iproject.h>

#include <KLocalizedString>
#include <KMessageBox>

#include <QVBoxLayout>
#include <QTreeView>
#include <QStandardItemModel>
#include <QMenu>
#include <QAction>
#include <QHeaderView>

using namespace KDevelop;

RefToolView::RefToolView(GitPlugin* plugin, QWidget* parent)
    : QWidget(parent)
    , m_plugin(plugin)
    , m_view(new QTreeView(this))
    , m_model(new QStandardItemModel(this))
    , m_contextMenu(new QMenu(this))
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_view);

    m_view->setModel(m_model);
    m_view->setHeaderHidden(true);
    m_view->setContextMenuPolicy(Qt::CustomContextMenu);
    m_view->setEditTriggers(QAbstractItemView::NoEditTriggers);

    m_refreshAct = m_contextMenu->addAction(QIcon::fromTheme(QStringLiteral("view-refresh")), i18nc("@action:inmenu", "Refresh"), this, &RefToolView::refresh);
    m_switchAct = m_contextMenu->addAction(i18nc("@action:inmenu", "Switch to Branch"), this, [this]() {
        if (m_view->currentIndex().isValid()) {
            switchBranch(m_view->currentIndex());
        }
    });

    connect(m_view, &QTreeView::customContextMenuRequested, this, &RefToolView::popupContextMenu);
    connect(m_view, &QTreeView::doubleClicked, this, &RefToolView::dblClicked);

    // Listen for branch changes from GitPlugin
    connect(m_plugin, &GitPlugin::repositoryBranchChanged, this, [this](const QUrl&) {
        refresh();
    });

    // Initial load
    refresh();
}

RefToolView::~RefToolView() = default;

void RefToolView::refresh()
{
    m_model->clear();

    const auto projects = ICore::self()->projectController()->projects();
    for (IProject* p : projects) {
        auto* const versionControlPlugin = p->versionControlPlugin();
        if (!versionControlPlugin) continue;
        auto* const gitPlugin = versionControlPlugin->extension<GitPlugin>();
        if (!gitPlugin || gitPlugin != m_plugin) continue;

        auto* projectRoot = new QStandardItem(p->name());
        projectRoot->setData(QVariant::fromValue(p), Qt::UserRole + 1);
        m_model->appendRow(projectRoot);

        auto* virtualRefs = new QStandardItem(i18nc("@item:inlistbox", "Virtual Refs"));
        projectRoot->appendRow(virtualRefs);

        auto* localBranches = new QStandardItem(i18nc("@item:inlistbox", "Local Branches"));
        projectRoot->appendRow(localBranches);

        auto* remoteBranches = new QStandardItem(i18nc("@item:inlistbox", "Remote Branches"));
        projectRoot->appendRow(remoteBranches);

        const QUrl repoUrl = p->path().toUrl();

        // Virtual Ref: HEAD
        QString current = runSynchronously(m_plugin->currentBranch(repoUrl)).toString();
        if (!current.isEmpty()) {
            auto* headItem = new QStandardItem(QStringLiteral("HEAD -> %1").arg(current));
            headItem->setData(current, Qt::UserRole + 2); // Store actual branch name for switching
            virtualRefs->appendRow(headItem);
        }

        // Branches
        QStringList branchList = runSynchronously(m_plugin->branches(repoUrl)).toStringList();
        for (const QString& branch : branchList) {
            auto* item = new QStandardItem(branch);
            item->setData(branch, Qt::UserRole + 2);
            if (branch.startsWith(QLatin1String("remotes/"))) {
                remoteBranches->appendRow(item);
            } else {
                localBranches->appendRow(item);
            }
        }
    }
    m_view->expandAll();
}

void RefToolView::popupContextMenu(const QPoint& pos)
{
    QModelIndex idx = m_view->indexAt(pos);
    if (!idx.isValid()) {
        QMenu menu;
        menu.addAction(m_refreshAct);
        menu.exec(m_view->viewport()->mapToGlobal(pos));
        return;
    }

    QMenu menu;
    menu.addAction(m_refreshAct);
    if (idx.data(Qt::UserRole + 2).isValid()) {
        menu.addAction(m_switchAct);
    }
    menu.exec(m_view->viewport()->mapToGlobal(pos));
}

void RefToolView::dblClicked(const QModelIndex& idx)
{
    if (idx.data(Qt::UserRole + 2).isValid()) {
        switchBranch(idx);
    }
}

void RefToolView::switchBranch(const QModelIndex& idx)
{
    QString branchName = idx.data(Qt::UserRole + 2).toString();
    if (branchName.isEmpty()) return;

    // Find project
    QModelIndex pIdx = idx;
    while (pIdx.parent().isValid()) {
        pIdx = pIdx.parent();
    }
    IProject* project = pIdx.data(Qt::UserRole + 1).value<IProject*>();
    if (!project) return;

    // GitPlugin::switchBranch already does exactly what we want:
    // It checks hasModifications(), prompts for stash, then switches branch.
    // However, it's returning the job for the checkout. If it was cancelled, it returns nullptr.
    VcsJob* switchJob = m_plugin->switchBranch(project->path().toUrl(), branchName);
    if (switchJob) {
        runSynchronously(switchJob);
        refresh();
    }
}


RefToolViewFactory::RefToolViewFactory(GitPlugin* plugin)
    : m_plugin(plugin)
{
}

QWidget* RefToolViewFactory::create(QWidget* parent)
{
    return new RefToolView(m_plugin, parent);
}

Qt::DockWidgetArea RefToolViewFactory::defaultPosition() const
{
    return Qt::LeftDockWidgetArea;
}

QString RefToolViewFactory::id() const
{
    return QStringLiteral("org.kdevelop.RefToolView");
}
