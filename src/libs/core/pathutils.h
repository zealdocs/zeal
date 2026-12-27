// Copyright (C) Oleg Shparber, et al. <https://zealdocs.org>
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QCoreApplication>
#include <QDir>

namespace Zeal::Core {

inline QString expandTildePath(const QString &path, const QString &homePath = QDir::homePath())
{
#if defined(Q_OS_UNIX)
    if (homePath.isEmpty()) {
        return path;
    }
    if (path == QStringLiteral("~")) {
        return homePath;
    }
    if (path.startsWith(QStringLiteral("~/"))) {
        QString relativePath = path.mid(2);
        while (relativePath.startsWith(QLatin1Char('/'))) {
            relativePath.remove(0, 1);
        }
        if (!homePath.endsWith(QLatin1Char('/'))) {
            relativePath.prepend(QLatin1Char('/'));
        }
        return homePath + relativePath;
    }
#else
    Q_UNUSED(homePath);
#endif
    return path;
}

inline QString resolveDocsetPath(const QString &path)
{
    return QDir(QCoreApplication::applicationDirPath()).filePath(expandTildePath(path));
}

} // namespace Zeal::Core
