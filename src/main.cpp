#include "ui/MainWindow.h"

#include <QApplication>
#include <QStyleFactory>
#include <QSurfaceFormat>
#include <QSettings>
#include <QDir>
#include <QFileInfo>
#include <QDebug>

int main(int argc, char** argv) {
    // OCCT owns the GL rendering context in its native child HWND.
    QSurfaceFormat format;
    format.setRenderableType(QSurfaceFormat::OpenGL);
    format.setDepthBufferSize(24);
    format.setStencilBufferSize(8);
    QSurfaceFormat::setDefaultFormat(format);

    QApplication app(argc, argv);
    QApplication::setApplicationName("CADWorkbench");
    QApplication::setOrganizationName("CADWorkbenchProject");
    // Opt-in QA isolation only. Never redirect ordinary production settings.
    const auto qa=qEnvironmentVariable("CADWORKBENCH_QA_PROFILE");
    if(!qa.isEmpty()){
        const QFileInfo dir(qa), marker(QDir(qa).filePath(".cadworkbench-qa-profile"));
        if(!dir.isAbsolute()||!dir.isDir()||dir.isSymLink()||!marker.isFile()||marker.isSymLink()){
            qCritical("Invalid isolated CADWorkbench QA profile directory.");return 2;
        }
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat,QSettings::UserScope,dir.absoluteFilePath());
        QSettings::setPath(QSettings::IniFormat,QSettings::SystemScope,dir.absoluteFilePath());
    }
    app.setStyle(QStyleFactory::create("Fusion"));
    // Compact, neutral workbench styling: retain the user's system palette.
    app.setStyleSheet(R"CAD(
        QTabBar::tab { padding: 7px 16px; margin-right: 2px; }
        QTabBar::tab:selected { border-bottom: 2px solid palette(highlight); }
        QDockWidget::title { padding: 6px 7px; font-weight: 600; }
        QToolBar { spacing: 4px; padding: 3px; }
        QToolButton { padding: 3px; border-radius: 4px; }
        QToolButton:hover { background: palette(midlight); }
        QLineEdit#ModelBrowserFilter { padding: 7px; border: 1px solid palette(mid); border-radius: 4px; }
        QListWidget { alternate-background-color: palette(alternate-base); }
    )CAD");
    MainWindow window;
    window.show();
    return app.exec();
}
