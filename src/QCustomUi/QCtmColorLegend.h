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

#pragma once

#include "qcustomui_global.h"

#include <memory>
#include <optional>

#include <QBrush>
#include <QColor>
#include <QFont>
#include <QObject>
#include <QPen>
#include <QPoint>
#include <QString>
#include <QWidget>

class QCtmColorLegendBlock;
class QCUSTOMUI_EXPORT QCtmColorLegend : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(Qt::Orientation orientation READ orientation WRITE setOrientation)
public:
    explicit QCtmColorLegend(QWidget* parent = nullptr);
    explicit QCtmColorLegend(Qt::Orientation orientation, QWidget* parent = nullptr);
    ~QCtmColorLegend();
    void clear();
    int count() const;
    int indexOf(QCtmColorLegendBlock* block) const;
    QCtmColorLegendBlock* block(int index) const;
    QCtmColorLegendBlock* blockAt(const QPoint& position) const;
    void removeBlock(QCtmColorLegendBlock* block);
    void insertBlock(int index, QCtmColorLegendBlock* block);
    void addBlock(QCtmColorLegendBlock* block);
    template<typename T = QCtmColorLegendBlock>
    T* insertBlock(int index);
    template<typename T = QCtmColorLegendBlock>
    T* addBlock();
    void setOrientation(Qt::Orientation orientation);
    Qt::Orientation orientation() const;

protected:
    void paintEvent(QPaintEvent*) override;
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

class QCUSTOMUI_EXPORT QCtmColorLegendBlock : public QObject
{
    Q_OBJECT
public:
    explicit QCtmColorLegendBlock(QObject* parent = nullptr);
    ~QCtmColorLegendBlock() override;

    QCtmColorLegendBlock& setText(const QString& text);
    const QString& text() const;
    QCtmColorLegendBlock& setValue(double value);
    QCtmColorLegendBlock& clearValue();
    std::optional<double> value() const;
    QCtmColorLegendBlock& setValuePrefix(const QString& prefix);
    const QString& valuePrefix() const;
    QCtmColorLegendBlock& setValueSuffix(const QString& suffix);
    const QString& valueSuffix() const;
    QCtmColorLegendBlock& setTextColor(const QColor& color);
    const QColor& textColor() const;
    QCtmColorLegendBlock& setTextBrush(const QBrush& brush);
    const QBrush& textBrush() const;
    QCtmColorLegendBlock& setTextFont(const QFont& font);
    const QFont& textFont() const;
    QCtmColorLegendBlock& setValueColor(const QColor& color);
    const QColor& valueColor() const;
    QCtmColorLegendBlock& setValueBrush(const QBrush& brush);
    const QBrush& valueBrush() const;
    QCtmColorLegendBlock& setValueFont(const QFont& font);
    const QFont& valueFont() const;
    QCtmColorLegendBlock& setBrush(const QBrush& brush);
    const QBrush& brush() const;
    QCtmColorLegendBlock& setDecimal(int decimal);
    int decimal() const;
    QCtmColorLegendBlock& setStretch(int stretch);
    int stretch() const;
    QCtmColorLegendBlock& setBorderTop(const QPen& pen);
    const QPen& borderTop() const;
    QCtmColorLegendBlock& setBorderBottom(const QPen& pen);
    const QPen& borderBottom() const;
    QCtmColorLegendBlock& setBorderLeft(const QPen& pen);
    const QPen& borderLeft() const;
    QCtmColorLegendBlock& setBorderRight(const QPen& pen);
    const QPen& borderRight() const;

protected:
    virtual QString textFromValue(double value) const;

private:
    friend class QCtmColorLegend;
    QString formattedValue() const;
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

template<typename T>
T* QCtmColorLegend::insertBlock(int index)
{
    auto* block = new T;
    insertBlock(index, block);
    return block;
}

template<typename T>
T* QCtmColorLegend::addBlock()
{
    auto* block = new T;
    addBlock(block);
    return block;
}
