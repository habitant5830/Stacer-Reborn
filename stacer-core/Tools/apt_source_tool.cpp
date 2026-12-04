#include "apt_source_tool.h"
#include "Utils/command_util.h"
#include "Utils/file_util.h"

#include <QDebug>
#include <QMap>

namespace {

bool runPrivileged(const QString &command,
                   const QStringList &arguments,
                   const QByteArray &data = QByteArray())
{
    const CommandResult result =
            CommandUtil::runSudo(command, arguments, data);

    if (result.success())
        return true;

    const QString details = !result.error.isEmpty()
            ? result.error
            : !result.standardError.isEmpty()
                ? result.standardError
                : QString("Exit code: %1").arg(result.exitCode);

    qCritical() << "APT source operation failed:" << command << details;
    return false;
}



QStringList readParagraph(const QStringList &lines, int start, int end)
{
    return lines.mid(start, end - start);
}

QMap<QString, QString> parseDeb822Fields(const QStringList &lines)
{
    QMap<QString, QString> fields;
    QString currentField;

    for (const QString &line : lines) {
        if (line.startsWith('#'))
            continue;

        if (line.startsWith(' ') || line.startsWith('\t')) {
            if (!currentField.isEmpty())
                fields[currentField] += " " + line.trimmed();
            continue;
        }

        const int separator = line.indexOf(':');
        if (separator <= 0) {
            currentField.clear();
            continue;
        }

        currentField = line.left(separator).trimmed().toLower();
        fields[currentField] = line.mid(separator + 1).trimmed();
    }

    return fields;
}

bool changeDeb822Status(const APTSourcePtr &aptSource, bool status)
{
    QStringList lines = FileUtil::readListFromFile(aptSource->filePath);
    int start = 0;

    while (start < lines.size()) {
        while (start < lines.size() && lines.at(start).trimmed().isEmpty())
            ++start;

        if (start >= lines.size())
            break;

        int end = start;
        while (end < lines.size() && !lines.at(end).trimmed().isEmpty())
            ++end;

        QStringList paragraph = readParagraph(lines, start, end);

        if (paragraph.join('\n').trimmed() == aptSource->source.trimmed()) {
            bool foundEnabled = false;

            for (int i = start; i < end; ++i) {
                if (lines.at(i).startsWith("Enabled:", Qt::CaseInsensitive)) {
                    lines[i] = QString("Enabled: %1")
                            .arg(status ? "yes" : "no");
                    foundEnabled = true;
                    break;
                }
            }

            if (!foundEnabled)
                lines.insert(end++, QString("Enabled: %1")
                             .arg(status ? "yes" : "no"));

            const QByteArray data =
                    (lines.join('\n') + '\n').toUtf8();

            const CommandResult result =
                    CommandUtil::runSudo("tee", {aptSource->filePath}, data);

            if (result.success())
                return true;

            const QString details = !result.error.isEmpty()
                    ? result.error
                    : result.standardError;

            qCritical() << "Failed to change deb822 source status:"
                        << details;
            return false;
        }

        start = end + 1;
    }

    qWarning() << "deb822 source paragraph not found:"
               << aptSource->filePath;
    return false;
}

}

bool AptSourceTool::checkSourceRepository()
{
    QDir sourceList(APT_SOURCES_LIST_D_PATH);
    return sourceList.exists();
}

void AptSourceTool::removeAPTSource(const APTSourcePtr aptSource)
{
    if (aptSource)
        changeSource(aptSource, "");
}

void AptSourceTool::addRepository(const QString &repository, const bool isSource)
{
    if (repository.trimmed().isEmpty()) {
        qWarning() << "Cannot add an empty APT repository.";
        return;
    }

    QStringList args = {"-y", repository};

    if (isSource)
        args << "-s";

    runPrivileged("add-apt-repository", args);
}

void AptSourceTool::changeSource(
    const APTSourcePtr aptSource,
    const QString newSource)
{
    if (!aptSource || aptSource->filePath.isEmpty() || aptSource->isDeb822) {
        qWarning() << "Cannot change an APT source without a valid source file.";
        return;
    }

    QStringList sourceFileContent =
            FileUtil::readListFromFile(aptSource->filePath);

    if (sourceFileContent.isEmpty()) {
        qWarning() << "APT source file is empty or could not be read:"
                   << aptSource->filePath;
        return;
    }

    int pos = -1;

    for (int i = 0; i < sourceFileContent.count(); ++i) {
        if (sourceFileContent[i].contains(aptSource->source)) {
            pos = i;
            break;
        }
    }

    if (pos == -1) {
        qWarning() << "APT source entry not found:" << aptSource->source;
        return;
    }

    if (newSource.isEmpty())
        sourceFileContent.removeAt(pos);
    else
        sourceFileContent.replace(pos, newSource);

    const QString content = sourceFileContent.join('\n') + '\n';
    const QByteArray data = content.toUtf8();

    runPrivileged("tee", {aptSource->filePath}, data);
}

