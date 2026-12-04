#ifndef COMMAND_UTIL_H
#define COMMAND_UTIL_H

#include <QString>
#include <QStringList>
#include <QByteArray>

#include "stacer-core_global.h"

struct CommandResult
{
    bool started = false;
    bool timedOut = false;
    bool crashed = false;
    bool ioError = false;

    int exitCode = -1;

    QString standardOutput;
    QString standardError;
    QString error;

    bool success() const
    {
        return started
            && !timedOut
            && !crashed
            && !ioError
            && exitCode == 0;
    }
};

class STACERCORESHARED_EXPORT CommandUtil
{
public:
    static CommandResult run(
        const QString &cmd,
        QStringList args = QStringList(),
        QByteArray data = QByteArray()
    );

    static CommandResult runSudo(
        const QString &cmd,
        QStringList args = QStringList(),
        QByteArray data = QByteArray()
    );

    static bool isExecutable(const QString &cmd);
};

#endif // COMMAND_UTIL_H
