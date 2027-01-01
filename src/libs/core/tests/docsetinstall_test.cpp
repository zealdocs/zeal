// Copyright (C) Oleg Shparber, et al. <https://zealdocs.org>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "../docsetinstall.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

namespace DocsetInstall = Zeal::Core::DocsetInstall;

namespace {
bool writeFile(const QString &path, const QByteArray &content)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(content) == content.size();
}

bool writeDocset(const QString &path)
{
    return writeFile(path + QStringLiteral("/Contents/Info.plist"), "plist")
        && writeFile(path + QStringLiteral("/Contents/Resources/docSet.dsidx"), "index")
        && writeFile(path + QStringLiteral("/Contents/Resources/Documents/index.html"), "page");
}
} // namespace

class DocsetInstallTest : public QObject
{
    Q_OBJECT

private slots:
    void testDirectoryNames();
    void testHasEssentialFiles();
    void testHasEssentialFilesForTarix();
    void testRestoresBackupWithoutInstalledDocset();
    void testMarksObsoleteBackupForRemoval();
    void testMarksStagingForRemoval();
};

void DocsetInstallTest::testDirectoryNames()
{
    const QString staging = DocsetInstall::stagingDirectoryName(QStringLiteral("Test"));
    const QString backup = DocsetInstall::backupDirectoryName(QStringLiteral("Test"));
    QCOMPARE(staging, QStringLiteral("Test.docset-partial"));
    QCOMPARE(backup, QStringLiteral("Test.docset-previous"));

    // Neither is loaded as a docset, and the backup is not removed with pending deletions.
    QVERIFY(QFileInfo(staging).suffix() != QLatin1String("docset"));
    QVERIFY(QFileInfo(backup).suffix() != QLatin1String("docset"));
    QVERIFY(!backup.endsWith(QLatin1String(".deleteme")));
}

void DocsetInstallTest::testHasEssentialFiles()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    const QString docsetPath = dir.filePath(QStringLiteral("Test.docset"));
    QVERIFY(writeFile(docsetPath + QStringLiteral("/Contents/Info.plist"), "plist"));
    QVERIFY(!DocsetInstall::hasEssentialFiles(docsetPath));

    QVERIFY(writeFile(docsetPath + QStringLiteral("/Contents/Resources/docSet.dsidx"), "index"));
    QVERIFY(!DocsetInstall::hasEssentialFiles(docsetPath));

    QVERIFY(QDir().mkpath(docsetPath + QStringLiteral("/Contents/Resources/Documents")));
    QVERIFY(DocsetInstall::hasEssentialFiles(docsetPath));
}

void DocsetInstallTest::testHasEssentialFilesForTarix()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    const QString docsetPath = dir.filePath(QStringLiteral("Test.docset"));
    QVERIFY(writeFile(docsetPath + QStringLiteral("/Contents/Info.plist"), "plist"));
    QVERIFY(writeFile(docsetPath + QStringLiteral("/Contents/Resources/docSet.dsidx"), "index"));
    QVERIFY(writeFile(docsetPath + QStringLiteral("/Contents/Resources/tarix.tgz"), "archive"));
    QVERIFY(!DocsetInstall::hasEssentialFiles(docsetPath));

    QVERIFY(writeFile(docsetPath + QStringLiteral("/Contents/Resources/tarixIndex.db"), "index"));
    QVERIFY(DocsetInstall::hasEssentialFiles(docsetPath));
}

void DocsetInstallTest::testRestoresBackupWithoutInstalledDocset()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    // Zeal exited after moving the installed docset aside, before the new one was moved into place.
    const QString backupPath = dir.filePath(DocsetInstall::backupDirectoryName(QStringLiteral("Test")));
    QVERIFY(writeDocset(backupPath));

    DocsetInstall::recoverInterruptedInstalls(dir.path());

    QVERIFY(!QFileInfo::exists(backupPath));
    QVERIFY(DocsetInstall::hasEssentialFiles(dir.filePath(QStringLiteral("Test.docset"))));
}

void DocsetInstallTest::testMarksObsoleteBackupForRemoval()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    // Zeal exited after the new docset was moved into place, before the backup was removed.
    const QString backupPath = dir.filePath(DocsetInstall::backupDirectoryName(QStringLiteral("Test")));
    QVERIFY(writeDocset(backupPath));
    QVERIFY(writeDocset(dir.filePath(QStringLiteral("Test.docset"))));

    DocsetInstall::recoverInterruptedInstalls(dir.path());

    QVERIFY(!QFileInfo::exists(backupPath));
    QVERIFY(QFileInfo::exists(backupPath + QStringLiteral(".deleteme")));
    QVERIFY(DocsetInstall::hasEssentialFiles(dir.filePath(QStringLiteral("Test.docset"))));
}

void DocsetInstallTest::testMarksStagingForRemoval()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    const QString stagingPath = dir.filePath(DocsetInstall::stagingDirectoryName(QStringLiteral("Test")));
    QVERIFY(writeFile(stagingPath + QStringLiteral("/Contents/Info.plist"), "plist"));

    DocsetInstall::recoverInterruptedInstalls(dir.path());

    QVERIFY(!QFileInfo::exists(stagingPath));
    QVERIFY(QFileInfo::exists(stagingPath + QStringLiteral(".deleteme")));
}

QTEST_GUILESS_MAIN(DocsetInstallTest)
#include "docsetinstall_test.moc"
