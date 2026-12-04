#include "package_tool.h"

#include <QDebug>

const PackageTool::PackageTools PackageTool::currentPackageTool =
        CommandUtil::isExecutable("apt-get") ? PackageTool::APT :
        CommandUtil::isExecutable("dnf")     ? PackageTool::DNF :
        CommandUtil::isExecutable("yum")     ? PackageTool::YUM :
        CommandUtil::isExecutable("pacman")  ? PackageTool::PACMAN :
        CommandUtil::isExecutable("zypper")  ? PackageTool::ZYPPER :
                                               PackageTool::UNKNOWN;

namespace {

bool removePackages(const QString &manager,
                    QStringList arguments,
                    const QStringList &packages)
{
    if (packages.isEmpty()) {
        qWarning() << "Package removal skipped: no packages specified.";
        return false;
    }

    arguments.append(packages);

    const CommandResult result = CommandUtil::runSudo(manager, arguments);

    if (!result.success()) {
        const QString details = !result.error.isEmpty()
                ? result.error
                : !result.standardError.isEmpty()
                    ? result.standardError
                    : QString("Exit code: %1").arg(result.exitCode);

        qCritical() << manager << "package removal failed:" << details;
        return false;
    }

    return true;
}

}

/***********
 * DPKG
 ***********/

QFileInfoList PackageTool::getDpkgPackageCaches()
{
    QDir caches("/var/cache/apt/archives/");
    return caches.entryInfoList(QDir::Files);
}

QStringList PackageTool::getDpkgPackages()
{
    const CommandResult result =
            CommandUtil::run("dpkg", {"--get-selections"});

    if (!result.success()) {
        qCritical() << "Could not retrieve DPKG packages:"
                    << result.standardError;
        return {};
    }

    QStringList packages = result.standardOutput
            .split('\n')
            .filter(QRegExp("\\s+install$"));

    for (QString &package : packages)
        package = package.split(QRegExp("\\s+")).first();

    return packages;
}

bool PackageTool::dpkgRemovePackages(QStringList packages)
{
    return removePackages("apt-get", {"remove", "-y"}, packages);
}

/**********
 * RPM
 **********/

QStringList PackageTool::getRpmPackages()
{
    const CommandResult result = CommandUtil::run("rpm", {"-qa"});

    if (!result.success()) {
        qCritical() << "Could not retrieve RPM packages:"
                    << result.standardError;
        return {};
    }

    return result.standardOutput
            .split('\n')
            .filter(QRegExp("\\S"));
}

bool PackageTool::dnfRemovePackages(QStringList packages)
{
    return removePackages("dnf", {"remove", "-y"}, packages);
}

bool PackageTool::yumRemovePackages(QStringList packages)
{
    return removePackages("yum", {"remove", "-y"}, packages);
}

/**********
 * PACMAN
 **********/

QFileInfoList PackageTool::getPacmanPackageCaches()
{
    QDir caches("/var/cache/pacman/pkg/");
    return caches.entryInfoList(QDir::Files);
}

QStringList PackageTool::getPacmanPackages()
{
    const CommandResult result = CommandUtil::run("pacman", {"-Q"});

    if (!result.success()) {
        qCritical() << "Could not retrieve Pacman packages:"
                    << result.standardError;
        return {};
    }

    QStringList packages = result.standardOutput
            .split('\n')
            .filter(QRegExp("\\S"));

    for (QString &package : packages)
        package = package.split(QRegExp("\\s+")).first();

    return packages;
}

bool PackageTool::pacmanRemovePackages(QStringList packages)
{
    return removePackages("pacman", {"-R", "--noconfirm"}, packages);
}

/**********
 * SNAP
 **********/

QStringList PackageTool::getSnapPackages()
{
    if (!CommandUtil::isExecutable("snap"))
        return {};

    const CommandResult result = CommandUtil::run("snap", {"list"});

    if (!result.success()) {
        qCritical() << "Could not retrieve Snap packages:"
                    << result.standardError;
        return {};
    }

    QStringList packages = result.standardOutput
            .split('\n')
            .filter(QRegExp("\\S"));

    if (!packages.isEmpty())
        packages.removeFirst();

    for (QString &package : packages)
        package = package.split(QRegExp("\\s+")).first();

    return packages;
}

bool PackageTool::snapRemovePackages(QStringList packages)
{
    return removePackages("snap", {"remove"}, packages);
}
