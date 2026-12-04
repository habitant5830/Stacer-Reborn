#include "gnome_settings_tool.h"
#include "Utils/command_util.h"
#include <QDebug>

bool GnomeSettingsTool::checkGSettings()
{
    return CommandUtil::isExecutable("gsettings");
}

bool GnomeSettingsTool::checkUnityAvailable()
{
    CommandResult result = CommandUtil::run(
        "gsettings", {"list-relocatable-schemas"}
    );

    if (!result.success()) {
        qWarning() << "Failed to list relocatable schemas:"
                   << result.error << result.standardError;
        return false;
    }

    QStringList schemas = result.standardOutput.split('\n');

    QStringList keys = {
        GSchemas::Unity::Shell, GSchemas::Unity::Launcher,
        GSchemas::Unity::Lens, GSchemas::Unity::AppLens,
        GSchemas::Unity::FileLens, GSchemas::Unity::DateTime,
        GSchemas::Unity::Sound, GSchemas::Unity::Session
    };

    for (const QString &schema : schemas) {
        if (!keys.contains(schema.trimmed()))
            return false;
    }

    return true;
}

QVariant GnomeSettingsTool::getValue(const QString schema, const QString key, const QString schemaPath)
{
    QStringList args = { "get" };

    if (schemaPath.isEmpty()) {
        args << schema;
    } else {
        args << QString("%1:%2").arg(schema).arg(schemaPath);
    }
    args << key;
    
    CommandResult result = CommandUtil::run("gsettings", args);

    if (!result.success()) {
        qWarning() << "Failed to read GNOME setting:"
                   << result.error << result.standardError;
        return QVariant();
    }

    return QVariant(result.standardOutput.trimmed());
}

QString GnomeSettingsTool::getValueS(const QString schema, const QString key, const QString schemaPath)
{
    return getValue(schema, key, schemaPath).toString();
}

bool GnomeSettingsTool::getValueB(const QString schema, const QString key, const QString schemaPath)
{
    return getValue(schema, key, schemaPath).toBool();
}

int GnomeSettingsTool::getValueI(const QString schema, const QString key, const QString schemaPath)
{
    return getValue(schema, key, schemaPath).toInt();
}

float GnomeSettingsTool::getValueF(const QString schema, const QString key, const QString schemaPath)
{
    return getValue(schema, key, schemaPath).toFloat();
}

void GnomeSettingsTool::setValue(const QString schema, const QString key, const QVariant value, const QString schemaPath)
{
    QStringList args = { "set" };

    if (schemaPath.isEmpty()) {
        args << schema;
    } else {
        args << QString("%1:%2").arg(schema).arg(schemaPath);
    }
    args << key << value.toString();

    CommandResult result = CommandUtil::run("gsettings", args);

    if (!result.success()) {
        qWarning() << "Failed to update GNOME setting:"
                   << result.error << result.standardError;
    }
}

void GnomeSettingsTool::setValueS(const QString schema, const QString key, const QString value, const QString schemaPath)
{
    setValue(schema, key, QVariant(value), schemaPath);
}

void GnomeSettingsTool::setValueB(const QString schema, const QString key, const bool value, const QString schemaPath)
{
    setValue(schema, key, QVariant(value), schemaPath);
}

void GnomeSettingsTool::setValueI(const QString schema, const QString key, const int value, const QString schemaPath)
{
    setValue(schema, key, QVariant(value), schemaPath);
}

void GnomeSettingsTool::setValueF(const QString schema, const QString key, const float value, const QString schemaPath)
{
    setValue(schema, key, QVariant(value), schemaPath);
}
