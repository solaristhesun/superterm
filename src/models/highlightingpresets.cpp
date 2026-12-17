/*
 * This file is part of superterm.
 *
 * Copyright (c) 2014-2018 Stefan Scheler.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3.
 *
 * This program is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include <QSettings>
#include <QVariantMap>

#include "models/highlightingpresets.h"

namespace
{
const char* const kSettingsKey = "highlightingPresets";

// Stored as one map so preset names may contain any character (e.g. '/').
QVariantMap readAll()
{
    return QSettings().value(kSettingsKey).toMap();
}

void writeAll(const QVariantMap& presets)
{
    QSettings().setValue(kSettingsKey, presets);
}
}

QStringList HighlightingPresets::names()
{
    QStringList list = readAll().keys();
    list.sort(Qt::CaseInsensitive);
    return list;
}

bool HighlightingPresets::contains(const QString& name)
{
    return readAll().contains(name);
}

QList<Highlighting> HighlightingPresets::load(const QString& name)
{
    QList<Highlighting> highlightings;

    for (const QVariant& entry : readAll().value(name).toList())
    {
        const QVariantMap map = entry.toMap();
        Highlighting      highlighting;
        highlighting.pattern = map.value("pattern").toString();
        highlighting.color = QColor(map.value("color").toString());

        if (!highlighting.pattern.isEmpty())
        {
            highlightings.append(highlighting);
        }
    }

    return highlightings;
}

void HighlightingPresets::save(const QString& name, const QList<Highlighting>& highlightings)
{
    QVariantList list;

    for (const Highlighting& highlighting : highlightings)
    {
        QVariantMap map;
        map.insert("pattern", highlighting.pattern);
        map.insert("color", highlighting.color.name(QColor::HexArgb));
        list.append(map);
    }

    QVariantMap presets = readAll();
    presets.insert(name, list);
    writeAll(presets);
}

void HighlightingPresets::remove(const QString& name)
{
    QVariantMap presets = readAll();
    presets.remove(name);
    writeAll(presets);
}

// EOF <stefan@scheler.com>
