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
    void testSetKeywords_data();
    void testSetKeywords();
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
    QTest::newRow("leading colon") << QStringLiteral(":find") << QStringList() << QStringLiteral(":find");
    QTest::newRow("space before leading colon") << QStringLiteral(" :find") << QStringList() << QStringLiteral(":find");
    QTest::newRow("trailing comma") << QStringLiteral("java,:foo") << QStringList{QStringLiteral("java")}
                                    << QStringLiteral("foo");
    QTest::newRow("blank keyword") << QStringLiteral("java, ,android:foo")
                                   << QStringList{QStringLiteral("java"), QStringLiteral("android")}
                                   << QStringLiteral("foo");
    QTest::newRow("only separators") << QStringLiteral(" , :foo") << QStringList() << QStringLiteral(", :foo");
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
    QTest::newRow("leading colon") << QStringLiteral(":find") << 0;
    QTest::newRow("space before leading colon") << QStringLiteral(" :find") << 0;
    QTest::newRow("trailing comma") << QStringLiteral("java,:foo") << 6;
    QTest::newRow("blank keyword") << QStringLiteral("java, ,android:foo") << 15;
    QTest::newRow("only separators") << QStringLiteral(" , :foo") << 0;
}

void SearchQueryTest::testKeywordPrefixSize()
{
    QFETCH(QString, input);
    QFETCH(int, size);

    QCOMPARE(SearchQuery::fromString(input).keywordPrefixSize(), size);
}

void SearchQueryTest::testSetKeywords_data()
{
    QTest::addColumn<QStringList>("list");
    QTest::addColumn<QStringList>("keywords");
    QTest::addColumn<int>("prefixSize");

    QTest::newRow("spaces") << QStringList{QStringLiteral("python"), QStringLiteral(" django")}
                            << QStringList{QStringLiteral("python"), QStringLiteral("django")} << 14;
    QTest::newRow("empty entries") << QStringList{QStringLiteral("java"),
                                                  QString(),
                                                  QStringLiteral(" "),
                                                  QStringLiteral("android")}
                                   << QStringList{QStringLiteral("java"), QStringLiteral("android")} << 13;
    QTest::newRow("all empty") << QStringList{QString(), QStringLiteral(" ")} << QStringList() << 0;
}

void SearchQueryTest::testSetKeywords()
{
    QFETCH(QStringList, list);
    QFETCH(QStringList, keywords);
    QFETCH(int, prefixSize);

    SearchQuery searchQuery(QStringLiteral("foo"), {QStringLiteral("old")});
    searchQuery.setKeywords(list);
    QCOMPARE(searchQuery.keywords(), keywords);
    QCOMPARE(searchQuery.hasKeywords(), !keywords.isEmpty());
    QCOMPARE(searchQuery.keywordPrefixSize(), prefixSize);
}

QTEST_GUILESS_MAIN(SearchQueryTest)
#include "searchquery_test.moc"
