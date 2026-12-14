// Copyright (C) Oleg Shparber, et al. <https://zealdocs.org>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "../searchquery.h"

#include <QtTest>

using Zeal::Registry::SearchQuery;

class SearchQueryTest : public QObject
{
    Q_OBJECT

private slots:
    void testFromString_data();
    void testFromString();
    void testKeywordPrefixSize_data();
    void testKeywordPrefixSize();
};

void SearchQueryTest::testFromString_data()
{
    QTest::addColumn<QString>("input");
    QTest::addColumn<QStringList>("keywords");
    QTest::addColumn<QString>("query");

    QTest::newRow("no prefix") << QStringLiteral("noprefix") << QStringList() << QStringLiteral("noprefix");
    QTest::newRow("single keyword") << QStringLiteral("android:setTypeFa") << QStringList{QStringLiteral("android")}
                                    << QStringLiteral("setTypeFa");
    QTest::newRow("multiple keywords") << QStringLiteral("java,android:setTypeFa")
                                       << QStringList{QStringLiteral("java"), QStringLiteral("android")}
                                       << QStringLiteral("setTypeFa");
    QTest::newRow("space after comma") << QStringLiteral("java, android:setTypeFa")
                                       << QStringList{QStringLiteral("java"), QStringLiteral("android")}
                                       << QStringLiteral("setTypeFa");
    QTest::newRow("spaces around comma") << QStringLiteral("java , android : setTypeFa")
                                         << QStringList{QStringLiteral("java"), QStringLiteral("android")}
                                         << QStringLiteral("setTypeFa");
    QTest::newRow("scope operator") << QStringLiteral("std::string") << QStringList() << QStringLiteral("std::string");
    QTest::newRow("keyword and scope operator")
        << QStringLiteral("c++:std::string") << QStringList{QStringLiteral("c++")} << QStringLiteral("std::string");
}

void SearchQueryTest::testFromString()
{
    QFETCH(QString, input);
    QFETCH(QStringList, keywords);
    QFETCH(QString, query);

    const SearchQuery searchQuery = SearchQuery::fromString(input);
    QCOMPARE(searchQuery.keywords(), keywords);
    QCOMPARE(searchQuery.query(), query);

    for (const QString &keyword : keywords) {
        QVERIFY(searchQuery.hasKeywords({keyword.toUpper()}));
    }
}

void SearchQueryTest::testKeywordPrefixSize_data()
{
    QTest::addColumn<QString>("input");
    QTest::addColumn<int>("size");

    QTest::newRow("no prefix") << QStringLiteral("noprefix") << 0;
    QTest::newRow("single keyword") << QStringLiteral("android:setTypeFa") << 8;
    QTest::newRow("space after comma") << QStringLiteral("java, android:setTypeFa") << 14;
    QTest::newRow("space before colon") << QStringLiteral("android :setTypeFa") << 9;
    QTest::newRow("leading space") << QStringLiteral(" android:setTypeFa") << 9;
}

void SearchQueryTest::testKeywordPrefixSize()
{
    QFETCH(QString, input);
    QFETCH(int, size);

    QCOMPARE(SearchQuery::fromString(input).keywordPrefixSize(), size);
}

QTEST_GUILESS_MAIN(SearchQueryTest)
#include "searchquery_test.moc"
