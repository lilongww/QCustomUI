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
#include "ColorLegend.h"

#include <QCustomUi/QCtmColorLegend.h>

ColorLegend::ColorLegend(QObject* parent) : QObject(parent) {}

bool ColorLegend::isContainer() const { return false; }

bool ColorLegend::isInitialized() const { return m_initialized; }

QIcon ColorLegend::icon() const { return {}; }

QString ColorLegend::domXml() const
{
    return "<ui language=\"c++\">\n"
           " <widget class=\"QCtmColorLegend\" name=\"colorLegend\">\n"
           " </widget>\n"
           "</ui>\n";
}

QString ColorLegend::group() const { return "Display Widgets"; }

QString ColorLegend::includeFile() const { return "QCustomUi/QCtmColorLegend.h"; }

QString ColorLegend::name() const { return "QCtmColorLegend"; }

QString ColorLegend::toolTip() const { return "QCtmColorLegend"; }

QString ColorLegend::whatsThis() const { return "QCtmColorLegend"; }

QWidget* ColorLegend::createWidget(QWidget* parent) { return new QCtmColorLegend(Qt::Horizontal, parent); }

void ColorLegend::initialize(QDesignerFormEditorInterface* core)
{
    if (m_initialized)
        return;

    m_initialized = true;
}
