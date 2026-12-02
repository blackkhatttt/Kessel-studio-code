#include "editor_window.hpp"
#include <QApplication>
#include <QFont>
int main(int argc, char* argv[]) {
    QApplication application(argc, argv);
    QApplication::setApplicationName("Kryon Studio");
    QApplication::setOrganizationName("Kryon");
    QApplication::setApplicationVersion("0.1.0");
    QFont font("Inter");
    if (!font.exactMatch()) font = QFont("Segoe UI");
    font.setPointSize(9);
    application.setFont(font);
    KryonStudio::EditorWindow window;
    window.show();
    return application.exec();
}
