#include "Window.h"

static void bold(QLabel &label)
{
    auto font = label.font();
    font.setBold(true);
    label.setFont(font);
}

Window::Window(QStringList paths, QString encoder)
    : batch(encoder), executable(encoder)
{
    setWindowTitle("qcwebp — Image to WebP Converter");
    setAcceptDrops(true);
    auto outer = new QVBoxLayout(this);
    outer->setContentsMargins(16, 16, 16, 16);
    outer->setSpacing(12);
    auto header = new QHBoxLayout;
    auto logo = new QLabel;
    logo->setPixmap(QIcon(":/data/logo.png").pixmap(72, 72));
    header->addWidget(logo);
    auto title = new QLabel("qcwebp");
    auto font = title->font();
    font.setPointSizeF(font.pointSizeF() * 1.65);
    font.setBold(true);
    title->setFont(font);
    auto text = new QVBoxLayout;
    text->setSpacing(0);
    text->addWidget(title);
    text->addWidget(new QLabel("Convert images to WebP using cwebp"));
    header->addLayout(text, 1);
    outer->addLayout(header);

    auto body = new QHBoxLayout;
    outer->addLayout(body, 1);
    auto left = new QVBoxLayout;
    body->addLayout(left, 5);
    bold(count);
    count.setBuddy(&files);
    auto fileHeader = new QHBoxLayout;
    fileHeader->addWidget(&count,1);
    fileHeader->addWidget(&clear);
    left->addLayout(fileHeader);
    clear.setToolTip("Remove all files from the list. Files on disk are unchanged.");
    connect(&clear,&QPushButton::clicked,this,&Window::clearList);
    files.setAccessibleName("Files to convert");
    files.setRootIsDecorated(false);
    files.setHeaderHidden(true);
    files.setColumnCount(3);
    files.setColumnHidden(2,true);
    files.setTextElideMode(Qt::ElideMiddle);
    files.header()->setStretchLastSection(false);
    files.header()->setSectionResizeMode(0, QHeaderView::Stretch);
    files.header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    files.header()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    left->addWidget(&files);
    body->addWidget(&options, 6);
    auto right = new QVBoxLayout(&options);
    right->setContentsMargins(0,0,0,0);
    auto dest = new QGroupBox("Destination");
    right->addWidget(dest);
    auto grid = new QGridLayout(dest);
    QStringList labels{"&Same directory (./)", "Subdirectory &here:", "Custom pa&th:"};
    for (int i = 0; i < labels.size(); ++i) {
        auto radio = new QRadioButton(labels[i]);
        modes.addButton(radio, i);
        grid->addWidget(radio,i,0,1,i == 0 ? 3 : 1);
    }
    sub.setPlaceholderText("WEBPs");
    custom.setPlaceholderText("./SUBNAME");
    sub.setAccessibleName("Subdirectory name");
    custom.setAccessibleName("Custom path");
    grid->addWidget(&sub,1,1,1,2);
    grid->addWidget(&custom,2,1);
    browse.setIcon(QIcon::fromTheme("folder-open", style()->standardIcon(QStyle::SP_DirOpenIcon)));
    browse.setToolTip("Choose directory");
    browse.setAccessibleName(browse.toolTip());
    grid->addWidget(&browse,2,2);
    grid->setColumnStretch(1,1);
    preview.setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    grid->addWidget(&preview,3,0,1,3);
    connect(&browse,&QToolButton::clicked,this,[this] {
        const auto start = batch.items.isEmpty() ? QDir::homePath()
                          : values().directory(batch.items.first().source);
        auto path = QFileDialog::getExistingDirectory(this,"Choose destination",start);
        if (!path.isEmpty()) custom.setText(path);
    });

    auto output = new QGroupBox("Output options");
    right->addWidget(output);
    auto form = new QFormLayout(output);
    form->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);
    prefix.setPlaceholderText("(none)");
    method.setRange(0,6);
    quality.setRange(0,100);
    overwrite.addItems({"No","Yes"});
    for (QWidget *field : QList<QWidget *>{&method,&quality,&overwrite})
        field->setMinimumWidth(fontMetrics().horizontalAdvance("00000000"));
    form->addRow("&Prefix:", &prefix);
    form->addRow("M&ethod (-m):", &method);
    form->addRow("&Quality (-q):", &quality);
    form->addRow("&Overwrite existing:", &overwrite);
    auto expand = new QToolButton;
    expand->setText("More opt&ions…");
    expand->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    expand->setArrowType(Qt::RightArrow);
    expand->setCheckable(true);
    expand->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
    outer->addWidget(expand);
    auto extras = new QGridLayout(&advanced);
    alpha.setRange(0,100);
    metadata.addItems(Options::metadataTypes);
    extras->addWidget(&lossless,0,0);
    extras->addWidget(&exact,0,1);
    extras->addWidget(&mt,1,0);
    extras->addWidget(&sharp,1,1);
    auto extraForm = new QFormLayout;
    extraForm->addRow("&Alpha quality:",&alpha);
    extraForm->addRow("Meta&data:",&metadata);
    extras->addLayout(extraForm,0,2,2,1);
    outer->addWidget(&advanced);
    advanced.hide();
    connect(expand,&QToolButton::toggled,this,[this,expand](bool open) {
        expand->setArrowType(open ? Qt::DownArrow : Qt::RightArrow);
        advanced.setVisible(open);
    });

    for (auto label : {&preview,&status,&notice}) label->setTextFormat(Qt::PlainText);
    for (auto label : {&notice,&status}) {
        label->setWordWrap(true);
        label->hide();
        outer->addWidget(label);
    }
    progress.hide();
    outer->addWidget(&progress);
    auto buttons = new QHBoxLayout;
    outer->addLayout(buttons);
    menu.setIcon(QIcon::fromTheme("application-menu"));
    auto actions = new QMenu(&menu);
    menu.setMenu(actions);
    actions->addAction("&Add files…",this,[this] {
        add(QFileDialog::getOpenFileNames(this,"Add files",{},
            "Images (*.png *.jpg *.jpeg *.PNG *.JPG *.JPEG)"));
    });
    actions->addAction("&Reset to defaults",this,[this] {
        if (QMessageBox::question(this,"Reset to defaults","Reset all settings to defaults?")
            == QMessageBox::Yes) {
            keepOpen.setChecked(false);
            apply({});
            values().save(settings);
        }
    });
    actions->addAction("A&bout",this,&Window::about);
    actions->addSeparator();
    actions->addAction("&Quit",this,&Window::close);
    buttons->addWidget(&menu);
    buttons->addWidget(&keepOpen);
    keepOpen.setToolTip("Clear the list after a successful batch and keep your conversion settings.");
    keepOpen.setChecked(settings.value("keepOpen",false).toBool());
    connect(&keepOpen,&QCheckBox::toggled,this,[this](bool enabled) {
        settings.setValue("keepOpen",enabled);
    });
    buttons->addStretch();
    convert.setDefault(true);
    convert.setIcon(QIcon::fromTheme("dialog-ok",style()->standardIcon(QStyle::SP_DialogOkButton)));
    cancel.setIcon(QIcon::fromTheme("dialog-cancel",style()->standardIcon(QStyle::SP_DialogCancelButton)));
    convert.setMinimumWidth(fontMetrics().horizontalAdvance("000000000000"));
    buttons->addWidget(&convert);
    buttons->addWidget(&cancel);

    connect(&modes,&QButtonGroup::idToggled,this,&Window::refresh);
    for (auto edit : {&sub,&custom,&prefix})
        connect(edit,&QLineEdit::textChanged,this,&Window::refresh);
    connect(&lossless,&QCheckBox::toggled,this,&Window::refresh);
    connect(&convert,&QPushButton::clicked,this,[this] {
        auto error = batch.start(values());
        status.show();
        if (!error.isEmpty()) {
            status.setText(error);
            return;
        }
        files.setColumnHidden(2,false);
        progress.setRange(0,batch.items.size());
        progress.setFormat("%v / %m");
        int completed = 0;
        for (const auto &item : batch.items) completed += item.state == Item::Converted;
        progress.setValue(completed);
        progress.show();
        for (int i=0; i<batch.items.size(); ++i) updateRow(i);
        refresh();
    });
    connect(&batch,&Batch::changed,this,[this](int row) {
        updateRow(row);
        const auto &item = batch.items.at(row);
        if (item.state == Item::Pending) {
            files.scrollToItem(files.topLevelItem(row));
            status.setText("Converting " + QFileInfo(item.source).fileName());
        } else {
            progress.setValue(progress.value() + 1);
        }
    });
    connect(&batch,&Batch::finished,this,[this](bool success,QString summary) {
        if (closing || (success && !keepOpen.isChecked())) {
            close();
            return;
        }
        progress.hide();
        if (success) {
            clearList();
            status.setText(summary);
            status.show();
            return;
        }
        for (int i=0; i<batch.items.size(); ++i) updateRow(i);
        status.setText(summary + ". See file tooltips for details.");
        convert.setText("&Retry unsuccessful");
        refresh();
    });
    connect(&cancel,&QPushButton::clicked,this,[this] {
        if (batch.running()) batch.cancel();
        else close();
    });
    resize(800,530);
    restoreGeometry(settings.value("geometry").toByteArray());
    apply(Options::load(settings));
    add(paths);
}

