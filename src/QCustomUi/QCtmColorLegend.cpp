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
    QString valuePrefix;
    QString valueSuffix;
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
    QMetaObject::Connection destroyedConnection;

    QSizeF minimumSize(const QFont& defaultFont, Qt::Orientation orientation, const QString& valueText) const
    {
        const QFontMetricsF textMetrics(hasTextFont ? textFont : defaultFont);
        const QFontMetricsF valueMetrics(hasValueFont ? valueFont : defaultFont);
        const auto width    = std::max(textMetrics.horizontalAdvance(text), valueMetrics.horizontalAdvance(valueText));
        const auto hasText  = !text.isEmpty();
        const auto hasValue = value.has_value();
        qreal height        = 0;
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
    std::vector<QCtmColorLegendBlock*> blocks;
};

/*!
    \class      QCtmColorLegend
    \brief      用于显示一组颜色及其文本或数值信息的图例控件.
                控件按照指定方向排列色块，并根据控件尺寸和各色块的拉伸比例分配空间.
    \inherits   QWidget
    \ingroup    QCustomUi
    \inmodule   QCustomUi
    \inheaderfile QCtmColorLegend.h
    \sa         QCtmColorLegendBlock
*/

/*!
    \property   QCtmColorLegend::orientation
    \brief      获取或设置色块排列方向，默认为 Qt::Horizontal.
    \sa         setOrientation, orientation
*/

/*!
    \class      QCtmColorLegendBlock
    \brief      表示 QCtmColorLegend 中的一个颜色图例色块.
                色块可设置背景、文本、数值及其字体、画刷和边框；色块由 QCtmColorLegend 管理.
    \inherits   QObject
    \ingroup    QCustomUi
    \inmodule   QCustomUi
    \inheaderfile QCtmColorLegend.h
    \sa         QCtmColorLegend
*/

/*! \brief      构造水平排列且父窗口为 \a parent 的颜色图例. */
QCtmColorLegend::QCtmColorLegend(QWidget* parent) : QCtmColorLegend(Qt::Horizontal, parent)
{
}

/*!
    \brief      构造排列方向为 \a orientation 父窗口为 \a parent 的颜色图例.
*/
QCtmColorLegend::QCtmColorLegend(Qt::Orientation orientation, QWidget* parent) : QWidget(parent), m_impl(std::make_unique<Impl>())
{
    m_impl->orientation = orientation;
    setAttribute(Qt::WA_StyledBackground);
}

/*! \brief      销毁颜色图例及其持有的所有色块. */
QCtmColorLegend::~QCtmColorLegend()
{
    for (auto* block : m_impl->blocks)
    {
        QObject::disconnect(block->m_impl->destroyedConnection);
        delete block;
    }
}

/*!
    \brief      清空并销毁所有色块.
    \sa         removeBlock
*/
void QCtmColorLegend::clear()
{
    for (auto* block : m_impl->blocks)
    {
        QObject::disconnect(block->m_impl->destroyedConnection);
        delete block;
    }
    m_impl->blocks.clear();
    updateGeometry();
    update();
}

/*!
    \brief      返回色块数量.
    \sa         block, addBlock, insertBlock
*/
int QCtmColorLegend::count() const
{
    return static_cast<int>(m_impl->blocks.size());
}

/*!
    \brief      返回色块 \a block 的序号，不存在时返回 -1.
    \sa         block
*/
int QCtmColorLegend::indexOf(QCtmColorLegendBlock* block) const
{
    const auto it = std::find_if(m_impl->blocks.cbegin(),
                                 m_impl->blocks.cend(),
                                 [block](const auto& item)
                                 {
                                     return item == block;
                                 });
    return it == m_impl->blocks.cend() ? -1 : static_cast<int>(std::distance(m_impl->blocks.cbegin(), it));
}

/*!
    \brief      返回第 \a index 个色块，索引无效时返回 nullptr.
    \sa         indexOf, blockAt
*/
QCtmColorLegendBlock* QCtmColorLegend::block(int index) const
{
    if (index < 0 || index >= count())
        return nullptr;
    return m_impl->blocks[static_cast<std::size_t>(index)];
}

