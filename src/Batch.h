#pragma once
#include "Options.h"
#include <QProcess>
#include <QTemporaryFile>
#include <QTimer>
#include <memory>

struct Item {
    QString source, target, detail;
    enum State { Pending, Converted, Skipped, Failed } state = Pending;
};

class Batch : public QObject {
    Q_OBJECT
public:
    explicit Batch(QString executable);
    QList<Item> items;
    QStringList add(QStringList paths);
    QString start(const Options &settings);
    void cancel();
    bool running() const { return active; }
signals:
    void changed(int row);
    void finished(bool success, QString summary);
private:
    QString program;
    Options options;
    QProcess process;
    QTimer killTimer;
    std::unique_ptr<QTemporaryFile> temp;
    int row = -1;
    bool active = false, cancelled = false;
    QString plan();
    void next();
    void complete(Item::State state, QString detail);
    void encoded(int code, QProcess::ExitStatus status);
};
QStringList inputPaths(int argc, char **argv);
