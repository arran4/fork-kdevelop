/*
    SPDX-FileCopyrightText: 2024 Author <author@example.com>

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "ghtoolview.h"
#include "ghresource.h"

#include <QDesktopServices>
#include <QMenu>
#include <QRegularExpression>
#include <QClipboard>
#include <QApplication>
#include <QProcess>
#include <QMessageBox>
#include <KLocalizedString>
#include <interfaces/iproject.h>

namespace gh
{

ToolView::ToolView(ItemType type, QWidget *parent)
    : QWidget(parent)
    , m_type(type)
    , m_treeView(new QTreeView(this))
    , m_filterCombo(new QComboBox(this))
    , m_model(new TreeModel(this))
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    m_filterCombo->addItem(i18n("All Open"), QStringLiteral("all"));
    m_filterCombo->addItem(i18n("Created by me"), QStringLiteral("created"));
    m_filterCombo->addItem(i18n("Assigned to me"), QStringLiteral("assigned"));
    layout->addWidget(m_filterCombo);

    m_treeView->setModel(m_model);
    m_treeView->setHeaderHidden(true);
    m_treeView->setContextMenuPolicy(Qt::CustomContextMenu);
    layout->addWidget(m_treeView);

    connect(m_treeView, &QTreeView::doubleClicked, this, &ToolView::onDoubleClicked);
    connect(m_treeView, &QTreeView::customContextMenuRequested, this, &ToolView::onCustomContextMenuRequested);
    connect(m_filterCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &ToolView::onFilterChanged);
}

ToolView::~ToolView() = default;

void ToolView::updateProject(KDevelop::IProject *project, Resource *resource, const QString &token, const QString &username)
{
    m_username = username;

    if (!project) {
        m_model->clear();
        return;
    }

    m_currentPath = project->path().toLocalFile();

    // Extract owner and repo from git remote
    auto *process = new QProcess(this);
    process->setWorkingDirectory(m_currentPath);
    connect(process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
            [this, process, resource, token](int exitCode, QProcess::ExitStatus exitStatus) {
        if (exitStatus == QProcess::NormalExit && exitCode == 0) {
            QString output = QString::fromUtf8(process->readAllStandardOutput());
            QRegularExpression rx(QStringLiteral("github\\.com[:/]([^/]+)/([^/\\s]+?)(?:\\.git)?(?:\\s|$)"));
            QRegularExpressionMatch match = rx.match(output);
            if (match.hasMatch()) {
                m_owner = match.captured(1);
                m_repo = match.captured(2);
                if (m_type == ItemType::Issue) {
                    connect(resource, &Resource::issuesUpdated, this, &ToolView::onDataUpdated, Qt::UniqueConnection);
                    resource->getIssues(m_owner, m_repo, token);
                } else {
                    connect(resource, &Resource::pullRequestsUpdated, this, &ToolView::onDataUpdated, Qt::UniqueConnection);
                    resource->getPullRequests(m_owner, m_repo, token);
                }
            }
        }
        process->deleteLater();
    });
    process->start(QStringLiteral("git"), {QStringLiteral("remote"), QStringLiteral("-v")});
}

void ToolView::onDataUpdated(const QByteArray &data)
{
    m_model->populate(data, m_type);
}

void ToolView::onDoubleClicked(const QModelIndex &index)
{
    QUrl url = index.data(Qt::UserRole + 1).toUrl();
    if (url.isValid()) {
        QDesktopServices::openUrl(url);
    }
}

void ToolView::onCustomContextMenuRequested(const QPoint &pos)
{
    QModelIndex index = m_treeView->indexAt(pos);
    if (!index.isValid()) return;

    QUrl url = index.data(Qt::UserRole + 1).toUrl();
    int number = index.data(Qt::UserRole + 2).toInt();

    QMenu menu(this);
    QAction *openAction = menu.addAction(i18n("Open in Browser"));
    QAction *copyAction = menu.addAction(i18n("Copy URL"));
    QAction *checkoutAction = nullptr;

    if (m_type == ItemType::PullRequest) {
        checkoutAction = menu.addAction(i18n("Checkout"));
    }

    QAction *action = menu.exec(m_treeView->viewport()->mapToGlobal(pos));
    if (action == openAction) {
        QDesktopServices::openUrl(url);
    } else if (action == copyAction) {
        QApplication::clipboard()->setText(url.toString());
    } else if (action == checkoutAction) {
        checkoutPR(number);
    }
}

void ToolView::onFilterChanged(int index)
{
    QString filterData = m_filterCombo->itemData(index).toString();
    if (filterData == QStringLiteral("created")) {
        m_model->setFilter(QStringLiteral("created:%1").arg(m_username));
    } else if (filterData == QStringLiteral("assigned")) {
        m_model->setFilter(QStringLiteral("assigned:%1").arg(m_username));
    } else {
        m_model->setFilter(filterData);
    }
}

void ToolView::checkoutPR(int number)
{
    if (m_currentPath.isEmpty()) return;

    auto *process = new QProcess(this);
    process->setWorkingDirectory(m_currentPath);
    connect(process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
            [this, process, number](int exitCode, QProcess::ExitStatus exitStatus) {
        if (exitStatus == QProcess::NormalExit && exitCode == 0) {
            bool isDirty = !QString::fromUtf8(process->readAllStandardOutput()).trimmed().isEmpty();
            if (isDirty) {
                int ret = QMessageBox::question(this, i18n("Uncommitted Changes"),
                                                i18n("You have uncommitted changes. Would you like to stash them and checkout?"),
                                                QMessageBox::Yes | QMessageBox::No);
                if (ret == QMessageBox::Yes) {
                    stashAndCheckout(m_currentPath, number);
                }
            } else {
                performCheckout(m_currentPath, number);
            }
        }
        process->deleteLater();
    });
    process->start(QStringLiteral("git"), {QStringLiteral("status"), QStringLiteral("--porcelain")});
}

void ToolView::stashAndCheckout(const QString &repoPath, int number)
{
    auto *process = new QProcess(this);
    process->setWorkingDirectory(repoPath);
    connect(process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
            [this, process, repoPath, number](int exitCode, QProcess::ExitStatus exitStatus) {
        if (exitStatus == QProcess::NormalExit && exitCode == 0) {
            performCheckout(repoPath, number);
        } else {
            QMessageBox::warning(this, i18n("Stash Failed"), i18n("Failed to stash changes. Exit code: %1\nError: %2", exitCode, QString::fromUtf8(process->readAllStandardError())));
        }
        process->deleteLater();
    });
    process->start(QStringLiteral("git"), {QStringLiteral("stash")});
}

void ToolView::performCheckout(const QString &repoPath, int number)
{
    auto *fetchProcess = new QProcess(this);
    fetchProcess->setWorkingDirectory(repoPath);
    connect(fetchProcess, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
            [this, fetchProcess, repoPath, number](int exitCode, QProcess::ExitStatus exitStatus) {
        if (exitStatus == QProcess::NormalExit && exitCode == 0) {
            auto *checkoutProcess = new QProcess(this);
            checkoutProcess->setWorkingDirectory(repoPath);
            connect(checkoutProcess, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
                    [this, checkoutProcess](int checkoutExitCode, QProcess::ExitStatus checkoutExitStatus) {
                if (checkoutExitStatus != QProcess::NormalExit || checkoutExitCode != 0) {
                    QMessageBox::warning(this, i18n("Checkout Failed"), i18n("Failed to checkout PR. Exit code: %1\nError: %2", checkoutExitCode, QString::fromUtf8(checkoutProcess->readAllStandardError())));
                }
                checkoutProcess->deleteLater();
            });
            checkoutProcess->start(QStringLiteral("git"), {QStringLiteral("checkout"), QStringLiteral("pr-%1").arg(number)});
        } else {
            QMessageBox::warning(this, i18n("Fetch Failed"), i18n("Failed to fetch PR. Exit code: %1\nError: %2", exitCode, QString::fromUtf8(fetchProcess->readAllStandardError())));
        }
        fetchProcess->deleteLater();
    });
    fetchProcess->start(QStringLiteral("git"), {QStringLiteral("fetch"), QStringLiteral("origin"), QStringLiteral("pull/%1/head:pr-%1").arg(number)});
}
} // End of namespace gh
