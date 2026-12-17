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

#include <QColorDialog>
#include <QDataStream>
#include <QImage>
#include <QInputDialog>
#include <QKeyEvent>
#include <QMessageBox>
#include <QPainter>
#include <QSignalBlocker>
#include <QSortFilterProxyModel>
#include <QStyleOptionFrame>

#include "ui_highlightingsframe.h"
#include "ui/highlightingsframe.h"
#include "ui/highlightingitemdelegate.h"
#include "models/highlightingsmodel.h"
#include "models/highlightingpresets.h"

HighlightingsFrame::HighlightingsFrame(QWidget* parent)
    : QFrame(parent)
    , ui_(new Ui::HighlightingsFrame)
    , proxyModel_(new QSortFilterProxyModel(this))
    , model_(nullptr)
{
    ui_->setupUi(this);

    proxyModel_->setSortRole(Qt::DisplayRole);
    proxyModel_->setSortCaseSensitivity(Qt::CaseInsensitive);
    proxyModel_->setDynamicSortFilter(true);
    proxyModel_->sort(0);

    auto* delegate = new HighlightingItemDelegate(ui_->patternView);
    ui_->patternView->setItemDelegate(delegate);
    ui_->patternView->setMouseTracking(true);
    ui_->patternView->viewport()->setAttribute(Qt::WA_Hover);
    ui_->patternView->viewport()->installEventFilter(this);

    ui_->btnColor->setToolTip(tr("Choose highlight color"));

    connect(delegate, &HighlightingItemDelegate::deleteRequested, this, &HighlightingsFrame::deleteHighlighting);
    connect(delegate, &HighlightingItemDelegate::colorChangeRequested, this, &HighlightingsFrame::changeItemColor);
    connect(ui_->presetCombo, &QComboBox::activated, this, &HighlightingsFrame::loadPreset);
    connect(ui_->presetCombo, &QComboBox::currentIndexChanged, this, &HighlightingsFrame::updateButtons);
    connect(ui_->btnSavePreset, &QPushButton::clicked, this, &HighlightingsFrame::savePreset);
    connect(ui_->btnRemovePreset, &QPushButton::clicked, this, &HighlightingsFrame::removePreset);

    QFrame::hide();

    highlighting_.color = QColor(Qt::red);
    refreshColorButton();
}

HighlightingsFrame::~HighlightingsFrame()
{
    delete proxyModel_;
    delete ui_;
}

void HighlightingsFrame::addHighlighting()
{
    model_->addHighlighting(highlighting_);

    ui_->patternEdit->setText("");
    ui_->patternEdit->setFocus();
}

int HighlightingsFrame::lineEditFrameInset() const
{
    // Styles such as Windows 11 draw the visible line edit frame inset from the widget
    // rectangle; render it off-screen to find where it actually starts.
    const QLineEdit* edit = ui_->patternEdit;
    const qreal      dpr = devicePixelRatioF();

    QStyleOptionFrame option;
    option.initFrom(edit);
    option.rect = edit->rect();
    option.lineWidth = edit->style()->pixelMetric(QStyle::PM_DefaultFrameWidth, &option, edit);
    option.midLineWidth = 0;
    option.state |= QStyle::State_Sunken;
    option.state &= ~(QStyle::State_HasFocus | QStyle::State_MouseOver);

    QImage image(edit->size() * dpr, QImage::Format_ARGB32_Premultiplied);
    image.setDevicePixelRatio(dpr);
    image.fill(Qt::transparent);
    {
        QPainter painter(&image);
        edit->style()->drawPrimitive(QStyle::PE_PanelLineEdit, &option, &painter, edit);
    }

    const int y = image.height() / 2;
    for (int x = 0; x < image.width() / 2; ++x)
    {
        if (qAlpha(image.pixel(x, y)) > 40)
        {
            return qRound(x / dpr);
        }
    }

    return 0;
}

void HighlightingsFrame::showEvent(QShowEvent* event)
{
    // line up the "Preset:" label with the visible start of the pattern box above it
    ui_->presetLabel->setContentsMargins(lineEditFrameInset(), 0, 0, 0);

    ui_->patternEdit->setText("");
    ui_->patternEdit->setFocus();


    // presets may have been changed from another tab
    refreshPresets(ui_->presetCombo->currentText());
    updateButtons();

    QFrame::showEvent(event);
}

void HighlightingsFrame::onTextEdited(const QString& text)
{
    highlighting_.pattern = text;
    ui_->btnAdd->setEnabled(!text.isEmpty());
}

