// Copyright (C) Oleg Shparber, et al. <https://zealdocs.org>
// Copyright (C) 2013-2014 Jerzy Kozera
// SPDX-License-Identifier: GPL-3.0-or-later

#include "searchquery.h"

#include <algorithm>
#include <utility>

namespace Zeal::Registry {

namespace {
const char prefixSeparator = ':';
const char keywordSeparator = ',';
} // namespace

SearchQuery::SearchQuery(QString query, const QStringList &keywords)
    : m_query(std::move(query))
{
    setKeywords(keywords);
}

SearchQuery SearchQuery::fromString(const QString &str)
{
    const qsizetype sepAt = str.indexOf(prefixSeparator);
    const qsizetype next = sepAt + 1;

    const QStringView rest = QStringView{str}.mid(next);
    if (sepAt > 0 && (!rest.startsWith(u':') || rest.startsWith(u"::"))) {
        SearchQuery searchQuery(str.mid(next).trimmed(), str.left(sepAt).split(keywordSeparator));
        if (searchQuery.hasKeywords()) {
            // Keep the prefix as typed, so its size matches the raw input.
            searchQuery.m_keywordPrefix = str.left(next);
            return searchQuery;
        }
    }

    return SearchQuery(str.trimmed());
}

QString SearchQuery::toString() const
{
    if (m_keywords.isEmpty()) {
        return m_query;
    }

    return m_keywordPrefix + m_query;
}

bool SearchQuery::isEmpty() const
{
    return m_query.isEmpty() && m_keywords.isEmpty();
}

QStringList SearchQuery::keywords() const
{
    return m_keywords;
}

void SearchQuery::setKeywords(const QStringList &list)
{
    m_keywords.clear();
    for (const QString &keyword : list) {
        const QString trimmed = keyword.trimmed();
        if (!trimmed.isEmpty()) {
            m_keywords.append(trimmed);
        }
    }

    if (m_keywords.isEmpty()) {
        m_keywordPrefix.clear();
        return;
    }

    m_keywordPrefix = m_keywords.join(keywordSeparator) + prefixSeparator;
}

bool SearchQuery::hasKeywords() const
{
    return !m_keywords.isEmpty();
}

bool SearchQuery::hasKeywords(const QStringList &keywords) const
{
    return std::ranges::any_of(keywords, [this](const QString &keyword) {
        return m_keywords.contains(keyword, Qt::CaseInsensitive);
    });
}

int SearchQuery::keywordPrefixSize() const
{
    return static_cast<int>(m_keywordPrefix.size());
}

QString SearchQuery::query() const
{
    return m_query;
}

void SearchQuery::setQuery(const QString &str)
{
    m_query = str;
}

} // namespace Zeal::Registry

QDataStream &operator<<(QDataStream &out, const Zeal::Registry::SearchQuery &query)
{
    out << query.toString();
    return out;
}

QDataStream &operator>>(QDataStream &in, Zeal::Registry::SearchQuery &query)
{
    QString str;
    in >> str;
    query = Zeal::Registry::SearchQuery::fromString(str);
    return in;
}
