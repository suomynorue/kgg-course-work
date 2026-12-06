#include <QApplication>

#include "glview.h"
#include "krscene.h"

int main(int argc, char *argv[])
{
    GLView::setDefaultFormat();     // до создания QApplication
    QApplication a(argc, argv);

    GLView w(new KrScene);
    w.resize(1280, 800);
    w.show();
    return QApplication::exec();
}
