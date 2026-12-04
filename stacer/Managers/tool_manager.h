
#ifndef TOOL_MANAGER_H
#define TOOL_MANAGER_H

#include <Tools/service_tool.h>
#include <Tools/package_tool.h>
#include <Tools/apt_source_tool.h>

class ToolManager
{
public:
    static ToolManager *ins();

    QList<Service> getServices() const;
    QStringList getPackages() const;
    QStringList getSnapPackages() const;
    QFileInfoList getPackageCaches() const;

    bool changeServiceStatus(const QString &sname, bool status) const;
    bool changeServiceActive(const QString &sname, bool status) const;
    bool serviceIsActive(const QString &sname) const;
    bool serviceIsEnabled(const QString &sname) const;

    bool uninstallPackages(const QStringList &packages) const;
    bool uninstallSnapPackages(const QStringList &packages) const;

    bool checkSourceRepository() const;
    QList<APTSourcePtr> getSourceList() const;
    void removeAPTSource(const APTSourcePtr &source);
    void changeAPTStatus(const APTSourcePtr &aptSource, bool status);
    void changeAPTSource(const APTSourcePtr &aptSource, const QString &newSource);
    void addAPTRepository(const QString &repository, bool isSource);
    
private:
    static ToolManager *instance;
};

#endif // TOOL_MANAGER_H