/*!
    \brief      返回控件内像素坐标 \a position 所在的色块，未命中时返回 nullptr.
    \sa         block
*/
QCtmColorLegendBlock* QCtmColorLegend::blockAt(const QPoint& position) const
{
    const auto count = m_impl->blocks.size();
    if (!count)
        return nullptr;

    const QRectF area(contentsRect());
    if (!area.contains(QPointF(position)))
        return nullptr;

    std::vector<qreal> extents(count);
    qreal minimumExtent = 0;
    qreal totalStretch  = 0;
    for (std::size_t index = 0; index < count; ++index)
    {
        const auto& blockObject = *m_impl->blocks[index];
        const auto& block       = *blockObject.m_impl;
        const auto minimum      = block.minimumSize(font(), m_impl->orientation, blockObject.formattedValue());
        extents[index]          = m_impl->orientation == Qt::Horizontal ? minimum.width() : minimum.height();
        minimumExtent += extents[index];
        totalStretch += std::max(0, block.stretch);
    }
    const auto distributeEqually = totalStretch == 0;
    if (distributeEqually)
        totalStretch = count;
    const auto availableExtent = m_impl->orientation == Qt::Horizontal ? area.width() : area.height();
    const auto remaining       = std::max<qreal>(0, availableExtent - minimumExtent);
    for (std::size_t index = 0; index < count; ++index)
    {
        const auto stretch = m_impl->blocks[index]->m_impl->stretch;
        extents[index] += remaining * (distributeEqually ? 1 : std::max(0, stretch)) / totalStretch;
    }

    const auto coordinate = m_impl->orientation == Qt::Horizontal ? position.x() : position.y();
    auto start            = m_impl->orientation == Qt::Horizontal ? area.left() : area.top();
    for (std::size_t index = 0; index < count; ++index)
    {
        if (coordinate >= start && (coordinate < start + extents[index] || index + 1 == count))
            return m_impl->blocks[index];
        start += extents[index];
    }
    return nullptr;
}

/*!
    \brief      移除并销毁色块 \a block.
    \sa         clear, addBlock, insertBlock
*/
void QCtmColorLegend::removeBlock(QCtmColorLegendBlock* block)
{
    const auto it = std::find_if(m_impl->blocks.begin(),
                                 m_impl->blocks.end(),
                                 [block](const auto& item)
                                 {
                                     return item == block;
                                 });
    if (it == m_impl->blocks.end())
        return;
    QObject::disconnect(block->m_impl->destroyedConnection);
    m_impl->blocks.erase(it);
    delete block;
    updateGeometry();
    update();
}

/*!
    \brief      在 \a index 位置插入由调用者创建的色块 \a block.
                索引小于零时插入到开头，索引大于色块数量时插入到末尾.
                成功插入后，色块由当前图例管理；空指针、重复色块或由其他图例管理的色块会被忽略.
    \sa         addBlock, removeBlock
*/
void QCtmColorLegend::insertBlock(int index, QCtmColorLegendBlock* block)
{
    if (!block || indexOf(block) >= 0)
        return;

    if (auto* owner = qobject_cast<QCtmColorLegend*>(block->parent()); owner && owner != this)
        return;

    block->setParent(this);
    block->m_impl->update = [this]
    {
        updateGeometry();
        update();
    };
    const auto position = std::clamp(index, 0, count());
    m_impl->blocks.insert(m_impl->blocks.begin() + position, block);
    block->m_impl->destroyedConnection = QObject::connect(block,
                                                          &QObject::destroyed,
                                                          this,
                                                          [this, block]
                                                          {
                                                              const auto it =
                                                                  std::find(m_impl->blocks.begin(), m_impl->blocks.end(), block);
                                                              if (it == m_impl->blocks.end())
                                                                  return;
                                                              m_impl->blocks.erase(it);
                                                              updateGeometry();
                                                              update();
                                                          });
    updateGeometry();
    update();
}

/*!
    \fn         template<typename T> T* QCtmColorLegend::insertBlock(int index)
    \brief      创建类型为 \c T 的色块并插入指定位置 \a index, 返回新色块指针.
                \c T 必须是可默认构造的 QCtmColorLegendBlock 子类.
*/

/*!
    \brief      在末尾添加由调用者创建的色块 \a block.
    \sa         insertBlock, removeBlock
*/
void QCtmColorLegend::addBlock(QCtmColorLegendBlock* block)
{
    insertBlock(count(), block);
}

/*!
    \fn         template<typename T> T* QCtmColorLegend::addBlock()
    \brief      创建类型为 \c T 的色块并添加到末尾，返回新色块指针.
                \c T 必须是可默认构造的 QCtmColorLegendBlock 子类.
*/