Options Window::values() const
{
    return {modes.checkedId(), sub.text(), custom.text(), prefix.text(), method.value(),
            quality.value(), overwrite.currentIndex() == 1, lossless.isChecked(), alpha.value(),
            exact.isChecked(), mt.isChecked(), sharp.isChecked(), metadata.currentText()};
}

void Window::apply(const Options &o)
{
    modes.button(o.mode)->setChecked(true);
    sub.setText(o.sub);
    custom.setText(o.custom);
    prefix.setText(o.prefix);
    method.setValue(o.method);
    quality.setValue(o.quality);
    overwrite.setCurrentIndex(o.overwrite);
    lossless.setChecked(o.lossless);
    alpha.setValue(o.alpha);
    exact.setChecked(o.exact);
    mt.setChecked(o.mt);
    sharp.setChecked(o.sharp);
    metadata.setCurrentText(o.metadata);
    refresh();
}

void Window::refresh()
{
    const auto o = values();
    sub.setEnabled(o.mode == Options::Sub);
    custom.setEnabled(o.mode == Options::Custom);
    browse.setEnabled(o.mode == Options::Custom);
    sharp.setEnabled(!o.lossless);
    quality.setToolTip(o.lossless ? "Lossless quality controls compression effort."
                                   : "Quality 100 is still lossy. Enable Lossless for lossless encoding.");
    QString path = o.error();
    if (path.isEmpty() && !batch.items.isEmpty()) {
        path = o.directory(batch.items.first().source);
        for (const auto &item : batch.items)
            if (o.directory(item.source) != path) {
                path = "Multiple destinations";
                break;
            }
    }
    preview.setToolTip(path);
    fitPreview();
    bool idle = !batch.running();
    options.setEnabled(idle);
    advanced.setEnabled(idle);
    menu.setEnabled(idle);
    clear.setEnabled(idle && !batch.items.isEmpty());
    convert.setEnabled(idle && !executable.isEmpty() && !batch.items.isEmpty() && o.error().isEmpty());
}

