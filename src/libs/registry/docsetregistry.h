// Copyright (C) Oleg Shparber, et al. <https://zealdocs.org>
// Copyright (C) 2013-2014 Jerzy Kozera
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef ZEAL_REGISTRY_DOCSETREGISTRY_H
#define ZEAL_REGISTRY_DOCSETREGISTRY_H

#include "searchresult.h"

#include <QMap>
#include <QObject>

#include <atomic>
#include <memory>

class QAbstractItemModel;
class QThread;

namespace Zeal {

namespace Core {
class HttpServer;
} // namespace Core

namespace Registry {

class Docset;

class DocsetRegistry final : public QObject
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(DocsetRegistry)
public:
    explicit DocsetRegistry(Core::HttpServer *httpServer, QObject *parent = nullptr);
    ~DocsetRegistry() override;

    QAbstractItemModel *model() const;

    QString storagePath() const;
    void setStoragePath(const QString &path);

    bool isFuzzySearchEnabled() const;
    void setFuzzySearchEnabled(bool enabled);

    int count() const;
    bool isLoading() const;
    bool contains(const QString &name) const;
    QStringList names() const;

    void loadDocset(const QString &path);
    void unloadDocset(const QString &name);
    void unloadAllDocsets();

    Docset *docset(const QString &name) const;
    Docset *docset(int index) const;
    Docset *docsetForUrl(const QUrl &url);
    QList<Docset *> docsets() const;

    void search(const QString &query);
    const QList<SearchResult> &queryResults();

signals:
    void docsetLoadingStarted();
    void docsetLoadingFinished();
    void docsetLoaded(const QString &name);
    void docsetAboutToBeUnloaded(const QString &name);
    void docsetUnloaded(const QString &name);
    void searchCompleted(const QList<Zeal::Registry::SearchResult> &results);

private:
    void addDocsetsFromFolder(const QString &path);
    static QStringList collectDocsetPaths(const QString &path);
    void registerDocset(std::shared_ptr<Docset> docset);
    void runQuery(const QString &query);

    QAbstractItemModel *m_model = nullptr;

    Core::HttpServer *m_httpServer = nullptr;

    QString m_storagePath;
    std::atomic_bool m_isFuzzySearchEnabled{false};

    QThread *m_thread = nullptr;
    QMap<QString, std::shared_ptr<Docset>> m_docsets;

    std::atomic_bool m_isLoadingDocsets{false};
    std::atomic_bool m_cancelSearch{false};
};

} // namespace Registry
} // namespace Zeal

#endif // ZEAL_REGISTRY_DOCSETREGISTRY_H