/*!
    \brief      设置色块排列方向为 \a orientation.
    \sa         orientation
*/
void QCtmColorLegend::setOrientation(Qt::Orientation orientation)
{
    if (m_impl->orientation == orientation)
        return;
    m_impl->orientation = orientation;
    updateGeometry();
    update();
}

/*! \brief      返回色块排列方向.
    \sa         setOrientation
*/
Qt::Orientation QCtmColorLegend::orientation() const
{
    return m_impl->orientation;
}

/*!
    \reimp
 */
void QCtmColorLegend::paintEvent([[maybe_unused]] QPaintEvent*)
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
        const auto& blockObject = *m_impl->blocks[index];
        const auto& block       = *blockObject.m_impl;
        const auto minimum      = block.minimumSize(font(), m_impl->orientation, blockObject.formattedValue());
        extents[index]          = m_impl->orientation == Qt::Horizontal ? minimum.width() : minimum.height();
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
        const auto& blockObject = *m_impl->blocks[index];
        const auto& block       = *blockObject.m_impl;
        const auto rect         = m_impl->orientation == Qt::Horizontal ? QRectF(position, area.top(), extents[index], area.height())
                                                                        : QRectF(area.left(), position, area.width(), extents[index]);
        position += extents[index];

        painter.fillRect(rect, block.brush);

        const auto drawBorder = [&painter](const QPen& pen, const QLineF& line)
        {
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

        const auto borderWidth =
            std::max({ block.borderTop.widthF(), block.borderBottom.widthF(), block.borderLeft.widthF(), block.borderRight.widthF() });
        const auto textRect = rect.adjusted(borderWidth + 2, borderWidth + 2, -borderWidth - 2, -borderWidth - 2);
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
                painter.drawText(valueRect, blockObject.formattedValue(), valueOption);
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
                    painter.drawText(textRect, blockObject.formattedValue(), textOption);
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
                                 blockObject.formattedValue(),
                                 textOption);
            }
        }
    }
}

/*! \brief      返回颜色图例的推荐尺寸. */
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

