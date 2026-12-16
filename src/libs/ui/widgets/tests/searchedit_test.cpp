// Copyright (C) Oleg Shparber, et al. <https://zealdocs.org>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "../searchedit.h"

#include <QtTest>

using Zeal::WidgetUi::SearchEdit;

class SearchEditTest : public QObject
{
    Q_OBJECT

private slots:
    void testEscape_data();
    void testEscape();
    void testSecondEscape();
    void testFocusShortcut_data();
    void testFocusShortcut();
};

void SearchEditTest::testEscape_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<QStringList>("docsetKeywords");
    QTest::addColumn<QString>("afterEscape");

    const QStringList docsetKeywords = {QStringLiteral("android"), QStringLiteral("java")};

    QTest::newRow("known filter") << QStringLiteral("android:setTypeFa") << docsetKeywords
                                  << QStringLiteral("android:");
    QTest::newRow("different case") << QStringLiteral("ANDROID:setTypeFa") << docsetKeywords
                                    << QStringLiteral("ANDROID:");
    QTest::newRow("unknown prefix") << QStringLiteral("xsl:if") << docsetKeywords << QString();
    QTest::newRow("mixed filter") << QStringLiteral("xsl,android:setTypeFa") << docsetKeywords
                                  << QStringLiteral("xsl,android:");
    QTest::newRow("no docset keywords") << QStringLiteral("android:setTypeFa") << QStringList() << QString();
}

void SearchEditTest::testEscape()
{
    QFETCH(QString, text);
    QFETCH(QStringList, docsetKeywords);
    QFETCH(QString, afterEscape);

    SearchEdit edit;
    edit.setDocsetKeywords(docsetKeywords);
    edit.setText(text);

    QTest::keyClick(&edit, Qt::Key_Escape);
    QCOMPARE(edit.text(), afterEscape);
}

void SearchEditTest::testSecondEscape()
{
    SearchEdit edit;
    edit.setDocsetKeywords({QStringLiteral("android")});
    edit.setText(QStringLiteral("android:setTypeFa"));

    QTest::keyClick(&edit, Qt::Key_Escape);
    QTest::keyClick(&edit, Qt::Key_Escape);
    QCOMPARE(edit.text(), QString());
}

void SearchEditTest::testFocusShortcut_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<QStringList>("docsetKeywords");
    QTest::addColumn<QString>("selected");

    const QStringList docsetKeywords = {QStringLiteral("android"), QStringLiteral("java")};

    QTest::newRow("known filter") << QStringLiteral("android:setTypeFa") << docsetKeywords
                                  << QStringLiteral("setTypeFa");
    QTest::newRow("different case") << QStringLiteral("ANDROID:setTypeFa") << docsetKeywords
                                    << QStringLiteral("setTypeFa");
    QTest::newRow("unknown prefix") << QStringLiteral("xsl:if") << docsetKeywords << QStringLiteral("xsl:if");
    QTest::newRow("mixed filter") << QStringLiteral("xsl,android:setTypeFa") << docsetKeywords
                                  << QStringLiteral("setTypeFa");
    QTest::newRow("no docset keywords") << QStringLiteral("android:setTypeFa") << QStringList()
                                        << QStringLiteral("android:setTypeFa");
}

void SearchEditTest::testFocusShortcut()
{
    QFETCH(QString, text);
    QFETCH(QStringList, docsetKeywords);
    QFETCH(QString, selected);

    SearchEdit edit;
    edit.setDocsetKeywords(docsetKeywords);
    edit.setText(text);

    QTest::keyClick(&edit, Qt::Key_K, Qt::ControlModifier);
    QCOMPARE(edit.selectedText(), selected);
}

QTEST_MAIN(SearchEditTest)
#include "searchedit_test.moc"
