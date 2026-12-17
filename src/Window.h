#pragma once
#include "Batch.h"
#include <QtWidgets>

class Window : public QWidget {
public:
    explicit Window(QStringList paths, QString encoder = QStandardPaths::findExecutable("cwebp"));
protected:
    void closeEvent(QCloseEvent *) override;
    void dragEnterEvent(QDragEnterEvent *) override;
    void dropEvent(QDropEvent *) override;
    void resizeEvent(QResizeEvent *) override;
private:
    QSettings settings;
    Batch batch;
    QString executable;
    bool closing = false;
    QWidget options, advanced;
    QTreeWidget files;
    QLabel count, preview, notice, status;
    QButtonGroup modes;
    QLineEdit sub, custom, prefix;
    QToolButton browse;
    QSpinBox method, quality, alpha;
    QComboBox overwrite, metadata;
    QCheckBox lossless{"&Lossless"}, exact{"Preserve transparent RGB"},
              mt{"Multithreading"}, sharp{"Sharp YUV"};
    QPushButton convert{"&Convert"}, cancel{"Cancel"}, menu{"&Menu"};
    QPushButton clear{"Clear list"};
    QCheckBox keepOpen{"&Keep open after conversion"};
    QProgressBar progress;

    Options values() const;
    void apply(const Options &o);
    void refresh();
    void fitPreview();
    void add(QStringList paths);
    void clearList();
    void updateRow(int row);
    void about();
};