/*! \brief      返回满足色块内容所需的最小尺寸. */
QSize QCtmColorLegend::minimumSizeHint() const
{
    if (m_impl->blocks.empty())
        return m_impl->orientation == Qt::Horizontal ? QSize(0, 32) : QSize(32, 0);

    QSizeF minimumSize;
    for (const auto& block : m_impl->blocks)
    {
        const auto blockSize = block->m_impl->minimumSize(font(), m_impl->orientation, block->formattedValue());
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

/*! \brief      构造默认配置且父对象为 \a parent 的颜色图例色块. */
QCtmColorLegendBlock::QCtmColorLegendBlock(QObject* parent) : QObject(parent), m_impl(std::make_unique<Impl>())
{
}

/*! \brief      销毁颜色图例色块. */
QCtmColorLegendBlock::~QCtmColorLegendBlock() = default;

/*!
    \brief      将数值 \a value 转换为文本.
                子类可以重写此函数以自定义数值显示格式.
    \sa         setDecimal, decimal
*/
QString QCtmColorLegendBlock::textFromValue(double value) const
{
    return QString::number(value, 'f', m_impl->decimal);
}

QString QCtmColorLegendBlock::formattedValue() const
{
    if (!m_impl->value)
        return {};
    return m_impl->valuePrefix + textFromValue(*m_impl->value) + m_impl->valueSuffix;
}

/*!
    \brief      设置色块要显示的文本 \a text.
                该函数返回当前色块，以便链式调用.
    \sa         text
*/
QCtmColorLegendBlock& QCtmColorLegendBlock::setText(const QString& text)
{
    m_impl->text = text;
    m_impl->changed();
    return *this;
}

/*! \brief      返回色块文本.
    \sa         setText
*/
const QString& QCtmColorLegendBlock::text() const
{
    return m_impl->text;
}

/*!
    \brief      设置色块要显示的数值 \a value.
                该函数返回当前色块，以便链式调用.
    \sa         value, clearValue
*/
QCtmColorLegendBlock& QCtmColorLegendBlock::setValue(double value)
{
    m_impl->value = value;
    m_impl->changed();
    return *this;
}

/*!
    \brief      清除色块数值.
                该函数返回当前色块，以便链式调用.
    \sa         setValue, value
*/
QCtmColorLegendBlock& QCtmColorLegendBlock::clearValue()
{
    m_impl->value.reset();
    m_impl->changed();
    return *this;
}

/*! \brief      返回色块数值；未设置时返回空值.
    \sa         setValue, clearValue
*/
std::optional<double> QCtmColorLegendBlock::value() const
{
    return m_impl->value;
}

/*!
    \brief      设置色块数值的前缀为 \a prefix.
                该函数返回当前色块，以便链式调用.
    \sa         valuePrefix, setValueSuffix
*/
QCtmColorLegendBlock& QCtmColorLegendBlock::setValuePrefix(const QString& prefix)
{
    m_impl->valuePrefix = prefix;
    m_impl->changed();
    return *this;
}

/*! \brief      返回色块数值的前缀.
    \sa         setValuePrefix
*/
const QString& QCtmColorLegendBlock::valuePrefix() const
{
    return m_impl->valuePrefix;
}

/*!
    \brief      设置色块数值的后缀为 \a suffix.
                该函数返回当前色块，以便链式调用.
    \sa         valueSuffix, setValuePrefix
*/
QCtmColorLegendBlock& QCtmColorLegendBlock::setValueSuffix(const QString& suffix)
{
    m_impl->valueSuffix = suffix;
    m_impl->changed();
    return *this;
}

/*! \brief      返回色块数值的后缀.
    \sa         setValueSuffix
*/
const QString& QCtmColorLegendBlock::valueSuffix() const
{
    return m_impl->valueSuffix;
}

/*!
    \brief      设置文本颜色和画刷，颜色由 \a color 指定.
                该函数返回当前色块，以便链式调用.
    \sa         textColor, setTextBrush
*/
QCtmColorLegendBlock& QCtmColorLegendBlock::setTextColor(const QColor& color)
{
    m_impl->textColor = color;
    m_impl->textBrush = QBrush(color);
    m_impl->changed();
    return *this;
}

/*! \brief      返回文本颜色.
    \sa         setTextColor, textBrush
*/
const QColor& QCtmColorLegendBlock::textColor() const
{
    return m_impl->textColor;
}

/*!
    \brief      设置文本画刷为 \a brush.
                该函数返回当前色块，以便链式调用.
    \sa         textBrush, setTextColor
*/
QCtmColorLegendBlock& QCtmColorLegendBlock::setTextBrush(const QBrush& brush)
{
    m_impl->textBrush = brush;
    m_impl->textColor = brush.color();
    m_impl->changed();
    return *this;
}

/*! \brief      返回文本画刷.
    \sa         setTextBrush, textColor
*/
const QBrush& QCtmColorLegendBlock::textBrush() const
{
    return m_impl->textBrush;
}

/*!
    \brief      设置文本字体为 \a font.
                该函数返回当前色块，以便链式调用.
    \sa         textFont
*/
QCtmColorLegendBlock& QCtmColorLegendBlock::setTextFont(const QFont& font)
{
    m_impl->textFont    = font;
    m_impl->hasTextFont = true;
    m_impl->changed();
    return *this;
}

/*! \brief      返回设置的文本字体.
    \sa         setTextFont
*/
const QFont& QCtmColorLegendBlock::textFont() const
{
    return m_impl->textFont;
}

/*!
    \brief      设置数值颜色和画刷，颜色由 \a color 指定.
                该函数返回当前色块，以便链式调用.
    \sa         valueColor, setValueBrush
*/
QCtmColorLegendBlock& QCtmColorLegendBlock::setValueColor(const QColor& color)
{
    m_impl->valueColor = color;
    m_impl->valueBrush = QBrush(color);
    m_impl->changed();
    return *this;
}

/*! \brief      返回数值颜色.
    \sa         setValueColor, valueBrush
*/
const QColor& QCtmColorLegendBlock::valueColor() const
{
    return m_impl->valueColor;
}

/*!
    \brief      设置数值画刷为 \a brush.
                该函数返回当前色块，以便链式调用.
    \sa         valueBrush, setValueColor
*/
QCtmColorLegendBlock& QCtmColorLegendBlock::setValueBrush(const QBrush& brush)
{
    m_impl->valueBrush = brush;
    m_impl->valueColor = brush.color();
    m_impl->changed();
    return *this;
}

/*! \brief      返回数值画刷.
    \sa         setValueBrush, valueColor
*/
const QBrush& QCtmColorLegendBlock::valueBrush() const
{
    return m_impl->valueBrush;
}

/*!
    \brief      设置数值字体为 \a font.
                该函数返回当前色块，以便链式调用.
    \sa         valueFont
*/
QCtmColorLegendBlock& QCtmColorLegendBlock::setValueFont(const QFont& font)
{
    m_impl->valueFont    = font;
    m_impl->hasValueFont = true;
    m_impl->changed();
    return *this;
}

/*! \brief      返回设置的数值字体.
    \sa         setValueFont
*/
const QFont& QCtmColorLegendBlock::valueFont() const
{
    return m_impl->valueFont;
}

/*!
    \brief      设置色块背景画刷为 \a brush.
                该函数返回当前色块，以便链式调用.
    \sa         brush
*/
QCtmColorLegendBlock& QCtmColorLegendBlock::setBrush(const QBrush& brush)
{
    m_impl->brush = brush;
    m_impl->changed();
    return *this;
}

/*! \brief      返回色块背景画刷.
    \sa         setBrush
*/
const QBrush& QCtmColorLegendBlock::brush() const
{
    return m_impl->brush;
}

/*!
    \brief      设置数值显示的小数位数为 \a decimal.
                该函数返回当前色块，以便链式调用.
    \sa         decimal, setValue
*/
QCtmColorLegendBlock& QCtmColorLegendBlock::setDecimal(int decimal)
{
    m_impl->decimal = decimal;
    m_impl->changed();
    return *this;
}

/*! \brief      返回数值显示的小数位数.
    \sa         setDecimal
*/
int QCtmColorLegendBlock::decimal() const
{
    return m_impl->decimal;
}

/*!
    \brief      设置色块拉伸比例，负数按零处理；比例由 \a stretch 指定.
                该函数返回当前色块，以便链式调用.
    \sa         stretch
*/
QCtmColorLegendBlock& QCtmColorLegendBlock::setStretch(int stretch)
{
    m_impl->stretch = std::max(0, stretch);
    m_impl->changed();
    return *this;
}

/*! \brief      返回色块拉伸比例.
    \sa         setStretch
*/
int QCtmColorLegendBlock::stretch() const
{
    return m_impl->stretch;
}

/*!
    \brief      设置色块上边框画笔，画笔由 \a pen 指定；Qt::NoPen 表示不绘制.
                该函数返回当前色块，以便链式调用.
    \sa         borderTop
*/
QCtmColorLegendBlock& QCtmColorLegendBlock::setBorderTop(const QPen& pen)
{
    m_impl->borderTop = pen;
    m_impl->changed();
    return *this;
}

/*! \brief      返回色块上边框画笔.
    \sa         setBorderTop
*/
const QPen& QCtmColorLegendBlock::borderTop() const
{
    return m_impl->borderTop;
}

/*!
    \brief      设置色块下边框画笔，画笔由 \a pen 指定；Qt::NoPen 表示不绘制.
                该函数返回当前色块，以便链式调用.
    \sa         borderBottom
*/
QCtmColorLegendBlock& QCtmColorLegendBlock::setBorderBottom(const QPen& pen)
{
    m_impl->borderBottom = pen;
    m_impl->changed();
    return *this;
}

/*! \brief      返回色块下边框画笔.
    \sa         setBorderBottom
*/
const QPen& QCtmColorLegendBlock::borderBottom() const
{
    return m_impl->borderBottom;
}

/*!
    \brief      设置色块左边框画笔，画笔由 \a pen 指定；Qt::NoPen 表示不绘制.
                该函数返回当前色块，以便链式调用.
    \sa         borderLeft
*/
QCtmColorLegendBlock& QCtmColorLegendBlock::setBorderLeft(const QPen& pen)
{
    m_impl->borderLeft = pen;
    m_impl->changed();
    return *this;
}

/*! \brief      返回色块左边框画笔.
    \sa         setBorderLeft
*/
const QPen& QCtmColorLegendBlock::borderLeft() const
{
    return m_impl->borderLeft;
}

/*!
    \brief      设置色块右边框画笔，画笔由 \a pen 指定；Qt::NoPen 表示不绘制.
                该函数返回当前色块，以便链式调用.
    \sa         borderRight
*/
QCtmColorLegendBlock& QCtmColorLegendBlock::setBorderRight(const QPen& pen)
{
    m_impl->borderRight = pen;
    m_impl->changed();
    return *this;
}

/*! \brief      返回色块右边框画笔.
    \sa         setBorderRight
*/
const QPen& QCtmColorLegendBlock::borderRight() const
{
    return m_impl->borderRight;
}
