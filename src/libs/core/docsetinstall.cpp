// Copyright (C) Oleg Shparber, et al. <https://zealdocs.org>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "docsetinstall.h"

#include "filemanager.h"

#include <QDir>
#include <QFileInfo>
#include <QLoggingCategory>

using Qt::Literals::StringLiterals::operator""_L1;
using Qt::Literals::StringLiterals::operator""_s;

namespace Zeal::Core::DocsetInstall {

namespace {
Q_LOGGING_CATEGORY(log, "zeal.core.docsetinstall")

// Neither suffix makes the directory load as a docset or match "*.deleteme", since after an interrupted
// replacement the backup may be the only copy.
constexpr QLatin1StringView StagingSuffix = ".docset-partial"_L1;
constexpr QLatin1StringView BackupSuffix = ".docset-previous"_L1;

void markForRemoval(const QString &path)
{
    if (!FileManager::renameWithRetries(path, path + ".deleteme"_L1)) {
        qCWarning(log, "Cannot mark '%s' for removal.", qPrintable(path));
    }
}

void restoreBackup(const QDir &dir, const QString &backupName)
{
    const QString backupPath = dir.filePath(backupName);
    const QString docsetName = backupName.chopped(BackupSuffix.size());
    const QString docsetPath = dir.filePath(docsetName + ".docset"_L1);

    if (QFileInfo::exists(docsetPath)) {
        // The replacement completed before the backup was removed.
        markForRemoval(backupPath);
        return;
    }

    if (FileManager::renameWithRetries(backupPath, docsetPath)) {
        qCInfo(log, "Restored '%s' from an interrupted update.", qPrintable(docsetPath));
    } else {
        qCWarning(log, "Failed to restore '%s' from '%s'.", qPrintable(docsetPath), qPrintable(backupPath));
    }
}
} // namespace

QString stagingDirectoryName(const QString &docsetName)
{
    return docsetName + StagingSuffix;
}

QString backupDirectoryName(const QString &docsetName)
{
    return docsetName + BackupSuffix;
}

bool hasEssentialFiles(const QString &docsetPath)
{
    const QDir contents(QDir(docsetPath).filePath(u"Contents"_s));
    if (!contents.exists(u"Info.plist"_s) && !contents.exists(u"info.plist"_s)) {
        return false;
    }

    const QDir resources(contents.filePath(u"Resources"_s));
    if (!resources.exists(u"docSet.dsidx"_s)) {
        return false;
    }

    // Documents are either extracted or served from a tarix archive.
    return QFileInfo(resources.filePath(u"Documents"_s)).isDir()
        || (resources.exists(u"tarix.tgz"_s) && resources.exists(u"tarixIndex.db"_s));
}

void recoverInterruptedInstalls(const QString &storagePath)
{
    const QDir dir(storagePath);
    if (storagePath.isEmpty() || !dir.exists()) {
        return;
    }

    const QStringList backups = dir.entryList({u'*' + BackupSuffix}, QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QString &name : backups) {
        restoreBackup(dir, name);
    }

    const QStringList stagings = dir.entryList({u'*' + StagingSuffix}, QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QString &name : stagings) {
        markForRemoval(dir.filePath(name));
    }
}

} // namespace Zeal::Core::DocsetInstall
