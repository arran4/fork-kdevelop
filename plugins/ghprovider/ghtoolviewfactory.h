/*
    SPDX-FileCopyrightText: 2024 Author <author@example.com>

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#ifndef GH_TOOLVIEWFACTORY_H
#define GH_TOOLVIEWFACTORY_H

#include <interfaces/iuicontroller.h>
#include "ghtreemodel.h"

namespace gh
{
class ToolView;
class Resource;

class ToolViewFactory : public KDevelop::IToolViewFactory
{
public:
    explicit ToolViewFactory(ItemType type, Resource *resource, const QString &token, const QString &username);

    QWidget* create(QWidget *parent = nullptr) override;
    QString id() const override;
    Qt::DockWidgetArea defaultPosition() const override;

    ToolView* view() const { return m_view; }

private:
    ItemType m_type;
    ToolView *m_view;
    Resource *m_resource;
    QString m_token;
    QString m_username;
};

} // End of namespace gh

#endif // GH_TOOLVIEWFACTORY_H
