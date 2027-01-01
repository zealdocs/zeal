// Copyright (C) Oleg Shparber, et al. <https://zealdocs.org>
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef ZEAL_CORE_DOCSETINSTALL_H
#define ZEAL_CORE_DOCSETINSTALL_H

#include <QString>

// Helpers for installing a docset next to its final location and moving it into place once complete.
namespace Zeal::Core::DocsetInstall {

// The directory a docset is extracted into before it replaces the installed one.
QString stagingDirectoryName(const QString &docsetName);

// The directory the installed docset is kept in until its replacement is in place.
QString backupDirectoryName(const QString &docsetName);

// Whether an extracted docset has the files it cannot be loaded without.
bool hasEssentialFiles(const QString &docsetPath);

// Restores docsets left in a backup by an interrupted replacement, and marks leftover staging directories
// for removal by FileManager::removePendingDeletions(). Must run before docsets are loaded.
void recoverInterruptedInstalls(const QString &storagePath);

} // namespace Zeal::Core::DocsetInstall

#endif // ZEAL_CORE_DOCSETINSTALL_H