void Window::fitPreview()
{
    preview.setText(preview.fontMetrics().elidedText(preview.toolTip(),Qt::ElideMiddle,
                                                     preview.contentsRect().width()));
}

void Window::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    fitPreview();
}

void Window::dragEnterEvent(QDragEnterEvent *event)
{
    if (batch.running() || !(event->possibleActions() & Qt::CopyAction)) return;
    for (const auto &url : event->mimeData()->urls()) {
        if (url.isLocalFile() && url.host().isEmpty()) {
            event->setDropAction(Qt::CopyAction);
            event->accept();
            return;
        }
    }
}

void Window::dropEvent(QDropEvent *event)
{
    if (batch.running() || !(event->possibleActions() & Qt::CopyAction)) return;
    QStringList paths;
    for (const auto &url : event->mimeData()->urls())
        paths << url.toString(QUrl::FullyEncoded);
    if (paths.isEmpty()) return;
    add(paths);
    event->setDropAction(Qt::CopyAction);
    event->accept();
}

void Window::clearList()
{
    batch.items.clear();
    files.clear();
    files.setColumnHidden(2,true);
    convert.setText("&Convert");
    status.hide();
    add({});
}

void Window::add(QStringList paths)
{
    if (batch.items.isEmpty() && !paths.isEmpty()) status.hide();
    auto ignored = batch.add(paths);
    while (files.topLevelItemCount() < batch.items.size()) {
        const auto &item = batch.items.at(files.topLevelItemCount());
        QFileInfo info(item.source);
        auto entry = new QTreeWidgetItem(&files,{info.fileName(),locale().formattedDataSize(info.size())});
        entry->setIcon(0,QIcon::fromTheme("image-x-generic",windowIcon()));
        entry->setTextAlignment(1,Qt::AlignRight | Qt::AlignVCenter);
        entry->setToolTip(0,item.source);
    }
    count.setText(QString("&Files to convert (%1)").arg(batch.items.size()));
    QStringList messages;
    if (executable.isEmpty()) messages << "cwebp not found on PATH. Install the webp package.";
    if (!ignored.isEmpty()) messages << QString("Ignored %1 missing, nonlocal or unsupported input(s).").arg(ignored.size());
    if (batch.items.isEmpty()) messages << "Drop PNG or JPEG files here or choose Menu → Add files…";
    notice.setText(messages.join("\n"));
    notice.setToolTip(ignored.join("\n"));
    notice.setVisible(!messages.isEmpty());
    refresh();
}

