// Copyright (C) Oleg Shparber, et al. <https://zealdocs.org>
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef ZEAL_CORE_SETTINGS_H
#define ZEAL_CORE_SETTINGS_H

#include <QDataStream>
#include <QKeySequence>
#include <QObject>

#include <memory>

class QSettings;

namespace Zeal::Core {

class Settings final : public QObject
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(Settings)
public:
    /* This public members are here just for simplification and should go away
     * once a more advanced settings management come in place.
     */

    // Startup
    bool startMinimized;
    bool checkForUpdate;
    bool hideMenuBar;
    bool hideSidebar;
    // TODO: bool restoreLastState;

    // System Tray
    bool showSystrayIcon;
    bool minimizeToSystray;
    bool hideOnClose;

    enum class TrayIconStyle : unsigned int {
        Automatic = 0,
        Colorful,
        MonochromeLight,
        MonochromeDark
    };
    Q_ENUM(TrayIconStyle)
    TrayIconStyle trayIconStyle = TrayIconStyle::Automatic;

    // Global Shortcuts
    QKeySequence showShortcut;
    // TODO: QKeySequence searchSelectedTextShortcut;

    // Tabs Behavior
    bool openNewTabAfterActive;
    bool showTabCloseButton;

    // Search
    bool isFuzzySearchEnabled;

    // Content
    QString defaultFontFamily;
    QString serifFontFamily;
    QString sansSerifFontFamily;
    QString fixedFontFamily;

    int defaultFontSize;
    int defaultFixedFontSize;
    int minimumFontSize;

    int defaultZoomPercentage;

    enum class ExternalLinkPolicy : unsigned int {
        Ask = 0,
        Open,
        OpenInSystemBrowser
    };
    Q_ENUM(ExternalLinkPolicy)
    ExternalLinkPolicy externalLinkPolicy = ExternalLinkPolicy::Ask;

    enum class ContentAppearance : unsigned int {
        Automatic = 0,
        Light,
        Dark
    };
    Q_ENUM(ContentAppearance)
    ContentAppearance contentAppearance = ContentAppearance::Automatic;

    bool isHighlightOnNavigateEnabled;
    QString customCssFile;
    bool isSmoothScrollingEnabled;

    // OpenGL differs from Automatic only where Qt defaults to D3D11 (Windows) or Metal (macOS).
    enum class RenderingBackend : unsigned int {
        Automatic = 0,
        OpenGL,
        Software
    };
    Q_ENUM(RenderingBackend)
    RenderingBackend renderingBackend = RenderingBackend::Automatic;

    // Network
    enum class ProxyType : unsigned int {
        None = 0,
        System = 1,
        Http = 3,
        Socks5 = 4
    };
    Q_ENUM(ProxyType)

    // Internal
    // --------
    // InstallId is a UUID used to identify a Zeal installation. Created on first start or after
    // a settings wipe. It is not attached to user hardware or software, and is sent exclusively
    // to *.zealdocs.org hosts.
    QString installId;

    ProxyType proxyType = ProxyType::System;
    QString proxyHost;
    quint16 proxyPort;
    bool proxyAuthenticate;
    QString proxyUserName;
    QString proxyPassword;
    bool isIgnoreSslErrorsEnabled;

    // Other
    QString docsetPath;
    QString expandedDocsetPath() const;
    QString expandedCustomCssFile() const;

    explicit Settings(QObject *parent = nullptr);
    ~Settings() override;

    // Helper functions.
    bool isDarkModeEnabled() const;
    bool isTrayActive() const;

#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    using ColorScheme = Qt::ColorScheme;
#else
    enum class ColorScheme {
        Unknown,
        Light,
        Dark,
    };
#endif

    static ColorScheme colorScheme();

#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    void applyColorScheme() const;
#endif

    void load();
    void save();

    // Must run before QApplication is constructed, which is when Qt WebEngine inspects the
    // requested graphics API. The overload applies the given backend regardless of environment.
    static void applyRenderingBackend();
    static void applyRenderingBackend(RenderingBackend backend);

signals:
    void updated();

private:
    static void migrate(QSettings *settings);

    static std::unique_ptr<QSettings> qsettings();
    static RenderingBackend readRenderingBackend(QSettings *settings);
};

} // namespace Zeal::Core

QDataStream &operator<<(QDataStream &out, Zeal::Core::Settings::ContentAppearance policy);
QDataStream &operator>>(QDataStream &in, Zeal::Core::Settings::ContentAppearance &policy);

QDataStream &operator<<(QDataStream &out, Zeal::Core::Settings::ExternalLinkPolicy policy);
QDataStream &operator>>(QDataStream &in, Zeal::Core::Settings::ExternalLinkPolicy &policy);

QDataStream &operator<<(QDataStream &out, Zeal::Core::Settings::RenderingBackend backend);
QDataStream &operator>>(QDataStream &in, Zeal::Core::Settings::RenderingBackend &backend);

QDataStream &operator<<(QDataStream &out, Zeal::Core::Settings::TrayIconStyle style);
QDataStream &operator>>(QDataStream &in, Zeal::Core::Settings::TrayIconStyle &style);

Q_DECLARE_METATYPE(Zeal::Core::Settings::ContentAppearance)
Q_DECLARE_METATYPE(Zeal::Core::Settings::ExternalLinkPolicy)
Q_DECLARE_METATYPE(Zeal::Core::Settings::RenderingBackend)
Q_DECLARE_METATYPE(Zeal::Core::Settings::TrayIconStyle)

#endif // ZEAL_CORE_SETTINGS_H
