/*********************************************************************************
**                                                                              **
**  Copyright (C) 2019-2026 LiLong                                              **
**  This file is part of QCustomUi.                                             **
**                                                                              **
**  QCustomUi is free software: you can redistribute it and/or modify           **
**  it under the terms of the GNU Lesser General Public License as published by **
**  the Free Software Foundation, either version 3 of the License, or           **
**  (at your option) any later version.                                         **
**                                                                              **
**  QCustomUi is distributed in the hope that it will be useful,                **
**  but WITHOUT ANY WARRANTY; without even the implied warranty of              **
**  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the               **
**  GNU Lesser General Public License for more details.                         **
**                                                                              **
**  You should have received a copy of the GNU Lesser General Public License    **
**  along with QCustomUi.  If not, see <https://www.gnu.org/licenses/>.         **
**********************************************************************************/
#include "QCtmColorLegend.h"

#include <QFontMetricsF>
#include <QPaintEvent>
#include <QPainter>
#include <QStyle>
#include <QStyleOption>
#include <QTextOption>

#include <algorithm>
#include <cmath>
#include <functional>
#include <memory>
#include <optional>
#include <vector>

struct QCtmColorLegendBlock::Impl
{
    QString text;
    std::optional<double> value;
    QColor textColor { Qt::black };
    QBrush textBrush { Qt::black };
    QFont textFont;
    bool hasTextFont { false };
    QColor valueColor { Qt::black };
    QBrush valueBrush { Qt::black };
    QFont valueFont;
    bool hasValueFont { false };
    QBrush brush { Qt::NoBrush };
    int decimal { 2 };
    int stretch { 0 };
    QPen borderTop { Qt::NoPen };
    QPen borderBottom { Qt::NoPen };
    QPen borderLeft { Qt::NoPen };
    QPen borderRight { Qt::NoPen };
    std::function<void()> update;

    QSizeF minimumSize(const QFont& defaultFont, Qt::Orientation orientation) const
    {
        const auto valueText = value ? QString::number(*value, 'f', decimal) : QString();
        const QFontMetricsF textMetrics(hasTextFont ? textFont : defaultFont);
        const QFontMetricsF valueMetrics(hasValueFont ? valueFont : defaultFont);
        const auto width = std::max(textMetrics.horizontalAdvance(text), valueMetrics.horizontalAdvance(valueText));
        const auto hasText   = !text.isEmpty();
        const auto hasValue  = value.has_value();
        qreal height = 0;
        if (hasText && hasValue)
        {
            height = orientation == Qt::Vertical ? 2 * valueMetrics.height() + textMetrics.height()
                                                  : 2 * std::max(textMetrics.height(), valueMetrics.height());
        }
        else if (hasText)
            height = textMetrics.height();
        else if (hasValue)
            height = valueMetrics.height();

        const auto borderWidth = std::max({ borderTop.widthF(), borderBottom.widthF(), borderLeft.widthF(), borderRight.widthF() });
        const auto padding     = 2 * (borderWidth + 2);
        return QSizeF(width + padding, height + padding);
    }

    void changed()
    {
        if (update)
            update();
    }
};

struct QCtmColorLegend::Impl
{
    Qt::Orientation orientation { Qt::Horizontal };
    std::vector<std::unique_ptr<QCtmColorLegendBlock>> blocks;
};

QCtmColorLegend::QCtmColorLegend(Qt::Orientation orientation, QWidget* parent) : QWidget(parent), m_impl(std::make_unique<Impl>())
{
    m_impl->orientation = orientation;
    setAttribute(Qt::WA_StyledBackground);
}

QCtmColorLegend::~QCtmColorLegend() = default;

QCtmColorLegendBlock* QCtmColorLegend::addBlock()
{
    auto block        = std::make_unique<QCtmColorLegendBlock>();
    auto blockPointer = block.get();
    blockPointer->m_impl->update = [this] {
        updateGeometry();
        update();
    };
    m_impl->blocks.emplace_back(std::move(block));
    updateGeometry();
    update();
    return blockPointer;
}

