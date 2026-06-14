// MainWindow.h — W3X -> W3D converter UI.
#pragma once

#include "Converter.h"

#include <QMainWindow>
#include <QStringList>

class QCheckBox;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;

namespace gui {

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

    // Load the given .w3x files (skeleton + animations). Public so the app can
    // pass files from the command line.
    void loadFiles(const QStringList& paths);

private slots:
    void onLoad();
    void onBrowseOutput();
    void onBaseNameChanged();
    void onConvert();

private:
    void refreshView(); // recompute the output-name preview + warnings

    w3x::Converter converter_;
    QString        defaultBase_;

    QLabel*      skeletonLabel_ = nullptr;
    QListWidget* animList_ = nullptr;
    QLineEdit*   baseNameEdit_ = nullptr;
    QLineEdit*   outputDirEdit_ = nullptr;
    QCheckBox*      scaleCheck_ = nullptr;
    QDoubleSpinBox* scaleSpin_ = nullptr;
    QLabel*      warningLabel_ = nullptr;
    QPushButton* convertButton_ = nullptr;
};

} // namespace gui
