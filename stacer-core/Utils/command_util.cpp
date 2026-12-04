#include "command_util.h"

#include <QProcess>
#include <QStandardPaths>
#include <QDebug>

CommandResult CommandUtil::run(
    const QString &cmd,
    QStringList args,
    QByteArray data
)
{
    CommandResult result;
    QProcess process;

    process.setProgram(cmd);
    process.setArguments(args);
    process.start();

    if (!process.waitForStarted(30000)) {
        result.error = process.errorString();
        return result;
    }

    result.started = true;

    if (!data.isEmpty()) {
        if (process.write(data) < 0) {
            result.ioError = true;
            result.error = process.errorString();
        }

        while (!result.ioError && process.bytesToWrite() > 0) {
            if (!process.waitForBytesWritten(30000)) {
                result.ioError = true;
                result.error = process.errorString();
            }
        }
    }

    process.closeWriteChannel();

    if (result.ioError) {
        process.kill();
        process.waitForFinished();
    } else if (!process.waitForFinished(600000)) {
        result.timedOut = process.state() != QProcess::NotRunning;

        if (result.timedOut) {
            result.error = "Command timed out";
            process.kill();
            process.waitForFinished();
        } else {
            result.error = process.errorString();
        }
    }

    result.standardOutput =
        QString::fromLocal8Bit(process.readAllStandardOutput()).trimmed();

    result.standardError =
        QString::fromLocal8Bit(process.readAllStandardError()).trimmed();

    if (process.exitStatus() == QProcess::CrashExit) {
        result.crashed = true;
        result.error = "Process crashed";
    } else if (process.state() == QProcess::NotRunning
               && !result.timedOut
               && !result.ioError
               && result.error.isEmpty()) {
        result.exitCode = process.exitCode();
    }

    return result;
}

CommandResult CommandUtil::runSudo(
    const QString &cmd,
    QStringList args,
    QByteArray data
)
{
    args.push_front(cmd);
    return run("pkexec", args, data);
}

bool CommandUtil::isExecutable(const QString &cmd)
{
    return !QStandardPaths::findExecutable(cmd).isEmpty();
}