void QCtmColorLegend::setOrientation(Qt::Orientation orientation)
{
    if (m_impl->orientation == orientation)
        return;
    m_impl->orientation = orientation;
    updateGeometry();
    update();
}

Qt::Orientation QCtmColorLegend::orientation() const { return m_impl->orientation; }

void QCtmColorLegend::paintEvent([[maybe_unused]] QPaintEvent* event)
{
    QPainter painter(this);
    QStyleOption option;
    option.initFrom(this);
    style()->drawPrimitive(QStyle::PE_Widget, &option, &painter, this);

    const auto count = m_impl->blocks.size();
    if (!count)
        return;

    const auto area = QRectF(contentsRect());
    std::vector<qreal> extents(count);
    qreal minimumExtent = 0;
    qreal totalStretch  = 0;
    for (std::size_t index = 0; index < count; ++index)
    {
        const auto& block  = *m_impl->blocks[index]->m_impl;
        const auto minimum = block.minimumSize(font(), m_impl->orientation);
        extents[index]     = m_impl->orientation == Qt::Horizontal ? minimum.width() : minimum.height();
        minimumExtent += extents[index];
        totalStretch += std::max(0, block.stretch);
    }
    const auto distributeEqually = totalStretch == 0;
    if (distributeEqually)
        totalStretch = count;
    const auto remaining = std::max<qreal>(0, (m_impl->orientation == Qt::Horizontal ? area.width() : area.height()) - minimumExtent);
    for (std::size_t index = 0; index < count; ++index)
    {
        const auto stretch = m_impl->blocks[index]->m_impl->stretch;
        extents[index] += remaining * (distributeEqually ? 1 : std::max(0, stretch)) / totalStretch;
    }

    QTextOption textOption;
    textOption.setAlignment(Qt::AlignCenter);

    qreal position = m_impl->orientation == Qt::Horizontal ? area.left() : area.top();
    for (std::size_t index = 0; index < count; ++index)
    {
        const auto& block = *m_impl->blocks[index]->m_impl;
        const auto rect = m_impl->orientation == Qt::Horizontal ? QRectF(position, area.top(), extents[index], area.height())
                                                               : QRectF(area.left(), position, area.width(), extents[index]);
        position += extents[index];

        painter.fillRect(rect, block.brush);

        const auto drawBorder = [&painter](const QPen& pen, const QLineF& line) {
            if (pen.style() != Qt::NoPen)
            {
                painter.setPen(pen);
                painter.drawLine(line);
            }
        };
        drawBorder(block.borderTop, QLineF(rect.topLeft(), rect.topRight()));
        drawBorder(block.borderBottom, QLineF(rect.bottomLeft(), rect.bottomRight()));
        drawBorder(block.borderLeft, QLineF(rect.topLeft(), rect.bottomLeft()));
        drawBorder(block.borderRight, QLineF(rect.topRight(), rect.bottomRight()));

        const auto borderWidth = std::max({ block.borderTop.widthF(), block.borderBottom.widthF(), block.borderLeft.widthF(), block.borderRight.widthF() });
        const auto textRect    = rect.adjusted(borderWidth + 2, borderWidth + 2, -borderWidth - 2, -borderWidth - 2);
        const QFontMetricsF valueMetrics(block.hasValueFont ? block.valueFont : font());
        if (m_impl->orientation == Qt::Vertical)
        {
            if (block.value)
            {
                auto valueRect = textRect;
                valueRect.setHeight(valueMetrics.height());
                auto valueOption = textOption;
                valueOption.setAlignment(Qt::AlignHCenter | Qt::AlignTop);
                painter.setFont(block.hasValueFont ? block.valueFont : font());
                painter.setPen(QPen(block.valueBrush, 1));
                painter.drawText(valueRect, QString::number(*block.value, 'f', block.decimal), valueOption);
            }
            if (!block.text.isEmpty())
            {
                painter.setFont(block.hasTextFont ? block.textFont : font());
                painter.setPen(QPen(block.textBrush, 1));
                painter.drawText(textRect, block.text, textOption);
            }
        }
        else
        {
            if (block.text.isEmpty())
            {
                if (block.value)
                {
                    painter.setFont(block.hasValueFont ? block.valueFont : font());
                    painter.setPen(QPen(block.valueBrush, 1));
                    painter.drawText(textRect, QString::number(*block.value, 'f', block.decimal), textOption);
                }
            }
            else if (!block.value)
            {
                painter.setFont(block.hasTextFont ? block.textFont : font());
                painter.setPen(QPen(block.textBrush, 1));
                painter.drawText(textRect, block.text, textOption);
            }
            else
            {
                const auto halfHeight = textRect.height() / 2;
                painter.setFont(block.hasTextFont ? block.textFont : font());
                painter.setPen(QPen(block.textBrush, 1));
                painter.drawText(QRectF(textRect.left(), textRect.top(), textRect.width(), halfHeight), block.text, textOption);
                painter.setFont(block.hasValueFont ? block.valueFont : font());
                painter.setPen(QPen(block.valueBrush, 1));
                painter.drawText(QRectF(textRect.left(), textRect.top() + halfHeight, textRect.width(), halfHeight),
                    QString::number(*block.value, 'f', block.decimal), textOption);
            }
        }
    }
}

