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

#ifndef PORTOBSERVER_H
#define PORTOBSERVER_H

#include <QThread>
#include <QMutex>
#include <QString>

class QSerialPort;

class PortObserver : public QThread
{
    Q_OBJECT

public:
    explicit PortObserver(QObject* parent = nullptr);
    ~PortObserver();

    void setActive(bool bActive);
    void setPort(QSerialPort* port);
    void setReconnecting(bool reconnecting);

    void run() override;

signals:

    void disconnected();

private:
    QMutex  mutex_;
    bool    bActive_;
    bool    reconnecting_;
    QString portName_;
};

#endif // PORTOBSERVER_H
