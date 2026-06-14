#include "MainWindow.h"
#include "W3xParser.h"

#include <QCheckBox>
#include <QColor>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWidget>

namespace gui {

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("W3X → W3D Converter");

    auto* central = new QWidget(this);
    auto* root = new QVBoxLayout(central);

    auto* load = new QPushButton("Load W3X Files…", central);
    root->addWidget(load);

    skeletonLabel_ = new QLabel("No skeleton loaded.", central);
    root->addWidget(skeletonLabel_);

    auto* animGroup = new QGroupBox("Animations", central);
    auto* animLayout = new QVBoxLayout(animGroup);
    animList_ = new QListWidget(animGroup);
    animLayout->addWidget(animList_);
    root->addWidget(animGroup, 1);

    auto* outGroup = new QGroupBox("Output", central);
    auto* form = new QFormLayout(outGroup);

    baseNameEdit_ = new QLineEdit(outGroup);
    baseNameEdit_->setPlaceholderText("(keep original base name)");
    form->addRow("Base name:", baseNameEdit_);

    auto* dirRow = new QHBoxLayout();
    outputDirEdit_ = new QLineEdit(outGroup);
    auto* browse = new QPushButton("Browse…", outGroup);
    dirRow->addWidget(outputDirEdit_, 1);
    dirRow->addWidget(browse);
    form->addRow("Output folder:", dirRow);

    auto* scaleRow = new QHBoxLayout();
    scaleCheck_ = new QCheckBox("Scale bones && translations", outGroup);
    scaleSpin_ = new QDoubleSpinBox(outGroup);
    scaleSpin_->setDecimals(4);
    scaleSpin_->setRange(0.0001, 100000.0);
    scaleSpin_->setValue(1.0);
    scaleSpin_->setSingleStep(0.1);
    scaleSpin_->setEnabled(false);
    scaleRow->addWidget(scaleCheck_);
    scaleRow->addWidget(scaleSpin_);
    scaleRow->addStretch(1);
    form->addRow("Scale factor:", scaleRow);
    root->addWidget(outGroup);

    warningLabel_ = new QLabel(central);
    warningLabel_->setStyleSheet("color: #b00020;");
    warningLabel_->setWordWrap(true);
    warningLabel_->hide();
    root->addWidget(warningLabel_);

    auto* buttons = new QHBoxLayout();
    convertButton_ = new QPushButton("Convert", central);
    convertButton_->setEnabled(false);
    buttons->addStretch(1);
    buttons->addWidget(convertButton_);
    root->addLayout(buttons);

    setCentralWidget(central);
    resize(560, 540);

    connect(load, &QPushButton::clicked, this, &MainWindow::onLoad);
    connect(browse, &QPushButton::clicked, this, &MainWindow::onBrowseOutput);
    connect(scaleCheck_, &QCheckBox::toggled, scaleSpin_, &QWidget::setEnabled);
    connect(baseNameEdit_, &QLineEdit::textChanged, this,
            &MainWindow::onBaseNameChanged);
    connect(convertButton_, &QPushButton::clicked, this, &MainWindow::onConvert);
}

void MainWindow::onLoad() {
    QStringList paths = QFileDialog::getOpenFileNames(
        this, "Load W3X files (skeleton + animations)", QString(),
        "W3X files (*.w3x);;All files (*.*)");
    if (!paths.isEmpty())
        loadFiles(paths);
}

void MainWindow::loadFiles(const QStringList& paths) {
    converter_ = w3x::Converter();
    defaultBase_.clear();
    QStringList errors;
    int skeletons = 0;

    for (const QString& path : paths) {
        w3x::ParseResult r = w3x::parseW3x(path.toStdString());
        QString fname = QFileInfo(path).fileName();
        if (!r.ok) {
            errors << QString("%1: %2").arg(fname,
                                            QString::fromStdString(r.error));
            continue;
        }
        if (r.kind == w3x::AssetKind::Hierarchy) {
            ++skeletons;
            converter_.setSkeleton(r.hierarchy, r.hierarchy.id);
        } else if (r.kind == w3x::AssetKind::Animation) {
            converter_.addAnimation(r.animation);
        }
    }

    if (converter_.hasSkeleton()) {
        // Default base = common base of the skeleton id (before the _SKL suffix).
        for (const w3x::NamePlan& p : converter_.plan()) {
            if (p.isSkeleton) {
                defaultBase_ = QString::fromStdString(w3x::baseOf(p.sourceId));
                break;
            }
        }
    }

    // Default the output folder to the first source file's directory.
    if (!paths.isEmpty() && outputDirEdit_->text().isEmpty())
        outputDirEdit_->setText(QFileInfo(paths.front()).absolutePath());

    if (skeletons == 0)
        errors << "No skeleton file (*_SKL.w3x / W3DHierarchy) was loaded.";
    else if (skeletons > 1)
        errors << QString("%1 skeletons loaded; only the last is used.")
                      .arg(skeletons);

    if (!errors.isEmpty())
        QMessageBox::warning(this, "Load warnings", errors.join('\n'));

    refreshView();
}