QSize QCtmColorLegend::sizeHint() const
{
    qreal totalStretch = 0;
    for (const auto& block : m_impl->blocks)
        totalStretch += std::max(0, block->m_impl->stretch);
    if (totalStretch == 0)
        totalStretch = std::max<std::size_t>(1, m_impl->blocks.size());

    if (m_impl->orientation == Qt::Horizontal)
        return QSize(240, 48);
    return QSize(120, std::max(1, static_cast<int>(totalStretch)) * 48);
}

QSize QCtmColorLegend::minimumSizeHint() const
{
    if (m_impl->blocks.empty())
        return m_impl->orientation == Qt::Horizontal ? QSize(0, 32) : QSize(32, 0);

    QSizeF minimumSize;
    for (const auto& block : m_impl->blocks)
    {
        const auto blockSize = block->m_impl->minimumSize(font(), m_impl->orientation);
        if (m_impl->orientation == Qt::Horizontal)
        {
            minimumSize.rwidth() += blockSize.width();
            minimumSize.setHeight(std::max(minimumSize.height(), blockSize.height()));
        }
        else
        {
            minimumSize.setWidth(std::max(minimumSize.width(), blockSize.width()));
            minimumSize.rheight() += blockSize.height();
        }
    }
    const auto margins = contentsMargins();
    auto width         = std::max(minimumSize.width(), m_impl->orientation == Qt::Horizontal ? 0.0 : 32.0);
    auto height        = std::max(minimumSize.height(), m_impl->orientation == Qt::Horizontal ? 32.0 : 0.0);
    width += margins.left() + margins.right();
    height += margins.top() + margins.bottom();
    return QSize(static_cast<int>(std::ceil(width)), static_cast<int>(std::ceil(height)));
}

QCtmColorLegendBlock::QCtmColorLegendBlock() : m_impl(std::make_unique<Impl>()) {}

QCtmColorLegendBlock::~QCtmColorLegendBlock() = default;

QCtmColorLegendBlock& QCtmColorLegendBlock::setText(const QString& text)
{
    m_impl->text = text;
    m_impl->changed();
    return *this;
}

const QString& QCtmColorLegendBlock::text() const { return m_impl->text; }

QCtmColorLegendBlock& QCtmColorLegendBlock::setValue(double value)
{
    m_impl->value = value;
    m_impl->changed();
    return *this;
}

QCtmColorLegendBlock& QCtmColorLegendBlock::clearValue()
{
    m_impl->value.reset();
    m_impl->changed();
    return *this;
}

std::optional<double> QCtmColorLegendBlock::value() const { return m_impl->value; }

