// Copyright (C) Oleg Shparber, et al. <https://zealdocs.org>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "../pathutils.h"

#include <QtTest>

using Zeal::Core::expandTildePath;
using Zeal::Core::resolveDocsetPath;

class PathUtilsTest : public QObject
{
    Q_OBJECT

private slots:
    void expandsBareTilde();
    void expandsHomeRelativePath();
    void avoidsDuplicateSeparators();
    void expandsNamesStartingWithColon();
    void keepsDotDotSegments();
    void leavesOtherPathsUnchanged();
    void leavesNamedHomePathsUnchanged();
    void leavesTildePathUnchangedWithoutHomePath();
    void resolvesRelativeDocsetPath();
    void leavesAbsoluteDocsetPathUnchanged();
};

void PathUtilsTest::expandsBareTilde()
{
#if defined(Q_OS_UNIX)
    QCOMPARE(expandTildePath(QStringLiteral("~"), QStringLiteral("/home/zeal")), QStringLiteral("/home/zeal"));
#else
    QCOMPARE(expandTildePath(QStringLiteral("~"), QStringLiteral("/home/zeal")), QStringLiteral("~"));
#endif
}

void PathUtilsTest::expandsHomeRelativePath()
{
#if defined(Q_OS_UNIX)
    QCOMPARE(expandTildePath(QStringLiteral("~/docsets"), QStringLiteral("/home/zeal")),
             QStringLiteral("/home/zeal/docsets"));
    QCOMPARE(expandTildePath(QStringLiteral("~//docsets"), QStringLiteral("/home/zeal")),
             QStringLiteral("/home/zeal/docsets"));
#else
    QCOMPARE(expandTildePath(QStringLiteral("~/docsets"), QStringLiteral("/home/zeal")), QStringLiteral("~/docsets"));
#endif
}

void PathUtilsTest::avoidsDuplicateSeparators()
{
#if defined(Q_OS_UNIX)
    QCOMPARE(expandTildePath(QStringLiteral("~/docsets"), QStringLiteral("/")), QStringLiteral("/docsets"));
    QCOMPARE(expandTildePath(QStringLiteral("~/docsets"), QStringLiteral("/home/zeal/")),
             QStringLiteral("/home/zeal/docsets"));
#else
    QCOMPARE(expandTildePath(QStringLiteral("~/docsets"), QStringLiteral("/")), QStringLiteral("~/docsets"));
#endif
}

void PathUtilsTest::expandsNamesStartingWithColon()
{
    // QDir treats a leading ':' as a Qt resource path.
#if defined(Q_OS_UNIX)
    QCOMPARE(expandTildePath(QStringLiteral("~/:docsets"), QStringLiteral("/home/zeal")),
             QStringLiteral("/home/zeal/:docsets"));
    QCOMPARE(expandTildePath(QStringLiteral("~/:docsets"), QStringLiteral("/")), QStringLiteral("/:docsets"));
#else
    QCOMPARE(expandTildePath(QStringLiteral("~/:docsets"), QStringLiteral("/home/zeal")), QStringLiteral("~/:docsets"));
#endif
}

void PathUtilsTest::keepsDotDotSegments()
{
    // Resolving '..' without the filesystem would ignore symlinks.
#if defined(Q_OS_UNIX)
    QCOMPARE(expandTildePath(QStringLiteral("~/link/../docsets"), QStringLiteral("/home/zeal")),
             QStringLiteral("/home/zeal/link/../docsets"));
#else
    QCOMPARE(expandTildePath(QStringLiteral("~/link/../docsets"), QStringLiteral("/home/zeal")),
             QStringLiteral("~/link/../docsets"));
#endif
}

void PathUtilsTest::leavesOtherPathsUnchanged()
{
    const QString path = QStringLiteral("docsets");
    QCOMPARE(expandTildePath(path, QStringLiteral("/home/zeal")), path);
}

void PathUtilsTest::leavesNamedHomePathsUnchanged()
{
    const QString path = QStringLiteral("~another-user/docsets");
    QCOMPARE(expandTildePath(path, QStringLiteral("/home/zeal")), path);
}

void PathUtilsTest::leavesTildePathUnchangedWithoutHomePath()
{
    const QString path = QStringLiteral("~/docsets");
    QCOMPARE(expandTildePath(path, QString()), path);
}

void PathUtilsTest::resolvesRelativeDocsetPath()
{
    const QString previousPath = QDir::currentPath();
    QVERIFY(QDir::setCurrent(QDir::rootPath()));
    const QString path = resolveDocsetPath(QStringLiteral("docsets"));
    QVERIFY(QDir::setCurrent(previousPath));
    QCOMPARE(path, QCoreApplication::applicationDirPath() + QStringLiteral("/docsets"));
}

void PathUtilsTest::leavesAbsoluteDocsetPathUnchanged()
{
    const QString path = QDir::rootPath() + QStringLiteral("docsets");
    QCOMPARE(resolveDocsetPath(path), path);
}

QTEST_GUILESS_MAIN(PathUtilsTest)

#include "pathutils_test.moc"