void MainWindow::onBrowseOutput() {
    QString dir = QFileDialog::getExistingDirectory(
        this, "Choose output folder", outputDirEdit_->text());
    if (!dir.isEmpty())
        outputDirEdit_->setText(dir);
}

void MainWindow::onBaseNameChanged() { refreshView(); }

void MainWindow::refreshView() {
    const std::string base = baseNameEdit_->text().trimmed().toStdString();
    converter_.setOutputBaseName(base);

    std::vector<w3x::NamePlan> plan = converter_.plan();

    // Skeleton summary.
    bool haveSkel = false;
    for (const auto& p : plan) {
        if (p.isSkeleton) {
            haveSkel = true;
            QString text = QString("Skeleton: %1  →  %2")
                               .arg(QString::fromStdString(p.sourceId),
                                    QString::fromStdString(p.fileName));
            if (p.tooLong)
                text += "  ⚠ name too long";
            skeletonLabel_->setText(text);
            skeletonLabel_->setStyleSheet(p.tooLong ? "color: #b00020;" : "");
            break;
        }
    }
    if (!haveSkel) {
        skeletonLabel_->setText("No skeleton loaded.");
        skeletonLabel_->setStyleSheet("");
    }

    // Animation list with output-name preview.
    animList_->clear();
    int tooLongTotal = 0;
    for (const auto& p : plan) {
        if (p.tooLong)
            ++tooLongTotal;
        if (p.isSkeleton)
            continue;
        QString text = QString("%1  →  %2")
                           .arg(QString::fromStdString(p.sourceId),
                                QString::fromStdString(p.fileName));
        auto* item = new QListWidgetItem(text, animList_);
        if (p.tooLong) {
            item->setForeground(QColor("#b00020"));
            item->setText(text + "   ⚠ > 15 chars");
        }
    }

    // Warning banner.
    if (tooLongTotal > 0) {
        warningLabel_->setText(
            QString("⚠ %1 output name(s) exceed 15 characters and are NOT valid "
                    "for Generals W3D. Shorten the base name.")
                .arg(tooLongTotal));
        warningLabel_->show();
    } else {
        warningLabel_->hide();
    }

    if (baseNameEdit_->text().isEmpty() && !defaultBase_.isEmpty()) {
        // Show the inherited base as a hint without forcing it into the model.
        baseNameEdit_->setPlaceholderText(
            QString("(keep original: %1)").arg(defaultBase_));
    }

    convertButton_->setEnabled(haveSkel && !converter_.anyNameTooLong());
}

void MainWindow::onConvert() {
    QString outDir = outputDirEdit_->text().trimmed();
    if (outDir.isEmpty()) {
        QMessageBox::warning(this, "Convert", "Choose an output folder first.");
        return;
    }
    if (converter_.anyNameTooLong()) {
        QMessageBox::warning(this, "Convert",
                             "Some output names exceed 15 characters. Shorten "
                             "the base name before converting.");
        return;
    }

    converter_.setOutputDir(outDir.toStdString());
    converter_.setScale(scaleCheck_->isChecked(),
                        float(scaleSpin_->value()));
    std::vector<std::string> written;
    std::string error;
    if (!converter_.convert(written, error)) {
        QMessageBox::critical(this, "Convert failed",
                              QString::fromStdString(error));
        return;
    }

    QMessageBox::information(
        this, "Convert",
        QString("Wrote %1 file(s) to:\n%2").arg(written.size()).arg(outDir));
}

} // namespace gui
