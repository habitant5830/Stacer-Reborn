#include "service_tool.h"

#include <QDebug>
#include <QRegExp>

Service::Service(const QString &name, const QString description, const bool status, const bool active) :
    name(name),
    description(description),
    status(status),
    active(active)
{ }

QList<Service> ServiceTool::getServicesWithSystemctl()
{
    QList<Service> services;

    CommandResult result = CommandUtil::run(
        "systemctl",
        {"list-unit-files", "-t", "service", "-a", "--state=enabled,disabled"}
    );

    if (!result.success()) {
        qWarning() << "Could not retrieve services:" << result.standardError;
        return services;
    }

    const QStringList lines = result.standardOutput.split('\n');
    const QRegExp separator("\\s+");

    for (const QString &line : lines) {
        QStringList fields = line.trimmed().split(separator);
        fields.removeAll(QString());

        if (fields.size() < 2)
            continue;

        const QString unitName = fields.first();

        if (!unitName.endsWith(".service") || unitName.contains('@'))
            continue;

        const QString state = fields.last();

        if (state != "enabled" && state != "disabled")
            continue;

        const QString name = unitName;
        const QString description = getServiceDescription(unitName);
        const bool enabled = state == "enabled";
        const bool active = serviceIsActive(unitName);

        services.push_back({name, description, enabled, active});
    }

    return services;
}

QString ServiceTool::getServiceDescription(const QString &serviceName)
{
    const CommandResult result = CommandUtil::run(
        "systemctl",
        {"show", serviceName, "--property=Description", "--value"}
    );

    if (!result.success() || result.standardOutput.isEmpty())
        return "Unknown";

    return result.standardOutput;
}

bool ServiceTool::serviceIsActive(const QString &serviceName)
{
    const CommandResult result = CommandUtil::run(
        "systemctl",
        {"is-active", serviceName}
    );

    return result.standardOutput.trimmed() == "active";
}

bool ServiceTool::serviceIsEnabled(const QString &serviceName)
{
    const CommandResult result = CommandUtil::run(
        "systemctl",
        {"is-enabled", serviceName}
    );

    return result.standardOutput.trimmed() == "enabled";
}

bool ServiceTool::changeServiceStatus(const QString &sname, bool status)
{
    const QString action = status ? "enable" : "disable";

    const CommandResult result = CommandUtil::runSudo(
        "systemctl",
        {action, sname}
    );

    if (!result.success()) {
        qWarning() << "Could not" << action << "service" << sname
                   << result.standardError << result.error;
        return false;
    }

    return true;
}

bool ServiceTool::changeServiceActive(const QString &sname, bool status)
{
    const QString action = status ? "start" : "stop";

    const CommandResult result = CommandUtil::runSudo(
        "systemctl",
        {action, sname}
    );

    if (!result.success()) {
        qWarning() << "Could not" << action << "service" << sname
                   << result.standardError << result.error;
        return false;
    }

    return true;
}
