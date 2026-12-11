#pragma once

#include <QCoreApplication>
#include <QStandardPaths>
#include <QString>

namespace Wird {

inline QString appDataLocation()
{
    const QString previousApplication = QCoreApplication::applicationName();
    const QString previousOrganization = QCoreApplication::organizationName();
    QCoreApplication::setOrganizationName(QStringLiteral("Wird"));
    QCoreApplication::setApplicationName(QStringLiteral("wird"));
    const QString path = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QCoreApplication::setOrganizationName(previousOrganization);
    QCoreApplication::setApplicationName(previousApplication);
    return path;
}

} // namespace Wird
