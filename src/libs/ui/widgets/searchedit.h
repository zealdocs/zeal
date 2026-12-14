// Copyright (C) Oleg Shparber, et al. <https://zealdocs.org>
// Copyright (C) 2013-2014 Jerzy Kozera
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef ZEAL_WIDGETUI_SEARCHEDIT_H
#define ZEAL_WIDGETUI_SEARCHEDIT_H

#include <QLineEdit>
#include <QStringList>

class QCompleter;
class QEvent;
class QLabel;

namespace Zeal::WidgetUi {

class SearchEdit : public QLineEdit
{
    Q_OBJECT
public:
    explicit SearchEdit(QWidget *parent = nullptr);

    void clearQuery();
    void selectQuery();
    void setCompletions(const QStringList &completions);
    void setDocsetKeywords(const QStringList &keywords);

    bool event(QEvent *event) override;

protected:
    void focusInEvent(QFocusEvent *event) override;

private:
    void showCompletions(const QString &text);

    QString currentCompletion() const;
    int queryStart() const;

    QCompleter *m_prefixCompleter = nullptr;
    QLabel *m_completionLabel = nullptr;
    QStringList m_docsetKeywords;
};

} // namespace Zeal::WidgetUi

#endif // ZEAL_WIDGETUI_SEARCHEDIT_H
