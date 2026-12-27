// Copyright (C) Oleg Shparber, et al. <https://zealdocs.org>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "../filemanager.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

using Zeal::Core::FileManager;

class FileManagerTest : public QObject
{
    Q_OBJECT

private slots:
    void removeRecursively_directory();
    void removeRecursively_missing();
    void removeRecursively_file();
};

void FileManagerTest::removeRecursively_directory()
{
    const QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QVERIFY(QDir().mkpath(dir.filePath(QStringLiteral("a/b"))));

    QVERIFY(FileManager::removeRecursively(dir.filePath(QStringLiteral("a"))));
    QVERIFY(!QFileInfo::exists(dir.filePath(QStringLiteral("a"))));
    QTRY_VERIFY(QDir(dir.path()).isEmpty());
}

void FileManagerTest::removeRecursively_missing()
{
    const QTemporaryDir dir;
    QVERIFY(dir.isValid());

    QVERIFY(FileManager::removeRecursively(dir.filePath(QStringLiteral("missing"))));
}

void FileManagerTest::removeRecursively_file()
{
    const QTemporaryDir dir;
    QVERIFY(dir.isValid());

    const QString path = dir.filePath(QStringLiteral("file"));
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.close();

    QVERIFY(!FileManager::removeRecursively(path));
    QVERIFY(QFileInfo::exists(path));
}

QTEST_GUILESS_MAIN(FileManagerTest)
#include "filemanager_test.moc"
