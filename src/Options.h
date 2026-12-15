#pragma once
#include <QSettings>

struct Options {
    enum Mode { Same, Sub, Custom };
    int mode = Same;
    QString sub, custom, prefix;
    int method = 6, quality = 100;
    bool overwrite = false, lossless = false;
    int alpha = 100;
    bool exact = false, mt = false, sharp = false;
    QString metadata = "none";
    static inline const QStringList metadataTypes{"none","all","exif","icc","xmp"};

    static Options load(const QSettings &);
    void save(QSettings &) const;
    QString error() const;
    QString directory(const QString &source) const;
    QStringList arguments(const QString &source, const QString &temp) const;
};
