#include "Options.h"
#include <QDir>
#include <QFileInfo>

static bool component(const QString &name)
{
    return !name.contains('/') && !name.contains('\\') && !name.contains(QChar::Null);
}

static bool validSub(const QString &name)
{
    return component(name) && !name.trimmed().isEmpty() && name != "." && name != "..";
}

Options Options::load(const QSettings &s)
{
    Options o;
    auto number = [&](QString key, int maximum, int fallback) {
        bool ok;
        int n = s.value(key).toString().toInt(&ok);
        return ok && n >= 0 && n <= maximum ? n : fallback;
    };
    auto flag = [&](QString key) {
        const auto v = s.value(key).toString();
        return v == "true" || v == "1";
    };
    o.sub = s.value("sub").toString();
    if (!validSub(o.sub)) o.sub.clear();
    o.custom = s.value("custom").toString();
    if (o.custom.contains(QChar::Null)) o.custom.clear();
    o.prefix = s.value("prefix").toString();
    if (!component(o.prefix)) o.prefix.clear();
    o.mode = number("mode", Custom, Same);
    o.method = number("method", 6, 6);
    o.quality = number("quality", 100, 100);
    o.alpha = number("alpha", 100, 100);
    o.overwrite = flag("overwrite");
    o.lossless = flag("lossless");
    o.exact = flag("exact");
    o.mt = flag("mt");
    o.sharp = flag("sharp");
    auto metadata = s.value("metadata").toString();
    if (metadataTypes.contains(metadata)) o.metadata = metadata;
    if (!o.error().isEmpty()) o.mode = Same;
    return o;
}

void Options::save(QSettings &s) const
{
    s.setValue("mode", mode);
    s.setValue("sub", sub);
    s.setValue("custom", custom);
    s.setValue("prefix", prefix);
    s.setValue("method", method);
    s.setValue("quality", quality);
    s.setValue("alpha", alpha);
    s.setValue("overwrite", overwrite);
    s.setValue("lossless", lossless);
    s.setValue("exact", exact);
    s.setValue("mt", mt);
    s.setValue("sharp", sharp);
    s.setValue("metadata", metadata);
}

QString Options::error() const
{
    if (!component(prefix)) return "Prefix cannot contain path separators or NUL.";
    if (mode == Sub && !validSub(sub)) return "Enter one folder name. Use Custom path for nested folders.";
    if (mode == Custom && (custom.trimmed().isEmpty() || custom.contains(QChar::Null)))
        return "Enter a valid custom path.";
    return {};
}

QString Options::directory(const QString &source) const
{
    const auto base = QFileInfo(source).absoluteDir();
    return QDir::cleanPath(base.absoluteFilePath(mode == Sub ? sub : mode == Custom ? custom : "."));
}

QStringList Options::arguments(const QString &source, const QString &temp) const
{
    QStringList a{"-m", QString::number(method), "-q", QString::number(quality)};
    if (lossless) a << "-lossless";
    if (alpha != 100) a << "-alpha_q" << QString::number(alpha);
    if (exact) a << "-exact";
    if (mt) a << "-mt";
    if (metadata != "none") a << "-metadata" << metadata;
    if (sharp && !lossless) a << "-sharp_yuv";
    return a << source << "-o" << temp;
}
