#pragma once

#include <QCustomUi/QCtmWindow.h>

class ColorLegendExample : public QCtmWindow
{
    Q_OBJECT

public:
    explicit ColorLegendExample(QWidget* parent = nullptr);
    ~ColorLegendExample();

private:
    void init();
};
