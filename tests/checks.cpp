#include "Window.h"
#include <QtTest>
#include <unistd.h>

class Checks : public QObject {
    Q_OBJECT
    QTemporaryDir root;
    const QString encoder = QStandardPaths::findExecutable("cwebp");

    static QByteArray read(QString name) {
        QFile f(name);
        if (!f.open(QIODevice::ReadOnly)) return {};
        return f.readAll();
    }
    static void write(QString name, QByteArray bytes) {
        QFile f(name);
        QVERIFY(f.open(QIODevice::WriteOnly));
        QCOMPARE(f.write(bytes),bytes.size());
    }
    static void picture(QString path) {
        QImage image(12,12,QImage::Format_RGB32);
        image.fill(Qt::blue);
        QVERIFY(image.save(path));
    }
    static void run(Batch &batch, Options o = {}) {
        QSignalSpy done(&batch,&Batch::finished);
        QCOMPARE(batch.start(o),QString());
        QVERIFY(done.wait(5000));
        QVERIFY(QDir().entryList({".qcwebp-*"},QDir::Files|QDir::Hidden).isEmpty());
    }
    static QPushButton *button(Window &w, QString label) {
        for (auto b : w.findChildren<QPushButton*>())
            if (b->text().contains(label)) return b;
        return nullptr;
    }
private slots:
    void initTestCase() {
        QVERIFY(root.isValid());
        QVERIFY(!encoder.isEmpty());
        QCoreApplication::setOrganizationName("qcwebp-tests");
        QCoreApplication::setApplicationName("qcwebp-tests");
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat,QSettings::UserScope,root.path());
        QApplication::setQuitOnLastWindowClosed(false);
    }
    void init() {
        auto dir = root.filePath(QTest::currentTestFunction());
        QVERIFY(QDir().mkpath(dir));
        QVERIFY(QDir::setCurrent(dir));
        QSettings().clear();
    }
    void arguments() {
        picture("-ä space.v2.PNG");
        picture("b.jpeg");
        picture("c.jpg");
        picture("unselected.png");
        QByteArray args[]{"qcwebp","--","-ä space.v2.PNG","b.jpeg","c.jpg","./c.jpg",
                          "https://example.org/a.png","bad.gif"};
        char *argv[8];
        for (int i=0;i<8;++i) argv[i]=args[i].data();
        Batch batch(encoder);
        QCOMPARE(batch.add(inputPaths(8,argv)).size(),2);
        QCOMPARE(batch.items.size(),3);
        QVERIFY(QDir::isAbsolutePath(batch.items.first().source));
        QCOMPARE(Options().arguments("a","b"),QStringList({"-m","6","-q","100","a","-o","b"}));
        auto before=read("-ä space.v2.PNG");
        run(batch);
        QCOMPARE(read("-ä space.v2.PNG"),before);
        for (auto path : {"-ä space.v2.webp","b.webp","c.webp"})
            QCOMPARE(read(path).mid(8,4),"WEBP");
        QVERIFY(!QFile::exists("unselected.webp"));
    }
    void destinations() {
        QDir().mkpath("one/WEBPs");
        QDir().mkpath("two");
        picture("one/a.png");
        picture("two/a.jpg");
        Options o;
        o.mode=Options::Sub;
        o.sub="WEBPs";
        o.prefix="news_";
        Batch batch(encoder);
        batch.add({"one/a.png","two/a.jpg"});
        QVERIFY(!QFile::exists("two/WEBPs"));
        run(batch,o);
        QVERIFY(QFile::exists("one/WEBPs/news_a.webp"));
        QVERIFY(QFile::exists("two/WEBPs/news_a.webp"));
        o.sub="../abc";
        QVERIFY(!o.error().isEmpty());
        o.mode=Options::Custom;
        o.custom="./new/ü folder";
        Batch nested(encoder);
        nested.add({"one/a.png","two/a.jpg"});
        run(nested,o);
        QVERIFY(QFile::exists("two/new/ü folder/news_a.webp"));
        QVERIFY(QFile::exists("one/new/ü folder/news_a.webp"));
        o.custom=QDir().absoluteFilePath("shared");
        Batch shared(encoder);
        shared.add({"one/a.png","two/a.jpg"});
        QVERIFY(shared.start(o).contains("Duplicate"));
        QVERIFY(!QFile::exists("shared/news_a.webp"));
        shared.items.removeLast();
        run(shared,o);
        QVERIFY(QFile::exists("shared/news_a.webp"));
        o.prefix="bad/";
        QVERIFY(!o.error().isEmpty());
    }
    void overwrite() {
        picture("a.png");
        write("a.webp","old");
        Batch b(encoder);
        b.add({"a.png"});
        run(b);
        QCOMPARE(b.items.first().state,Item::Skipped);
        QCOMPARE(read("a.webp"),"old");
        Options o;
        o.overwrite=true;
        write("a.png","corrupt");
        run(b,o);
        QCOMPARE(b.items.first().state,Item::Failed);
        QCOMPARE(read("a.webp"),"old");
        picture("a.png");
        run(b,o);
        QCOMPARE(read("a.webp").mid(8,4),"WEBP");
    }
    void unsafe() {
        picture("a.png");
        Batch b(encoder);
        b.add({"a.png"});
        Options o;
        o.overwrite=true;
        QVERIFY(::link("a.png","a.webp")==0);
        QVERIFY(b.start(o).contains("original"));
        QFile::remove("a.webp");
        QVERIFY(::symlink("missing","a.webp")==0);
        QVERIFY(b.start(o).contains("symlink"));
        QFile::remove("a.webp");
        QDir().mkdir("a.webp");
        QVERIFY(b.start(o).contains("directory"));
        o.mode=Options::Custom;
        o.custom="/proc/qcwebp-impossible";
        QVERIFY(!b.start(o).isEmpty());
        QVERIFY(QDir().rmdir("a.webp"));
        QFile::remove("a.png");
        run(b);
        QCOMPARE(b.items.first().state,Item::Failed);
    }
    void unsuccessfulEncoder() {
        picture("a.png");
        write("a.webp","old");
        Options o;
        o.overwrite=true;
        for (auto program : {"/bin/true","/missing/qcwebp-test-encoder"}) {
            Batch b(program);
            b.add({"a.png"});
            run(b,o);
            QCOMPARE(b.items.first().state,Item::Failed);
            QCOMPARE(read("a.webp"),"old");
        }
    }
    void unwritableDirectory() {
        picture("a.png");
        Options o;
        o.mode=Options::Custom;
        o.custom="/proc";
        Batch b(encoder);
        b.add({"a.png"});
        run(b,o);
        QCOMPARE(b.items.first().state,Item::Failed);
        QVERIFY(!b.items.first().detail.isEmpty());
    }
    void race() {
        picture("a.png");
        write("fake","#!/bin/sh\nprintf other > a.webp\nprintf encoded > \"$7\"\n");
        QFile::setPermissions("fake",QFile::ReadOwner|QFile::ExeOwner);
        Batch b(QFileInfo("fake").absoluteFilePath());
        b.add({"a.png"});
        run(b);
        QCOMPARE(read("a.webp"),"other");
        QCOMPARE(b.items.first().state,Item::Skipped);
    }
    void cancel() {
        picture("a.png");
        picture("b.jpg");
        write("a.webp","old");
        write("fake","#!/bin/sh\ntrap '' TERM\nprintf partial > \"$7\"\ntouch ready\nexec sleep 10\n");
        QFile::setPermissions("fake",QFile::ReadOwner|QFile::ExeOwner);
        Batch b(QFileInfo("fake").absoluteFilePath());
        b.add({"a.png","b.jpg"});
        Options o;
        o.overwrite=true;
        QVERIFY(b.start(o).isEmpty());
        QTRY_VERIFY(QFile::exists("ready"));
        b.cancel();
        QTRY_VERIFY(!b.running());
        QCOMPARE(read("a.webp"),"old");
        QVERIFY(!QFile::exists("b.webp"));
        QVERIFY(QDir().entryList({".qcwebp-*"},QDir::Files|QDir::Hidden).isEmpty());
    }
    void persistence() {
        Options o{Options::Custom,"abc","./folder","p",2,43,true,true,12,true,true,true,"icc"};
        QSettings s;
        o.save(s);
        s.sync();
        {
            Window w({});
            w.show();
            w.close();
        }
        auto loaded=Options::load(QSettings());
        QCOMPARE(loaded.arguments("in","out"),o.arguments("in","out"));
        QVERIFY(!loaded.arguments("in","out").contains("-sharp_yuv"));
        QVERIFY(loaded.sharp && loaded.overwrite);
        QCOMPARE(loaded.mode,Options::Custom);
        QCOMPARE(loaded.custom,o.custom);
        QCOMPARE(loaded.sub,o.sub);
        QCOMPARE(loaded.prefix,o.prefix);
        QVERIFY(!s.value("geometry").toByteArray().isEmpty());
        s.setValue("quality",-20);
        QCOMPARE(Options::load(s).quality,100);
        Window w({});
        w.show();
        QTimer::singleShot(0,[] {
            auto box=qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            if (box) box->button(QMessageBox::Yes)->click();
        });
        w.findChild<QMenu*>()->actions().at(1)->trigger();
        w.close();
        loaded=Options::load(s);
        QCOMPARE(loaded.mode,Options::Same);
        QVERIFY(loaded.custom.isEmpty() && loaded.sub.isEmpty());
        QCOMPARE(loaded.arguments("a","b"),Options().arguments("a","b"));
    }
    void repeatedDrops() {
        QVERIFY(QDir().mkdir("other"));
        picture("a #1.png");
        picture("other/b.jpg");
        picture("next.png");
        Window w({});
        w.show();
        auto list=w.findChild<QTreeWidget*>();
        auto keep=w.findChild<QCheckBox*>(QString(),Qt::FindDirectChildrenOnly);
        QVERIFY(keep && !keep->isChecked());
        keep->click();
        auto drop=[&](QStringList names) {
            QMimeData data;
            QList<QUrl> urls;
            for (const auto &name : names)
                urls << QUrl::fromLocalFile(QFileInfo(name).absoluteFilePath());
            data.setUrls(urls);
            auto pos=list->mapTo(&w,list->rect().center());
            QDragEnterEvent enter(pos,Qt::CopyAction,&data,Qt::LeftButton,Qt::NoModifier);
            QApplication::sendEvent(&w,&enter);
            if (!enter.isAccepted()) return false;
            QDropEvent event(pos,Qt::CopyAction,&data,Qt::LeftButton,Qt::NoModifier);
            QApplication::sendEvent(&w,&event);
            return event.isAccepted();
        };
        QVERIFY(drop({"a #1.png"}));
        QVERIFY(drop({"a #1.png","other/b.jpg","missing.gif"}));
        QCOMPARE(list->topLevelItemCount(),2);
        auto convert=button(w,"Convert");
        auto clear=button(w,"Clear list");
        convert->click();
        QVERIFY(!clear->isEnabled());
        QVERIFY(!drop({"next.png"}));
        QTRY_COMPARE(list->topLevelItemCount(),0);
        QVERIFY(w.isVisible() && !convert->isEnabled() && list->isColumnHidden(2));
        QCOMPARE(read("a #1.webp").mid(8,4),"WEBP");
        QCOMPARE(read("other/b.webp").mid(8,4),"WEBP");
        QVERIFY(drop({"next.png"}));
        convert->click();
        QTRY_COMPARE(list->topLevelItemCount(),0);
        QCOMPARE(read("next.webp").mid(8,4),"WEBP");
        QVERIFY(drop({"next.png"}));
        convert->click();
        QTRY_VERIFY(button(w,"Retry"));
        QCOMPARE(list->topLevelItemCount(),1);
        clear->click();
        QCOMPARE(list->topLevelItemCount(),0);
        QVERIFY(button(w,"Convert") && !convert->isEnabled());
        QVERIFY(QFile::exists("next.png") && QFile::exists("next.webp"));
        w.close();
        Window reopened({});
        QVERIFY(reopened.findChild<QCheckBox*>(QString(),Qt::FindDirectChildrenOnly)->isChecked());
    }
    void windowRetry() {
        picture("good.png");
        write("bad.jpg","bad");
        Window missing({"good.png"},"");
        QVERIFY(!button(missing,"Convert")->isEnabled());
        Window w({"good.png","bad.jpg"});
        w.show();
        QCOMPARE(w.findChild<QTreeWidget*>()->topLevelItemCount(),2);
        button(w,"Convert")->click();
        QTRY_VERIFY(button(w,"Retry"));
        QVERIFY(w.isVisible());
        write("good.webp","keep");
        button(w,"Retry")->click();
        QTRY_VERIFY(button(w,"Retry")->isEnabled());
        QVERIFY(w.isVisible());
        QCOMPARE(read("good.webp"),"keep");
        picture("bad.jpg");
        button(w,"Retry")->click();
        QTRY_VERIFY(!w.isVisible());
        QCOMPARE(read("good.webp"),"keep");
        QCOMPARE(read("bad.webp").mid(8,4),"WEBP");
    }
};
QTEST_MAIN(Checks)
#include "checks.moc"