void AptSourceTool::changeStatus(
    const APTSourcePtr aptSource,
    const bool status)
{
    if (!aptSource)
        return;

    if (aptSource->isDeb822) {
        changeDeb822Status(aptSource, status);
        return;
    }

    QString newSource = aptSource->source;
    newSource.replace("#", "");

    if (!status)
        newSource = "# " + newSource.trimmed();

    changeSource(aptSource, newSource);
}

QList<APTSourcePtr> AptSourceTool::getSourceList()
{
    QList<APTSourcePtr> aptSourceList;

    QFileInfoList infoList = QDir(APT_SOURCES_LIST_D_PATH)
            .entryInfoList({"*.list"}, QDir::Files, QDir::Time);

    QFileInfo legacySourcesFile(APT_SOURCES_LIST_PATH);

    if (legacySourcesFile.exists() && legacySourcesFile.isFile())
        infoList.append(legacySourcesFile);

    for (const QFileInfo &info : infoList) {
        QStringList fileContent = FileUtil::readListFromFile(
                    info.absoluteFilePath())
                .filter(QRegExp("^\\s{0,}#{0,}\\s{0,}deb"));

        for (const QString &line : fileContent) {
            QString _line = line.trimmed();

            APTSourcePtr aptSource(new APTSource);
            aptSource->filePath = info.absoluteFilePath();
            aptSource->isActive = !_line.startsWith(QChar('#'));

            _line.remove('#');

            QRegExp regexOption("(\\s[\\[]+.*[\\]]+)");
            regexOption.indexIn(_line);

            if (regexOption.matchedLength() > 0) {
                aptSource->options = regexOption.cap().trimmed();
                _line.remove(regexOption);
            }

            QStringList fields = _line.split(
                        QRegExp("\\s+"), QString::SkipEmptyParts);

            if (fields.count() < 3)
                continue;

            aptSource->isSource = fields.at(0) == "deb-src";
            aptSource->uri = fields.at(1);
            aptSource->distribution = fields.at(2);
            aptSource->components = fields.mid(3).join(" ");
            aptSource->source = line.trimmed();

            aptSourceList.append(aptSource);
        }
    }


    // Parse modern deb822 repository definitions.
    const QFileInfoList sourcesInfoList = QDir(APT_SOURCES_LIST_D_PATH)
            .entryInfoList({"*.sources"}, QDir::Files, QDir::Time);

    for (const QFileInfo &info : sourcesInfoList) {
        const QStringList lines =
                FileUtil::readListFromFile(info.absoluteFilePath());

        int start = 0;

        while (start < lines.size()) {
            while (start < lines.size()
                   && lines.at(start).trimmed().isEmpty())
                ++start;

            if (start >= lines.size())
                break;

            int end = start;
            while (end < lines.size()
                   && !lines.at(end).trimmed().isEmpty())
                ++end;

            const QStringList paragraph = readParagraph(lines, start, end);
            const QMap<QString, QString> fields =
                    parseDeb822Fields(paragraph);

            const QStringList types = fields.value("types").split(
                        QRegExp("\\s+"), QString::SkipEmptyParts);
            const QStringList uris = fields.value("uris").split(
                        QRegExp("\\s+"), QString::SkipEmptyParts);
            const QStringList suites = fields.value("suites").split(
                        QRegExp("\\s+"), QString::SkipEmptyParts);

            if (!types.isEmpty() && !uris.isEmpty() && !suites.isEmpty()) {
                APTSourcePtr aptSource(new APTSource);

                aptSource->filePath = info.absoluteFilePath();
                aptSource->isDeb822 = true;
                aptSource->isSource = types.contains("deb-src");
                aptSource->uri = uris.first();
                aptSource->distribution = suites.first();
                aptSource->components = fields.value("components");
                aptSource->isActive =
                        fields.value("enabled", "yes").compare(
                            "no", Qt::CaseInsensitive) != 0;
                aptSource->source = paragraph.join('\n').trimmed();

                aptSourceList.append(aptSource);
            }

            start = end + 1;
        }
    }

    return aptSourceList;
}
