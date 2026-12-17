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

#ifndef HIGHLIGHTINGPRESETS_H
#define HIGHLIGHTINGPRESETS_H

#include <QList>
#include <QStringList>

#include "models/highlighting.h"

// Named highlighting sets stored in the application settings, shared by all tabs/ports.
class HighlightingPresets
{
public:
    static QStringList         names();
    static bool                contains(const QString& name);
    static QList<Highlighting> load(const QString& name);
    static void                save(const QString& name, const QList<Highlighting>& highlightings);
    static void                remove(const QString& name);
};

#endif // HIGHLIGHTINGPRESETS_H
