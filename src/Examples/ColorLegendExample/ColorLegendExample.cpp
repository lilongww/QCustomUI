#include "ColorLegendExample.h"

#include <QCustomUi/QCtmColorLegend.h>

#include <QBrush>
#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QLinearGradient>
#include <QPen>
#include <QVBoxLayout>

#include <array>

ColorLegendExample::ColorLegendExample(QWidget* parent) : QCtmWindow(parent) { init(); }

ColorLegendExample::~ColorLegendExample() {}

void ColorLegendExample::init()
{
    auto layout = new QVBoxLayout(centralWidget());
    layout->addWidget(new QLabel(tr("Color legend with formatted values and orientation"), this));

    const QPen border(QColor(255, 255, 255, 180), 1);
    const auto addBlock = [&border](QCtmColorLegend* legend, const QString& text, double value, const QColor& color) {
        auto* block = new QCtmColorLegendBlock;
        legend->addBlock(block);
        block->setText(text)
            .setValue(value)
            .setDecimal(1)
            .setTextColor(Qt::white)
            .setTextBrush(QBrush(Qt::white))
            .setBrush(QBrush(color))
            .setBorderTop(border)
            .setBorderBottom(border)
            .setBorderLeft(border)
            .setBorderRight(border);
    };

    const auto createLegend = [&addBlock, this](Qt::Orientation orientation) {
        auto legend = new QCtmColorLegend(orientation, this);
        addBlock(legend, tr("Low"), 12.5, QColor(76, 175, 80));
        addBlock(legend, tr("Medium"), 37.8, QColor(255, 193, 7));
        addBlock(legend, tr("High"), 82.3, QColor(244, 67, 54));
        return legend;
    };

    layout->addWidget(createLegend(Qt::Horizontal));

    auto scale = new QCtmColorLegend(Qt::Vertical, this);
    scale->setFixedWidth(230);
    scale->setMinimumHeight(600);
    scale->setFont(QFont(font().family(), 12, QFont::DemiBold));
    const auto scaleFont = scale->font();

    const std::array values { 792.01, 791.65, 791.28, 790.92, 790.55, 790.19, 789.83, 789.46, 789.1, 788.73, 788.41 };
    const QPen dashedBorder(Qt::white, 2, Qt::DashLine);
    const QPen sideBorder(QColor(255, 255, 255, 220), 1);
    for (std::size_t i = 0; i < values.size(); ++i)
    {
        auto* block = new QCtmColorLegendBlock;
        scale->addBlock(block);
        block->setValue(values[i])
            .setDecimal(i == 8 ? 1 : 2)
            .setStretch(i == values.size() - 1 ? 2 : 1)
            .setValueFont(scaleFont)
            .setValueColor(Qt::white)
            .setBorderBottom(dashedBorder)
            .setBorderLeft(sideBorder)
            .setBorderRight(sideBorder);

        if (i == values.size() - 1)
        {
            block->setText(tr("Rejected")).setTextFont(scaleFont).setBrush(QBrush(QColor(105, 105, 105)));
        }
        else
        {
            const auto color = QColor::fromHsv(60 + static_cast<int>(i) * 23, 190, 225);
            QLinearGradient gradient(0, 0, 0, 1);
            gradient.setCoordinateMode(QGradient::ObjectBoundingMode);
            gradient.setColorAt(0, color.lighter(108));
            gradient.setColorAt(1, color.darker(110));
            block->setBrush(QBrush(gradient));
        }
    }

    auto scaleLayout = new QHBoxLayout;
    scaleLayout->addStretch();
    scaleLayout->addWidget(scale);
    scaleLayout->addStretch();
    layout->addLayout(scaleLayout);
    layout->addStretch();
    resize(520, 760);
}
