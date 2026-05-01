/*
    SPDX-FileCopyrightText: 2024 Author <author@example.com>

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "ghtoolviewfactory.h"
#include "ghtoolview.h"
#include <KLocalizedString>

namespace gh
{

ToolViewFactory::ToolViewFactory(ItemType type, Resource *resource, const QString &token, const QString &username)
    : m_type(type)
    , m_view(nullptr)
    , m_resource(resource)
    , m_token(token)
    , m_username(username)
{
}

QWidget* ToolViewFactory::create(QWidget *parent)
{
    m_view = new ToolView(m_type, parent);
    return m_view;
}

QString ToolViewFactory::id() const
{
    if (m_type == ItemType::Issue) {
        return QStringLiteral("org.kdevelop.ghprovider.Issues");
    } else {
        return QStringLiteral("org.kdevelop.ghprovider.PullRequests");
    }
}

Qt::DockWidgetArea ToolViewFactory::defaultPosition() const
{
    return Qt::LeftDockWidgetArea;
}

} // End of namespace gh
