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

#include <QSerialPort>
#include <QSerialPortInfo>
#include <QMutexLocker>

#include "portobserver.h"

PortObserver::PortObserver(QObject* parent)
    : QThread(parent)
    , bActive_(false)
    , reconnecting_(false)
{
    QThread::start();
}

PortObserver::~PortObserver()
{
    requestInterruption();
    wait();
}

void PortObserver::setActive(bool bActive)
{
    QMutexLocker locker(&mutex_);
    bActive_ = bActive;
}

void PortObserver::setPort(QSerialPort* port)
{
    QMutexLocker locker(&mutex_);
    portName_ = port->portName();
}

void PortObserver::setReconnecting(bool reconnecting)
{
    QMutexLocker locker(&mutex_);
    reconnecting_ = reconnecting;
}

void PortObserver::run()
{
    while (!isInterruptionRequested())
    {
        bool active;
        bool reconnecting;
        QString portName;
        {
            QMutexLocker locker(&mutex_);
            active = bActive_;
            reconnecting = reconnecting_;
            portName = portName_;
        }
        if (active && !portName.isEmpty())
        {
            bool present = false;
            for (const QSerialPortInfo& info : QSerialPortInfo::availablePorts())
            {
                if (info.portName() == portName)
                {
                    present = true;
                    break;
                }
            }
            if (reconnecting || !present)
                emit disconnected();
        }

        QThread::sleep(1); // seconds
    }
}