void HighlightingsFrame::changeColor()
{
    QColor color = QColorDialog::getColor(highlighting_.color, this);

    if (color.isValid())
    {
        highlighting_.color = color;
        refreshColorButton();
    }
}

void HighlightingsFrame::changeItemColor(const QModelIndex& index)
{
    if (!index.isValid())
    {
        return;
    }

    const QColor current = index.data(Qt::BackgroundRole).value<QColor>();
    const QColor color = QColorDialog::getColor(current, this);

    if (color.isValid())
    {
        model_->setColor(proxyModel_->mapToSource(index), color);
    }
}

void HighlightingsFrame::refreshColorButton()
{
    ui_->btnColor->setColor(highlighting_.color);
}

void HighlightingsFrame::deleteHighlighting(const QModelIndex& index)
{
    // removal is deferred because the request originates from within the view's mouse handling
    const QPersistentModelIndex sourceIndex(proxyModel_->mapToSource(index));

    QMetaObject::invokeMethod(this, [this, sourceIndex]() {
        if (sourceIndex.isValid())
        {
            model_->remove(sourceIndex);
        }
    }, Qt::QueuedConnection);
}

void HighlightingsFrame::deleteAll()
{
    model_->removeAll();
}

void HighlightingsFrame::updateButtons()
{
    const bool hasEntries = model_ && model_->rowCount() > 0;

    ui_->btnDeleteAll->setEnabled(hasEntries);
    ui_->btnSavePreset->setEnabled(hasEntries);
    ui_->btnRemovePreset->setEnabled(ui_->presetCombo->currentIndex() >= 0);
}

void HighlightingsFrame::refreshPresets(const QString& current)
{
    const QSignalBlocker blocker(ui_->presetCombo);

    ui_->presetCombo->clear();
    ui_->presetCombo->addItems(HighlightingPresets::names());
    ui_->presetCombo->setCurrentIndex(ui_->presetCombo->findText(current));
}

void HighlightingsFrame::loadPreset(int comboIndex)
{
    if (comboIndex < 0)
    {
        return;
    }

    const QString name = ui_->presetCombo->itemText(comboIndex);

    if (!HighlightingPresets::contains(name))
    {
        // removed from another tab in the meantime
        refreshPresets();
        updateButtons();
        return;
    }

    model_->setHighlightings(HighlightingPresets::load(name));
}

void HighlightingsFrame::savePreset()
{
    bool    ok = false;
    QString name = QInputDialog::getText(this, tr("Save highlighting preset"), tr("Preset name:"),
                                         QLineEdit::Normal, ui_->presetCombo->currentText(), &ok).trimmed();

    if (!ok || name.isEmpty())
    {
        return;
    }

    if (HighlightingPresets::contains(name) &&
        QMessageBox::question(this, tr("Overwrite preset"),
                              tr("A preset named \"%1\" already exists. Overwrite it?").arg(name)) != QMessageBox::Yes)
    {
        return;
    }

    HighlightingPresets::save(name, model_->highlightings());
    refreshPresets(name);
    updateButtons();
}

void HighlightingsFrame::removePreset()
{
    const QString name = ui_->presetCombo->currentText();

    if (name.isEmpty() ||
        QMessageBox::question(this, tr("Remove preset"),
                              tr("Remove the preset \"%1\"?").arg(name)) != QMessageBox::Yes)
    {
        return;
    }

    HighlightingPresets::remove(name);
    refreshPresets();
    updateButtons();
}

bool HighlightingsFrame::eventFilter(QObject* watched, QEvent* event)
{
    // the delete button highlights when hovered, which item views don't repaint on their own
    if (watched == ui_->patternView->viewport() && event->type() == QEvent::MouseMove)
    {
        ui_->patternView->viewport()->update();
    }

    return QFrame::eventFilter(watched, event);
}

void HighlightingsFrame::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Escape)
    {
        QFrame::hide();
    }

    QFrame::keyPressEvent(event);
}

void HighlightingsFrame::setModel(HighlightingsModel* model)
{
    model_ = model;
    proxyModel_->setSourceModel(model);
    ui_->patternView->setModel(proxyModel_);

    connect(model_, &HighlightingsModel::highlightingChanged, this, &HighlightingsFrame::updateButtons);

    updateButtons();
}

QDataStream& operator<<(QDataStream& out, const Highlighting& v)
{
    out << v.pattern << v.color;
    return out;
}

QDataStream& operator>>(QDataStream& in, Highlighting& v)
{
    in >> v.pattern;
    in >> v.color;
    return in;
}

// EOF <stefan@scheler.com>
