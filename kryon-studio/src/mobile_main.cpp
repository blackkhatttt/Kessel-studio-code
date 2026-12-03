#include "mobile_editor_widget.hpp"

#include <QApplication>
#include <QFont>

int main(int argc, char* argv[]) {
    QApplication application(argc, argv);
    QApplication::setApplicationName("Kryon Studio");
    QApplication::setOrganizationName("Kryon");
    QApplication::setApplicationVersion("0.2.0");

    QFont font;
    font.setPointSize(10);
    application.setFont(font);

    KryonStudio::MobileEditorWidget editor;
    editor.show();
    return application.exec();
}
