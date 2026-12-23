#include "ColorLegendExample.h"

#include <QCustomUi/QCtmApplication.h>

int main(int argc, char* argv[])
{
    QCtmApplication app(argc, argv);
    ColorLegendExample window;
    window.show();
    return app.exec();
}