QCtmColorLegendBlock& QCtmColorLegendBlock::setTextColor(const QColor& color)
{
    m_impl->textColor = color;
    m_impl->textBrush = QBrush(color);
    m_impl->changed();
    return *this;
}

const QColor& QCtmColorLegendBlock::textColor() const { return m_impl->textColor; }

QCtmColorLegendBlock& QCtmColorLegendBlock::setTextBrush(const QBrush& brush)
{
    m_impl->textBrush = brush;
    m_impl->textColor = brush.color();
    m_impl->changed();
    return *this;
}

const QBrush& QCtmColorLegendBlock::textBrush() const { return m_impl->textBrush; }

QCtmColorLegendBlock& QCtmColorLegendBlock::setTextFont(const QFont& font)
{
    m_impl->textFont = font;
    m_impl->hasTextFont = true;
    m_impl->changed();
    return *this;
}

const QFont& QCtmColorLegendBlock::textFont() const { return m_impl->textFont; }

QCtmColorLegendBlock& QCtmColorLegendBlock::setValueColor(const QColor& color)
{
    m_impl->valueColor = color;
    m_impl->valueBrush = QBrush(color);
    m_impl->changed();
    return *this;
}

const QColor& QCtmColorLegendBlock::valueColor() const { return m_impl->valueColor; }

QCtmColorLegendBlock& QCtmColorLegendBlock::setValueBrush(const QBrush& brush)
{
    m_impl->valueBrush = brush;
    m_impl->valueColor = brush.color();
    m_impl->changed();
    return *this;
}

const QBrush& QCtmColorLegendBlock::valueBrush() const { return m_impl->valueBrush; }

QCtmColorLegendBlock& QCtmColorLegendBlock::setValueFont(const QFont& font)
{
    m_impl->valueFont = font;
    m_impl->hasValueFont = true;
    m_impl->changed();
    return *this;
}

const QFont& QCtmColorLegendBlock::valueFont() const { return m_impl->valueFont; }

QCtmColorLegendBlock& QCtmColorLegendBlock::setBrush(const QBrush& brush)
{
    m_impl->brush = brush;
    m_impl->changed();
    return *this;
}

const QBrush& QCtmColorLegendBlock::brush() const { return m_impl->brush; }

QCtmColorLegendBlock& QCtmColorLegendBlock::setDecimal(int decimal)
{
    m_impl->decimal = decimal;
    m_impl->changed();
    return *this;
}

int QCtmColorLegendBlock::decimal() const { return m_impl->decimal; }

QCtmColorLegendBlock& QCtmColorLegendBlock::setStretch(int stretch)
{
    m_impl->stretch = std::max(0, stretch);
    m_impl->changed();
    return *this;
}

int QCtmColorLegendBlock::stretch() const { return m_impl->stretch; }

QCtmColorLegendBlock& QCtmColorLegendBlock::setBorderTop(const QPen& pen)
{
    m_impl->borderTop = pen;
    m_impl->changed();
    return *this;
}

const QPen& QCtmColorLegendBlock::borderTop() const { return m_impl->borderTop; }

QCtmColorLegendBlock& QCtmColorLegendBlock::setBorderBottom(const QPen& pen)
{
    m_impl->borderBottom = pen;
    m_impl->changed();
    return *this;
}

const QPen& QCtmColorLegendBlock::borderBottom() const { return m_impl->borderBottom; }

QCtmColorLegendBlock& QCtmColorLegendBlock::setBorderLeft(const QPen& pen)
{
    m_impl->borderLeft = pen;
    m_impl->changed();
    return *this;
}

const QPen& QCtmColorLegendBlock::borderLeft() const { return m_impl->borderLeft; }

QCtmColorLegendBlock& QCtmColorLegendBlock::setBorderRight(const QPen& pen)
{
    m_impl->borderRight = pen;
    m_impl->changed();
    return *this;
}

const QPen& QCtmColorLegendBlock::borderRight() const { return m_impl->borderRight; }
