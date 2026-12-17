#include "Batch.h"
#include <QDir>
#include <QRegularExpression>
#include <QSet>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <QUrl>
#include <sys/stat.h>
#include <unistd.h>

static QString systemError()
{
    return QString::fromLocal8Bit(strerror(errno));
}

static QString checkTarget(const QString &path, const QList<Item> &items)
{
    struct stat output;
    if (::lstat(QFile::encodeName(path).constData(), &output))
        return errno == ENOENT ? QString() : systemError();
    if (!S_ISREG(output.st_mode)) return "Target is a symlink, directory or special file";
    for (const auto &item : items) {
        struct stat input;
        if (!::stat(QFile::encodeName(item.source).constData(), &input)
            && input.st_dev == output.st_dev && input.st_ino == output.st_ino)
            return "Target refers to an original image";
    }
    return {};
}

Batch::Batch(QString executable) : program(std::move(executable))
{
    killTimer.setSingleShot(true);
    connect(&killTimer, &QTimer::timeout, &process, &QProcess::kill);
    connect(&process, &QProcess::finished, this, &Batch::encoded);
    connect(&process, &QProcess::errorOccurred, this, [this](auto error) {
        if (error == QProcess::FailedToStart)
            complete(Item::Failed, process.errorString());
    });
}

QStringList Batch::add(QStringList paths)
{
    QStringList ignored;
    QSet<QString> seen;
    for (auto &item : items) seen.insert(item.source);
    static const QRegularExpression scheme("^[a-zA-Z][a-zA-Z0-9+.-]*:");
    for (auto path : paths) {
        if (scheme.match(path).hasMatch() && !QFileInfo::exists(path)) {
            QUrl url(path);
            if (!url.isLocalFile() || !url.host().isEmpty()) {
                ignored << path;
                continue;
            }
            path = url.toLocalFile();
        }
        QFileInfo info(path);
        static const QStringList extensions{"png","jpg","jpeg"};
        if (!info.isFile() || !extensions.contains(info.suffix().toLower())) {
            ignored << path;
            continue;
        }
        auto absolute = info.absoluteFilePath();
        if (!seen.contains(absolute)) items.append(Item{absolute, {}, {}});
        seen.insert(absolute);
    }
    return ignored;
}

QString Batch::plan()
{
    QSet<QString> targets;
    for (auto &item : items) {
        if (item.state == Item::Converted) {
            targets.insert(item.target);
            continue;
        }
        item.state = Item::Pending;
        item.detail.clear();
        const auto dir = options.directory(item.source);
        if (!QDir().mkpath(dir)) return "Cannot create directory " + dir;
        const auto canonical = QDir(dir).canonicalPath();
        if (canonical.isEmpty()) return "Cannot access directory " + dir;
        item.target = QDir(canonical).filePath(options.prefix
                      + QFileInfo(item.source).completeBaseName() + ".webp");
    }
    for (auto &item : items) {
        if (item.state == Item::Converted) continue;
        if (targets.contains(item.target))
            return "Duplicate output. Change destination or selection.\n" + item.target;
        targets.insert(item.target);
        auto error = checkTarget(item.target, items);
        if (!error.isEmpty()) return error + "\n" + item.target;
    }
    return {};
}

QString Batch::start(const Options &settings)
{
    if (active || items.isEmpty()) return "Select images first.";
    if (program.isEmpty()) return "cwebp is missing.";
    options = settings;
    if (auto error = options.error(); !error.isEmpty()) return error;
    if (auto error = plan(); !error.isEmpty()) return error;
    row = -1;
    active = true;
    cancelled = false;
    QTimer::singleShot(0, this, &Batch::next);
    return {};
}

void Batch::cancel()
{
    if (!active || cancelled) return;
    cancelled = true;
    if (process.state() != QProcess::NotRunning) {
        process.terminate();
        killTimer.start(1500);
    }
}

void Batch::next()
{
    while (++row < items.size() && items[row].state == Item::Converted) {}
    if (cancelled || row >= items.size()) {
        int converted = 0, skipped = 0, failed = 0;
        for (auto &item : items) {
            converted += item.state == Item::Converted;
            skipped += item.state == Item::Skipped;
            failed += item.state == Item::Failed;
            if (item.state == Item::Pending) item.detail = "Cancelled";
        }
        active = false;
        emit finished(!cancelled && converted == items.size(),
            (cancelled ? QString("Cancelled. ") : QString()) +
            QString("%1 converted, %2 skipped, %3 failed").arg(converted).arg(skipped).arg(failed));
        return;
    }
    auto &item = items[row];
    if (!QFileInfo(item.source).isFile()) return complete(Item::Failed, "Source missing");
    if (!options.overwrite && QFileInfo::exists(item.target))
        return complete(Item::Skipped, "Output exists");
    temp = std::make_unique<QTemporaryFile>(
        QFileInfo(item.target).dir().filePath(".qcwebp-XXXXXX"));
    if (!temp->open()) return complete(Item::Failed, temp->errorString());
    const auto path = temp->fileName();
    temp->close();
    process.setProgram(program);
    process.setArguments(options.arguments(item.source, path));
    process.start();
    emit changed(row);
}

void Batch::encoded(int code, QProcess::ExitStatus status)
{
    auto &item = items[row];
    const auto errors = QString::fromLocal8Bit(process.readAllStandardError()).trimmed();
    if (cancelled) return complete(Item::Pending, "Cancelled");
    QFileInfo file(temp->fileName());
    if (status != QProcess::NormalExit || code || !file.isFile() || file.isSymLink() || file.size() <= 0)
        return complete(Item::Failed, QString("Encoding failed (exit %1). ").arg(code) + errors);
    if (auto error = checkTarget(item.target, items); !error.isEmpty())
        return complete(Item::Failed, error);
    // Both operations publish a complete file in one filesystem operation.
    const auto from = QFile::encodeName(file.filePath());
    const auto to = QFile::encodeName(item.target);
    if (options.overwrite) {
        if (::rename(from, to)) return complete(Item::Failed, systemError());
        temp->setAutoRemove(false);
    } else if (::link(from, to)) {
        if (errno == EEXIST) return complete(Item::Skipped, "Output appeared during conversion");
        return complete(Item::Failed, systemError());
    }
    complete(Item::Converted, item.target);
}

void Batch::complete(Item::State state, QString detail)
{
    killTimer.stop();
    temp.reset();
    items[row].state = state;
    items[row].detail = detail;
    emit changed(row);
    QTimer::singleShot(0, this, &Batch::next);
}

QStringList inputPaths(int argc, char **argv)
{
    // Keep filenames such as "-style" out of Qt's option parser.
    QStringList paths;
    for (int i = 1; i < argc; ++i) {
        if (i == 1 && QByteArray(argv[i]) == "--") continue;
        paths << QFile::decodeName(argv[i]);
    }
    return paths;
}
