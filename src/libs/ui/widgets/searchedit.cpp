// Copyright (C) Oleg Shparber, et al. <https://zealdocs.org>
// Copyright (C) 2013-2014 Jerzy Kozera
// SPDX-License-Identifier: GPL-3.0-or-later

#include "searchedit.h"

#include <registry/searchquery.h>

#include <QCompleter>
#include <QKeyEvent>
#include <QLabel>
#include <QStyle>
#include <QStyleOptionFrame>
#include <QTimer>

namespace Zeal::WidgetUi {

SearchEdit::SearchEdit(QWidget *parent)
    : QLineEdit(parent)
{
    setClearButtonEnabled(true);
    setPlaceholderText(tr("Search"));

    // Force QStyleSheetStyle wrapping so dynamic color scheme changes apply.
    setStyleSheet(QStringLiteral("QLineEdit {}"));

    m_completionLabel = new QLabel(this);
    m_completionLabel->setFont(font());
    m_completionLabel->setObjectName(QStringLiteral("completer"));
    m_completionLabel->setStyleSheet(QStringLiteral("QLabel#completer { color: gray; }"));

    connect(this, &SearchEdit::textChanged, this, &SearchEdit::showCompletions);
}

// Makes the line edit use autocompletion.
void SearchEdit::setCompletions(const QStringList &completions)
{
    delete m_prefixCompleter;

    m_prefixCompleter = new QCompleter(completions, this);
    m_prefixCompleter->setCaseSensitivity(Qt::CaseInsensitive);
    m_prefixCompleter->setCompletionMode(QCompleter::InlineCompletion);
    m_prefixCompleter->setWidget(this);

    showCompletions(text());
}

void SearchEdit::setDocsetKeywords(const QStringList &keywords)
{
    m_docsetKeywords = keywords;
}

// Clear input with consideration to docset filters
void SearchEdit::clearQuery()
{
    setText(text().left(queryStart()));
}

void SearchEdit::selectQuery()
{
    if (text().isEmpty()) {
        return;
    }

    const int pos = hasSelectedText() ? selectionStart() : cursorPosition();
    const int queryPos = queryStart();
    const int textSize = static_cast<int>(text().size());
    if (pos >= queryPos && selectionEnd() < textSize) {
        setSelection(queryPos, textSize);
        return;
    }

    // Avoid some race condition which breaks Ctrl+K shortcut.
    QTimer::singleShot(0, this, &QLineEdit::selectAll);
}

bool SearchEdit::event(QEvent *event)
{
    switch (event->type()) {
    case QEvent::KeyPress: {
        auto *keyEvent = static_cast<QKeyEvent *>(event);
        // Tab key cannot be overriden in keyPressEvent().
        if (keyEvent->key() == Qt::Key_Tab) {
            const QString completed = currentCompletion();
            if (!completed.isEmpty()) {
                setText(completed);
            }

            return true;
        }

        if (keyEvent->key() == Qt::Key_Escape) {
            clearQuery();
            return true;
        }

        break;
    }
    case QEvent::ShortcutOverride: {
        // TODO: Should be obtained from the ActionManager.
        static const QStringList focusShortcuts = {QStringLiteral("Ctrl+K"), QStringLiteral("Ctrl+L")};

        auto *keyEvent = static_cast<QKeyEvent *>(event);
        if (focusShortcuts.contains(QKeySequence(keyEvent->keyCombination()).toString())) {
            selectQuery();
            event->accept();
            return true;
        }

        break;
    }
    case QEvent::Show:
        showCompletions(text());
        break;
    default:
        break;
    }

    return QLineEdit::event(event);
}

void SearchEdit::focusInEvent(QFocusEvent *event)
{
    QLineEdit::focusInEvent(event);

    // Do not change the default behavior when focused with mouse.
    if (event->reason() == Qt::MouseFocusReason) {
        return;
    }

    selectQuery();
}

void SearchEdit::showCompletions(const QString &text)
{
    if (!isVisible()) {
        return;
    }

    QStyleOptionFrame option;
    initStyleOption(&option);
    const QRect contentsRect = style()->subElementRect(QStyle::SE_LineEditContents, &option, this);

    const int textWidth = fontMetrics().horizontalAdvance(text);
    const QString completed = currentCompletion().mid(text.size());
    const QSize labelSize(fontMetrics().horizontalAdvance(completed), contentsRect.height());
    // QLineEditPrivate::horizontalMargin, an internal padding applied before rendering text.
    // See qtbase/src/widgets/widgets/qlineedit_p.cpp for the definition.
    const int horizontalMargin = 2;
    const int shiftX = contentsRect.x() + horizontalMargin + textWidth;

    m_completionLabel->setMinimumSize(labelSize);
    m_completionLabel->move(shiftX, contentsRect.y());
    m_completionLabel->setText(completed);
}

QString SearchEdit::currentCompletion() const
{
    if (text().isEmpty() || m_prefixCompleter == nullptr) {
        return {};
    }

    // Prime the completer so the result never depends on showCompletions() having
    // run first. setCompletionPrefix() on a const method is fine: the completer is
    // a pointer member, not a const-qualified one (standard Qt idiom).
    m_prefixCompleter->setCompletionPrefix(text());
    return m_prefixCompleter->currentCompletion();
}

int SearchEdit::queryStart() const
{
    const Registry::SearchQuery currentQuery = Registry::SearchQuery::fromString(text());
    // As in DocsetRegistry::runQuery(), a prefix naming no docset is part of the query.
    if (!currentQuery.hasKeywords(m_docsetKeywords)) {
        return 0;
    }

    // Keep the filter for the first Escape press
    return currentQuery.query().isEmpty() ? 0 : currentQuery.keywordPrefixSize();
}

} // namespace Zeal::WidgetUi
