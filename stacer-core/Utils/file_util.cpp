#include "file_util.h"
#include <QSaveFile>
#include <QDebug>
#include <QRegularExpression>

FileUtil::FileUtil()
{

}

QString FileUtil::readStringFromFile(const QString &path, const QIODevice::OpenMode &mode)
{
    QFile file(path);

    if (!file.open(mode)) {
        qWarning() << "Failed to open file for reading:" << path
                   << file.errorString();
        return QString();
    }

    const QByteArray data = file.readAll();

    if (file.error() != QFile::NoError) {
        qWarning() << "Failed to read file:" << path
                   << file.errorString();
        return QString();
    }

    return QString::fromUtf8(data);
}

QStringList FileUtil::readListFromFile(const QString &path, const QIODevice::OpenMode &mode)
{
    const QString content = readStringFromFile(path, mode).trimmed();

    if (content.isEmpty())
        return {};

    return content.split(QRegularExpression("[\\r\\n]+"), Qt::SkipEmptyParts);
}

bool FileUtil::writeFile(const QString &path, const QString &content, const QIODevice::OpenMode &mode)
{
    if (!(mode & QIODevice::WriteOnly)
            || (mode & QIODevice::ReadOnly)
            || (mode & QIODevice::Append)) {
        return false;
    }

    QSaveFile file(path);

    if (!file.open(QIODevice::WriteOnly))
        return false;

    QTextStream stream(&file);
    stream.setCodec("UTF-8");
    stream << content << Qt::endl;
    stream.flush();

    if (stream.status() != QTextStream::Ok) {
        file.cancelWriting();
        return false;
    }

    return file.commit();
}

QStringList FileUtil::directoryList(const QString &path)
{
    QDir dir(path);

    QStringList list;

    for (const QFileInfo &info : dir.entryInfoList(QDir::NoDotAndDotDot | QDir::Files))
        list << info.fileName();

    return list;
}

quint64 FileUtil::getFileSize(const QString &path)
{
    quint64 totalSize = 0;

    QFileInfo info(path);

    if (info.exists())
    {
        if (info.isFile()) {
            totalSize += info.size();
        }
        else if (info.isDir() && !info.isSymLink()) {

            QDir dir(path);

            for (const QFileInfo &i : dir.entryInfoList(QDir::NoDotAndDotDot | QDir::Files | QDir::Dirs | QDir::NoSymLinks)) {
                totalSize += getFileSize(i.absoluteFilePath());
            }
        }
    }

    return totalSize;
}


