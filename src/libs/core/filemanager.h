// Copyright (C) Oleg Shparber, et al. <https://zealdocs.org>
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef ZEAL_CORE_FILEMANAGER_H
#define ZEAL_CORE_FILEMANAGER_H

#include <QObject>

namespace Zeal::Core {

class FileManager final : public QObject
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(FileManager)
public:
    explicit FileManager(QObject *parent = nullptr);
    ~FileManager() override = default;

    // Renames a file or directory, retrying briefly in case another process (e.g. antivirus) has a file in it
    // open, as is common on Windows right after a rename.
    static bool renameWithRetries(const QString &from, const QString &to);

    static bool removeRecursively(const QString &path);
    static void removePendingDeletions(const QString &path);
};

} // namespace Zeal::Core

#endif // ZEAL_CORE_FILEMANAGER_H