void Window::updateRow(int row)
{
    const auto &item = batch.items.at(row);
    auto entry = files.topLevelItem(row);
    static const QStringList states{"","Converted","Skipped","Failed"};
    entry->setText(2,item.state == Item::Pending ? item.detail : states.at(item.state));
    for (int col=0; col<3; ++col)
        entry->setToolTip(col,item.source + "\n" + item.detail);
}

void Window::about()
{
    if (executable.isEmpty()) {
        QMessageBox::about(this,"About qcwebp","qcwebp " QCWEBP_VERSION "\ncwebp unavailable");
        return;
    }
    auto info = new QProcess(this);
    auto showVersion = [this,info] {
        QString version = QString::fromLocal8Bit(info->readAllStandardOutput()).section('\n',0,0);
        QMessageBox::about(this,"About qcwebp",QString("qcwebp %1\ncwebp %2\nQt platform: %3")
            .arg(QCWEBP_VERSION,version.isEmpty() ? "unavailable" : version,QApplication::platformName()));
        info->deleteLater();
    };
    connect(info,&QProcess::finished,this,showVersion);
    connect(info,&QProcess::errorOccurred,this,[showVersion](auto e) {
        if (e == QProcess::FailedToStart) showVersion();
    });
    info->start(executable,{"-version"});
}

void Window::closeEvent(QCloseEvent *event)
{
    if (batch.running()) {
        event->ignore();
        if (!closing && QMessageBox::question(this,"Cancel conversion","Cancel conversion and close?")
            == QMessageBox::Yes) {
            closing = true;
            if (batch.running()) batch.cancel();
            else close();
        }
        return;
    }
    values().save(settings);
    settings.setValue("geometry",saveGeometry());
    settings.sync();
    event->accept();
}
