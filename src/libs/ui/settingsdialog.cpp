// Copyright (C) Oleg Shparber, et al. <https://zealdocs.org>
// Copyright (C) 2013-2014 Jerzy Kozera
// SPDX-License-Identifier: GPL-3.0-or-later

#include "settingsdialog.h"
#include "ui_settingsdialog.h"

#include <browser/settings.h>
#include <browser/webview.h>
#include <core/application.h>
#include <core/pathutils.h>
#include <core/settings.h>
#include <qxtglobalshortcut/qxtglobalshortcut.h>

#include <QDir>
#include <QFileDialog>
#include <QWebEngineProfile>
#include <QWebEngineSettings>

#include <array>

namespace Zeal::WidgetUi {

namespace {
// QFontDatabase::standardSizes() lacks some sizes, like 13, which QtWK uses by default.
constexpr std::array AvailableFontSizes = {9,  10, 11, 12, 13, 14, 15, 16, 17, 18, 20, 22, 24,
                                           26, 28, 30, 32, 34, 36, 40, 44, 48, 56, 64, 72};
constexpr std::array BasicFontFamilies = {QWebEngineSettings::SerifFont,
                                          QWebEngineSettings::SansSerifFont,
                                          QWebEngineSettings::FixedFont};
} // namespace

SettingsDialog::SettingsDialog(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::SettingsDialog())
{
    ui->setupUi(this);

    // Setup signals & slots
    connect(ui->buttonBox, &QDialogButtonBox::accepted, this, &SettingsDialog::saveSettings);
    connect(ui->buttonBox, &QDialogButtonBox::rejected, this, &SettingsDialog::loadSettings);
    connect(ui->buttonBox, &QDialogButtonBox::clicked, this, [this](QAbstractButton *button) {
        if (button == ui->buttonBox->button(QDialogButtonBox::Apply)) {
            saveSettings();
        }
    });

    // System tray
    using TrayIconStyle = Core::Settings::TrayIconStyle;
    ui->trayIconStyleComboBox->addItem(tr("Automatic"), QVariant::fromValue(TrayIconStyle::Automatic));
    ui->trayIconStyleComboBox->addItem(tr("Colorful"), QVariant::fromValue(TrayIconStyle::Colorful));
    ui->trayIconStyleComboBox->addItem(tr("Monochrome Light"), QVariant::fromValue(TrayIconStyle::MonochromeLight));
    ui->trayIconStyleComboBox->addItem(tr("Monochrome Dark"), QVariant::fromValue(TrayIconStyle::MonochromeDark));
    ui->trayIconStyleComboBox->setToolTip(
        tr("Automatic lets the desktop tint a monochrome icon to match the panel. Choose a fixed style if the icon is "
           "hard to see."));

#if defined(Q_OS_MACOS) || defined(Q_OS_WIN)
    // The platform dictates the icon: a template image on macOS, the full-color
    // window icon on Windows.
    ui->trayIconStyleLabel->hide();
    ui->trayIconStyleComboBox->hide();
#endif

    // Fonts
    ui->defaultFontComboBox->addItem(tr("Serif"), QStringLiteral("serif"));
    ui->defaultFontComboBox->addItem(tr("Sans-serif"), QStringLiteral("sans-serif"));
    ui->defaultFontComboBox->addItem(tr("Monospace"), QStringLiteral("monospace"));

    ui->minFontSizeComboBox->addItem(tr("None"), 0);
    for (const int fontSize : AvailableFontSizes) {
        ui->fontSizeComboBox->addItem(QString::number(fontSize), fontSize);
        ui->fixedFontSizeComboBox->addItem(QString::number(fontSize), fontSize);
        ui->minFontSizeComboBox->addItem(QString::number(fontSize), fontSize);
    }

    for (const int percentage : Browser::WebView::availableZoomLevels()) {
        ui->defaultZoomComboBox->addItem(QStringLiteral("%1%").arg(percentage), percentage);
    }

    // Rendering
    using RenderingBackend = Core::Settings::RenderingBackend;
    ui->renderingBackendComboBox->addItem(tr("Automatic"), QVariant::fromValue(RenderingBackend::Automatic));
#if defined(Q_OS_WIN) || defined(Q_OS_MACOS)
    // Elsewhere Qt already defaults to OpenGL, so the option would be a no-op.
    ui->renderingBackendComboBox->addItem(tr("OpenGL"), QVariant::fromValue(RenderingBackend::OpenGL));
    ui->renderingBackendComboBox->setToolTip(
        tr("Automatic uses the platform's hardware acceleration. Try OpenGL if pages come up blank or garbled, and "
           "Software if that does not help."));
#else
    ui->renderingBackendComboBox->setToolTip(
        tr("Automatic uses the platform's hardware acceleration. Try Software if pages come up blank or garbled."));
#endif
    ui->renderingBackendComboBox->addItem(tr("Software"), QVariant::fromValue(RenderingBackend::Software));

    // Fix tab order.
    setTabOrder(ui->defaultFontComboBox, ui->fontSizeComboBox);
    setTabOrder(ui->fontSizeComboBox, ui->serifFontComboBox);

    // Disable global shortcut settings if not supported.
    if (!QxtGlobalShortcut::isSupported()) {
        ui->globalHotKeyGroupBox->setEnabled(false);
        ui->globalHotKeyGroupBox->setToolTip(tr("Global shortcuts are not supported on the current platform."));
    }

    QWebEngineSettings *webSettings = Browser::Settings::defaultProfile()->settings();

    auto syncStandardFont = [this, webSettings](QWebEngineSettings::FontFamily fontFamily, const QFont &font) {
        const int index = ui->defaultFontComboBox->currentIndex();
        if (BasicFontFamilies.at(index) == fontFamily) {
            webSettings->setFontFamily(QWebEngineSettings::StandardFont, font.family());
        }
    };

    connect(ui->defaultFontComboBox, &QComboBox::currentIndexChanged, this, [webSettings](int index) {
        const QString fontFamily = webSettings->fontFamily(BasicFontFamilies.at(index));
        webSettings->setFontFamily(QWebEngineSettings::StandardFont, fontFamily);
    });

    connect(ui->serifFontComboBox,
            &QFontComboBox::currentFontChanged,
            this,
            [webSettings, syncStandardFont](const QFont &font) {
        webSettings->setFontFamily(QWebEngineSettings::SerifFont, font.family());
        syncStandardFont(QWebEngineSettings::SerifFont, font);
    });
    connect(ui->sansSerifFontComboBox,
            &QFontComboBox::currentFontChanged,
            this,
            [webSettings, syncStandardFont](const QFont &font) {
        webSettings->setFontFamily(QWebEngineSettings::SansSerifFont, font.family());
        syncStandardFont(QWebEngineSettings::SansSerifFont, font);
    });
    connect(ui->fixedFontComboBox,
            &QFontComboBox::currentFontChanged,
            this,
            [webSettings, syncStandardFont](const QFont &font) {
        webSettings->setFontFamily(QWebEngineSettings::FixedFont, font.family());
        syncStandardFont(QWebEngineSettings::FixedFont, font);
    });

    connect(ui->fontSizeComboBox, &QComboBox::currentIndexChanged, this, [webSettings](int index) {
        webSettings->setFontSize(QWebEngineSettings::DefaultFontSize, AvailableFontSizes.at(index));
    });
    connect(ui->fixedFontSizeComboBox, &QComboBox::currentIndexChanged, this, [webSettings](int index) {
        webSettings->setFontSize(QWebEngineSettings::DefaultFixedFontSize, AvailableFontSizes.at(index));
    });
    connect(ui->minFontSizeComboBox, &QComboBox::currentIndexChanged, this, [webSettings](int index) {
        const int fontSize = index == 0 ? 0 : AvailableFontSizes.at(index - 1);
        webSettings->setFontSize(QWebEngineSettings::MinimumFontSize, fontSize);
    });

    loadSettings();
}

SettingsDialog::~SettingsDialog()
{
    delete ui;
}

void SettingsDialog::chooseCustomCssFile()
{
    const QString currentPath = Core::Detail::expandTildePath(QDir::fromNativeSeparators(ui->customCssFileEdit->text()),
                                                              QDir::homePath());
    const QString file = QFileDialog::getOpenFileName(this,
                                                      tr("Choose CSS File"),
                                                      currentPath,
                                                      tr("CSS Files (*.css);;All Files (*.*)"));
    if (file.isEmpty()) {
        return;
    }

    ui->customCssFileEdit->setText(QDir::toNativeSeparators(file));
}

void SettingsDialog::chooseDocsetStoragePath()
{
    const QString currentPath = Core::Detail::expandTildePath(QDir::fromNativeSeparators(ui->docsetStorageEdit->text()),
                                                              QDir::homePath());
    // NOLINTNEXTLINE(misc-const-correctness): reassigned under #ifdef PORTABLE_BUILD.
    QString path = QFileDialog::getExistingDirectory(this, tr("Open Directory"), currentPath);
    if (path.isEmpty()) {
        return;
    }

#ifdef PORTABLE_BUILD
    // Use relative path if selected directory is under the application binary path.
    if (path.startsWith(QCoreApplication::applicationDirPath() + QLatin1String("/"))) {
        const QDir appDirPath(QCoreApplication::applicationDirPath());
        path = appDirPath.relativeFilePath(path);
    }
#endif

    ui->docsetStorageEdit->setText(QDir::toNativeSeparators(path));
}

void SettingsDialog::loadSettings()
{
    const Core::Settings *const settings = Core::Application::instance()->settings();

    // General Tab
    ui->startMinimizedCheckBox->setChecked(settings->startMinimized);
    ui->checkForUpdateCheckBox->setChecked(settings->checkForUpdate);

    ui->systrayGroupBox->setChecked(settings->showSystrayIcon);
    // Fall back to the first entry if the stored style is not a known value.
    ui->trayIconStyleComboBox->setCurrentIndex(
        qMax(0, ui->trayIconStyleComboBox->findData(QVariant::fromValue(settings->trayIconStyle))));
    ui->minimizeToSystrayCheckBox->setChecked(settings->minimizeToSystray);
    ui->hideToSystrayCheckBox->setChecked(settings->hideOnClose);

    ui->toolButton->setKeySequence(settings->showShortcut);

    ui->docsetStorageEdit->setText(QDir::toNativeSeparators(settings->docsetPath));

    // Tabs Tab
    ui->openNewTabAfterActive->setChecked(settings->openNewTabAfterActive);
    ui->showTabCloseButton->setChecked(settings->showTabCloseButton);

    // Search Tab
    ui->fuzzySearchCheckBox->setChecked(settings->isFuzzySearchEnabled);

    // Content Tab
    for (int i = 0; i < ui->defaultFontComboBox->count(); ++i) {
        if (ui->defaultFontComboBox->itemData(i).toString() == settings->defaultFontFamily) {
            ui->defaultFontComboBox->setCurrentIndex(i);
            break;
        }
    }
    ui->serifFontComboBox->setCurrentText(settings->serifFontFamily);
    ui->sansSerifFontComboBox->setCurrentText(settings->sansSerifFontFamily);
    ui->fixedFontComboBox->setCurrentText(settings->fixedFontFamily);

    ui->fontSizeComboBox->setCurrentText(QString::number(settings->defaultFontSize));
    ui->fixedFontSizeComboBox->setCurrentText(QString::number(settings->defaultFixedFontSize));
    ui->minFontSizeComboBox->setCurrentText(QString::number(settings->minimumFontSize));
    // Combo box indices mirror WebView::availableZoomLevels().
    ui->defaultZoomComboBox->setCurrentIndex(Browser::WebView::nearestZoomLevel(settings->defaultZoomPercentage));

    switch (settings->contentAppearance) {
    case Core::Settings::ContentAppearance::Automatic:
        ui->appearanceAutoRadioButton->setChecked(true);
        break;
    case Core::Settings::ContentAppearance::Light:
        ui->appearanceLightRadioButton->setChecked(true);
        break;
    case Core::Settings::ContentAppearance::Dark:
        ui->appearanceDarkRadioButton->setChecked(true);
        break;
    }

    ui->highlightOnNavigateCheckBox->setChecked(settings->isHighlightOnNavigateEnabled);
    ui->customCssFileEdit->setText(QDir::toNativeSeparators(settings->customCssFile));

    switch (settings->externalLinkPolicy) {
    case Core::Settings::ExternalLinkPolicy::Ask:
        ui->radioExternalLinkAsk->setChecked(true);
        break;
    case Core::Settings::ExternalLinkPolicy::Open:
        ui->radioExternalLinkOpen->setChecked(true);
        break;
    case Core::Settings::ExternalLinkPolicy::OpenInSystemBrowser:
        ui->radioExternalLinkOpenDesktop->setChecked(true);
        break;
    }

    ui->useSmoothScrollingCheckBox->setChecked(settings->isSmoothScrollingEnabled);
    // Fall back to the first entry if the stored backend is not a known value.
    ui->renderingBackendComboBox->setCurrentIndex(
        qMax(0, ui->renderingBackendComboBox->findData(QVariant::fromValue(settings->renderingBackend))));

    // Network Tab
    switch (settings->proxyType) {
    case Core::Settings::ProxyType::None:
        ui->noProxySettings->setChecked(true);
        break;
    case Core::Settings::ProxyType::System:
        ui->systemProxySettings->setChecked(true);
        break;
    case Core::Settings::ProxyType::Http:
        ui->manualProxySettings->setChecked(true);
        ui->proxyTypeHttpRadioButton->setChecked(true);
        break;
    case Core::Settings::ProxyType::Socks5:
        ui->manualProxySettings->setChecked(true);
        ui->proxyTypeSocks5RadioButton->setChecked(true);
        break;
    }

    ui->proxyHostEdit->setText(settings->proxyHost);
    ui->proxyPortEdit->setValue(settings->proxyPort);
    ui->proxyRequiresAuthCheckBox->setChecked(settings->proxyAuthenticate);
    ui->proxyUsernameEdit->setText(settings->proxyUserName);
    ui->proxyPasswordEdit->setText(settings->proxyPassword);

    ui->ignoreSslErrorsCheckBox->setChecked(settings->isIgnoreSslErrorsEnabled);
}

void SettingsDialog::saveSettings()
{
    Core::Settings *const settings = Core::Application::instance()->settings();

    // General Tab
    settings->startMinimized = ui->startMinimizedCheckBox->isChecked();
    settings->checkForUpdate = ui->checkForUpdateCheckBox->isChecked();

    settings->showSystrayIcon = ui->systrayGroupBox->isChecked();
    settings->trayIconStyle = ui->trayIconStyleComboBox->currentData().value<Core::Settings::TrayIconStyle>();
    settings->minimizeToSystray = ui->minimizeToSystrayCheckBox->isChecked();
    settings->hideOnClose = ui->hideToSystrayCheckBox->isChecked();

    settings->showShortcut = ui->toolButton->keySequence();

    settings->docsetPath = QDir::fromNativeSeparators(ui->docsetStorageEdit->text());

    // Tabs Tab
    settings->openNewTabAfterActive = ui->openNewTabAfterActive->isChecked();
    settings->showTabCloseButton = ui->showTabCloseButton->isChecked();

    // Search Tab
    settings->isFuzzySearchEnabled = ui->fuzzySearchCheckBox->isChecked();

    // Content Tab
#if QT_VERSION < QT_VERSION_CHECK(6, 7, 0)
    // Applying dark mode requires restart.
    ui->appearanceLabel->setText(tr("Appearance (requires restart):"));
#endif

    settings->defaultFontFamily = ui->defaultFontComboBox->currentData().toString();
    settings->serifFontFamily = ui->serifFontComboBox->currentText();
    settings->sansSerifFontFamily = ui->sansSerifFontComboBox->currentText();
    settings->fixedFontFamily = ui->fixedFontComboBox->currentText();

    settings->defaultFontSize = ui->fontSizeComboBox->currentData().toInt();
    settings->defaultFixedFontSize = ui->fixedFontSizeComboBox->currentData().toInt();
    settings->minimumFontSize = ui->minFontSizeComboBox->currentData().toInt();
    settings->defaultZoomPercentage = ui->defaultZoomComboBox->currentData().toInt();

    if (ui->appearanceAutoRadioButton->isChecked()) {
        settings->contentAppearance = Core::Settings::ContentAppearance::Automatic;
    } else if (ui->appearanceLightRadioButton->isChecked()) {
        settings->contentAppearance = Core::Settings::ContentAppearance::Light;
    } else if (ui->appearanceDarkRadioButton->isChecked()) {
        settings->contentAppearance = Core::Settings::ContentAppearance::Dark;
    }

    settings->isHighlightOnNavigateEnabled = ui->highlightOnNavigateCheckBox->isChecked();
    settings->customCssFile = QDir::fromNativeSeparators(ui->customCssFileEdit->text());

    if (ui->radioExternalLinkAsk->isChecked()) {
        settings->externalLinkPolicy = Core::Settings::ExternalLinkPolicy::Ask;
    } else if (ui->radioExternalLinkOpen->isChecked()) {
        settings->externalLinkPolicy = Core::Settings::ExternalLinkPolicy::Open;
    } else if (ui->radioExternalLinkOpenDesktop->isChecked()) {
        settings->externalLinkPolicy = Core::Settings::ExternalLinkPolicy::OpenInSystemBrowser;
    }

    settings->isSmoothScrollingEnabled = ui->useSmoothScrollingCheckBox->isChecked();
    settings->renderingBackend = ui->renderingBackendComboBox->currentData().value<Core::Settings::RenderingBackend>();

    // Network Tab
    // Proxy settings
    if (ui->noProxySettings->isChecked()) {
        settings->proxyType = Core::Settings::ProxyType::None;
    } else if (ui->systemProxySettings->isChecked()) {
        settings->proxyType = Core::Settings::ProxyType::System;
    } else if (ui->manualProxySettings->isChecked()) {
        if (ui->proxyTypeSocks5RadioButton->isChecked()) {
            settings->proxyType = Core::Settings::ProxyType::Socks5;
        } else {
            settings->proxyType = Core::Settings::ProxyType::Http;
        }
    }

    settings->proxyHost = ui->proxyHostEdit->text();
    settings->proxyPort = ui->proxyPortEdit->text().toUShort();
    settings->proxyAuthenticate = ui->proxyRequiresAuthCheckBox->isChecked();
    settings->proxyUserName = ui->proxyUsernameEdit->text();
    settings->proxyPassword = ui->proxyPasswordEdit->text();

    settings->isIgnoreSslErrorsEnabled = ui->ignoreSslErrorsCheckBox->isChecked();

#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    // Must precede save(), so that updated() is emitted with the effective scheme.
    settings->applyColorScheme();
#endif

    settings->save();
}

} // namespace Zeal::WidgetUi
