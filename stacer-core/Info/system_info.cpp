#include "system_info.h"

#include <QObject>
#include <iostream>

SystemInfo::SystemInfo()
{
    const QString unknown(QObject::tr("Unknown"));

    this->cpuModel = unknown;
    this->cpuSpeed = unknown;

    CommandResult cpuResult = CommandUtil::run(
        "env", {"LC_ALL=C", "lscpu"}
    );

    if (cpuResult.success()) {
        QStringList lines = cpuResult.standardOutput.split('\n');

        QRegExp regexp("\\s+");
        QString space(" ");

        auto filterModel = lines.filter(QRegExp("^Model name"));
        QString modelLine = filterModel.isEmpty()
                ? QString() : filterModel.first();

        auto filterSpeed = lines.filter(QRegExp("^CPU max MHz"));
        QString speedLine;

        if (filterSpeed.isEmpty()) {
            filterSpeed = lines.filter(QRegExp("^CPU MHz"));
        }

        if (!filterSpeed.isEmpty())
            speedLine = filterSpeed.first();

        if (!modelLine.isEmpty()) {
            QString model = modelLine.split(":").last();
            model = model.contains('@') ? model.split("@").first() : model;

            this->cpuModel = model.trimmed().replace(regexp, space);
        }

        if (!speedLine.isEmpty()) {
            QString speed = speedLine.split(":").last();

            this->cpuSpeed = QString::number(
                speed.toDouble() / 1000.0
            ) + "GHz";

            this->cpuSpeed = this->cpuSpeed.trimmed().replace(regexp, space);
        }
    } else {
        qWarning() << "Failed to retrieve CPU information:"
                   << cpuResult.error << cpuResult.standardError;
    }

    CpuInfo ci;
    this->cpuCore = QString::number(ci.getCpuPhysicalCoreCount());

    // Get username.
    QString name = qgetenv("USER");

    if (name.isEmpty())
        name = qgetenv("USERNAME");

    if (name.isEmpty()) {
        CommandResult userResult = CommandUtil::run("whoami");

        if (userResult.success()) {
            name = userResult.standardOutput.trimmed();
        } else {
            qWarning() << "Failed to retrieve username:"
                       << userResult.error << userResult.standardError;
        }
    }

    this->username = name;
}

QString SystemInfo::getUsername() const
{
    return username;
}

QString SystemInfo::getHostname() const
{
    return QSysInfo::machineHostName();
}

QStringList SystemInfo::getUserList() const
{
    QStringList passwdUsers = FileUtil::readListFromFile("/etc/passwd");
    QStringList users;

    for(QString &row: passwdUsers) {
        users.append(row.split(":").at(0));
    }

    return users;
}

QStringList SystemInfo::getGroupList() const
{
    QStringList groupFile = FileUtil::readListFromFile("/etc/group");
    QStringList groups;

    for(QString &row: groupFile) {
        groups.append(row.split(":").at(0));
    }

    return groups;
}

QString SystemInfo::getPlatform() const
{
    return QString("%1 %2")
            .arg(QSysInfo::kernelType())
            .arg(QSysInfo::currentCpuArchitecture());
}

QString SystemInfo::getDistribution() const
{
    return QSysInfo::prettyProductName();
}

QString SystemInfo::getKernel() const
{
    return QSysInfo::kernelVersion();
}

QString SystemInfo::getCpuModel() const
{
    return this->cpuModel;
}

QString SystemInfo::getCpuSpeed() const
{
    return this->cpuSpeed;
}

QString SystemInfo::getCpuCore() const
{
    return this->cpuCore;
}

QFileInfoList SystemInfo::getCrashReports() const
{
    QDir reports("/var/crash");

    return reports.entryInfoList(QDir::Files);
}

QFileInfoList SystemInfo::getAppLogs() const
{
    QDir logs("/var/log");

    //remove only files not directory ex. apache2 (log directory)
    return logs.entryInfoList(QDir::Files | QDir::NoDotAndDotDot);
}

QFileInfoList SystemInfo::getAppCaches() const
{
    QString homePath = QStandardPaths::writableLocation(QStandardPaths::HomeLocation);

    QDir caches(homePath + "/.cache");

    return caches.entryInfoList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot);
}
