/*
    SPDX-FileCopyrightText: 2012-2013 Miquel Sabaté <mikisabate@gmail.com>

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include <ghproviderplugin.h>

#include <debug.h>
#include <ghproviderwidget.h>
#include <ghtoolviewfactory.h>
#include <ghtoolview.h>
#include <ghresource.h>
#include <ghprovidermodel.h>
#include <ghaccount.h>

#include <KLocalizedString>
#include <KPluginFactory>
#include <interfaces/icore.h>
#include <interfaces/iprojectcontroller.h>
#include <interfaces/iuicontroller.h>

using namespace KDevelop;

K_PLUGIN_FACTORY_WITH_JSON(KDevGHProviderFactory, "kdevghprovider.json", registerPlugin<gh::ProviderPlugin>();)

namespace gh
{

ProviderPlugin::ProviderPlugin(QObject* parent, const KPluginMetaData& metaData, const QList<QVariant>& args)
    : IPlugin(QStringLiteral("kdevghprovider"), parent, metaData)
{
    Q_UNUSED(args);

    m_model = new ProviderModel(this);
    m_resource = new Resource(this, m_model);
    m_account = new Account(m_resource);

    m_issueFactory = new ToolViewFactory(ItemType::Issue, m_resource, m_account->token(), m_account->name());
    m_prFactory = new ToolViewFactory(ItemType::PullRequest, m_resource, m_account->token(), m_account->name());

    core()->uiController()->addToolView(i18n("Issues"), m_issueFactory);
    core()->uiController()->addToolView(i18n("Pull Requests"), m_prFactory);

    connect(core()->projectController(), &IProjectController::projectOpened, this, &ProviderPlugin::projectOpened);
    connect(core()->projectController(), &IProjectController::projectClosed, this, &ProviderPlugin::projectClosed);
}

ProviderPlugin::~ProviderPlugin()
{
    core()->uiController()->removeToolView(m_issueFactory);
    core()->uiController()->removeToolView(m_prFactory);
    delete m_issueFactory;
    delete m_prFactory;
    delete m_account;
}

QString ProviderPlugin::name() const
{
    return i18n("GitHub");
}

IProjectProviderWidget * ProviderPlugin::providerWidget(QWidget *parent)
{
    return new ProviderWidget(parent);
}

void ProviderPlugin::projectOpened(KDevelop::IProject *project)
{
    if (m_issueFactory && m_issueFactory->view()) {
        m_issueFactory->view()->updateProject(project, m_resource, m_account->token(), m_account->name());
    }
    if (m_prFactory && m_prFactory->view()) {
        m_prFactory->view()->updateProject(project, m_resource, m_account->token(), m_account->name());
    }
}

void ProviderPlugin::projectClosed(KDevelop::IProject *project)
{
    Q_UNUSED(project);

    // Check if there are any other open projects. If not, clear views.
    if (core()->projectController()->projectCount() == 0) {
        if (m_issueFactory && m_issueFactory->view()) {
            m_issueFactory->view()->updateProject(nullptr, nullptr, QString(), QString());
        }
        if (m_prFactory && m_prFactory->view()) {
            m_prFactory->view()->updateProject(nullptr, nullptr, QString(), QString());
        }
    } else {
        // Find another project to track
        KDevelop::IProject *otherProject = core()->projectController()->projectAt(0);
        projectOpened(otherProject);
    }
}

} // End of namespace gh

#include "ghproviderplugin.moc"
#include "moc_ghproviderplugin.cpp"
