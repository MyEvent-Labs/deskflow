/*
 * KVMspace -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2024 Chris Rizzitello <sithord48@gmail.com>
 * SPDX-FileCopyrightText: (C) 2012 - 2024 Synergy App Ltd
 * SPDX-FileCopyrightText: (C) 2008 Volker Lanz <vl@fidra.de>
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "common/Constants.h"
#include "common/ExitCodes.h"
#include "common/I18N.h"
#include "common/PlatformInfo.h"
#include "common/Settings.h"
#include "common/UrlConstants.h"
#include "common/VersionInfo.h"
#include "gui/Diagnostic.h"
#include "gui/LoginItem.h"
#include "gui/MainWindow.h"
#include "gui/Messages.h"
#include "gui/StyleUtils.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QDesktopServices>
#include <QLocalSocket>
#include <QMessageBox>
#include <QProcess>
#include <QPushButton>
#include <QSharedMemory>
#include <QTimer>
#include <QUrl>

#if defined(Q_OS_MACOS)
#include <Carbon/Carbon.h>
#include <cstdlib>
#endif

#if defined(Q_OS_UNIX) && defined(QT_DEBUG)
#include <QLoggingCategory>
#endif

#if !defined(Q_OS_MACOS) && !defined(Q_OS_WIN)
#include "platform/XDGPortalRegistry.h"
#endif

using namespace kvmspace::gui;

#if defined(Q_OS_MACOS)
enum class AccessibilityChoice
{
  Granted,
  Continue,
  Quit
};
AccessibilityChoice requestMacAccessibility();
#endif

const static auto kHeader = QStringLiteral("%1: %2\n").arg(kAppName, kDisplayVersion);

int main(int argc, char *argv[])
{
#if defined(Q_OS_UNIX) && defined(QT_DEBUG)
  // Fixes Fedora bug where qDebug() messages aren't printed.
  QLoggingCategory::setFilterRules(QStringLiteral("*.debug=true\nqt.*=false"));
#endif

#if !defined(Q_OS_MACOS) && !defined(Q_OS_WIN)
  if (QT_VERSION < QT_VERSION_CHECK(6, 10, 0))
    kvmspace::platform::setAppId();
#endif

  QCoreApplication::setApplicationName(kAppName);
  QCoreApplication::setOrganizationName(kAppName);
  QCoreApplication::setApplicationVersion(kVersion);
  QCoreApplication::setOrganizationDomain(kOrgDomain); // used in prefix, can't be a url
  QGuiApplication::setDesktopFileName(kRevFqdnName);

  QApplication app(argc, argv);

  // Ensure the I18N object is made before strings
  QTextStream(stdout) << "initial language: " << I18N::currentLanguage() << '\n';

  // Add Command Line Options
  auto helpOption = QCommandLineOption({"h", "help"}, "Display Help on the command line");
  auto versionOption = QCommandLineOption({"v", "version"}, "Display version information");
  auto resetOption = QCommandLineOption("reset", "Reset all settings");
  auto backgroundOption = QCommandLineOption(loginitem::kBackgroundOption, "Start in the background");

  QCommandLineParser parser;
  parser.setSingleDashWordOptionMode(QCommandLineParser::ParseAsLongOptions);
  parser.addOption(helpOption);
  parser.addOption(versionOption);
  parser.addOption(resetOption);
  parser.addOption(backgroundOption);
  parser.parse(QCoreApplication::arguments());

  if (!parser.errorText().isEmpty()) {
    qCritical().noquote() << parser.errorText() << "\nUse --help for more information.";
    return s_exitArgs;
  }

  if (parser.isSet(helpOption)) {
    QTextStream(stdout) << kHeader << QStringLiteral("  %1\n\n").arg(kAppDescription)
                        << parser.helpText().replace(QApplication::applicationFilePath(), kAppId);
    return s_exitSuccess;
  }

  if (parser.isSet(versionOption)) {
    QTextStream(stdout) << kHeader << kLegalNotices << Qt::endl;
    return s_exitSuccess;
  }

  const auto shmId = QStringLiteral("%1-gui").arg(kAppId);
  // Create a shared memory segment with a unique key
  // This is to prevent a new instance from running if one is already running
  QSharedMemory sharedMemory(shmId);

  // Attempt to attach first and detach in order to clean up stale shm chunks
  // This can happen if the previous instance was killed or crashed
  if (sharedMemory.attach())
    sharedMemory.detach();

  // If we can create 1 byte of SHM we are the only instance
  if (!sharedMemory.create(1)) {
    // Ping the running instance to have it show itself
    QLocalSocket socket;
    socket.connectToServer(shmId, QLocalSocket::ReadOnly);
    if (!socket.waitForConnected()) {
      // If we can't connect to the other instance tell the user its running.
      // This should never happen but just incase we should show something
      QMessageBox::information(nullptr, kAppName, QObject::tr("%1 is already running").arg(kAppName));
    }
    socket.disconnectFromServer();
    qWarning("another copy of %s is already running, closing this one", kAppName);
    return s_exitDuplicate;
  }

  if (!kvmspace::platform::isMac() && qEnvironmentVariable("XDG_CURRENT_DESKTOP") != QLatin1String("KDE")) {
    QApplication::setStyle("fusion");
  }

  // Light, dark or follow the system, this also sets the fallback icon path and theme
  applyColorScheme(Settings::value(Settings::Gui::ColorScheme).toString());

  // Follow the operating system when it switches between light and dark
  QObject::connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, &app, [] {
    static bool applying = false;
    const auto scheme = Settings::value(Settings::Gui::ColorScheme).toString();
    if (applying || scheme == kColorSchemeDark || scheme == kColorSchemeLight)
      return;
    applying = true;
    applyColorScheme(scheme);
    applying = false;
  });

  qInstallMessageHandler(kvmspace::gui::messages::messageHandler);
  qInfo("%s v%s", kAppName, kDisplayVersion);

#if defined(Q_OS_MACOS)

  if (app.applicationDirPath().startsWith("/Volumes/")) {
    QString msgBody = QStringLiteral(
        "Please drag %1 to the Applications folder, "
        "and open it from there."
    );
    qWarning("started from a disk image (%s), closing", qUtf8Printable(app.applicationDirPath()));
    QMessageBox::information(nullptr, kAppName, msgBody.arg(kAppName));
    return s_exitFailed;
  }

  // Never close without saying why: a missing permission is explained on screen
  if (requestMacAccessibility() == AccessibilityChoice::Quit) {
    qInfo("closing: accessibility permission was not granted and the user chose to quit");
    return s_exitSuccess;
  }
#endif

  // --no-reset
  if (parser.isSet(resetOption)) {
    diagnostic::clearSettings(false);
  }

  // On by default, the user can switch it off in the settings
  loginitem::apply(Settings::value(Settings::Gui::StartAtLogin).toBool());

  MainWindow mainWindow;
  mainWindow.open(parser.isSet(backgroundOption));

  return QApplication::exec();
}

#if defined(Q_OS_MACOS)
namespace {

const auto kAccessibilitySettingsUrl =
    QStringLiteral("x-apple.systempreferences:com.apple.preference.security?Privacy_Accessibility");

QString macBundleId()
{
  if (CFBundleRef bundle = CFBundleGetMainBundle()) {
    if (CFStringRef id = CFBundleGetIdentifier(bundle))
      return QString::fromCFString(id);
  }
  return QString::fromLatin1(kRevFqdnName);
}

// Adds the app to the Accessibility list in System Settings, macOS may also show its own prompt
void registerForAccessibility()
{
  const void *keys[] = {kAXTrustedCheckOptionPrompt};
  const void *values[] = {kCFBooleanTrue};
  CFDictionaryRef options = CFDictionaryCreate(nullptr, keys, values, 1, nullptr, nullptr);
  AXIsProcessTrustedWithOptions(options);
  CFRelease(options);
}

void openAccessibilitySettings()
{
  registerForAccessibility();
  if (!QDesktopServices::openUrl(QUrl(kAccessibilitySettingsUrl)))
    qWarning("could not open the accessibility settings");
}

} // namespace

AccessibilityChoice requestMacAccessibility()
{
  // macOS only lets an app control the pointer and keyboard once the user has
  // allowed it under Privacy & Security > Accessibility. The permission is tied
  // to the exact build, so it has to be given again after an update that is not
  // signed with a Developer ID.
  if (AXIsProcessTrusted()) {
    qInfo("accessibility permission: granted");
    return AccessibilityChoice::Granted;
  }

  qWarning(
      "accessibility permission: not granted, asking for it (app id %s, path %s)", qUtf8Printable(macBundleId()),
      qUtf8Printable(QCoreApplication::applicationFilePath())
  );

  while (true) {
    QMessageBox box;
    box.setIcon(QMessageBox::Warning);
    box.setWindowTitle(kAppName);
    box.setText(QObject::tr("%1 needs Accessibility permission").arg(kAppName));
    const QStringList lines = {
        QObject::tr("macOS only lets %1 share the keyboard and mouse once you allow it.").arg(kAppName),
        QString(),
        QObject::tr("1. Choose Open Accessibility Settings."),
        QObject::tr("2. Switch on %1 in the list. If it is not listed, add it with the + button.").arg(kAppName),
        QObject::tr("3. Come back here. This message closes by itself when the permission is given."),
        QString(),
        QObject::tr("If %1 is already switched on, choose Reset Permission and switch it on again.").arg(kAppName)
    };
    box.setInformativeText(lines.join(QLatin1Char('\n')));
    const auto *openButton = box.addButton(QObject::tr("Open Accessibility Settings"), QMessageBox::ActionRole);
    const auto *resetButton = box.addButton(QObject::tr("Reset Permission"), QMessageBox::ActionRole);
    const auto *continueButton = box.addButton(QObject::tr("Continue Without It"), QMessageBox::AcceptRole);
    auto *quitButton = box.addButton(QObject::tr("Quit"), QMessageBox::RejectRole);
    box.setEscapeButton(quitButton);

    QTimer poll;
    poll.setInterval(1000);
    QObject::connect(&poll, &QTimer::timeout, &box, [&box] {
      if (AXIsProcessTrusted())
        box.done(0);
    });
    poll.start();
    box.exec();
    poll.stop();

    if (AXIsProcessTrusted()) {
      qInfo("accessibility permission: granted");
      return AccessibilityChoice::Granted;
    }

    const auto *clicked = box.clickedButton();
    if (clicked == openButton) {
      qInfo("accessibility permission: opening system settings");
      openAccessibilitySettings();
    } else if (clicked == resetButton) {
      const auto code = QProcess::execute(
          QStringLiteral("/usr/bin/tccutil"), {QStringLiteral("reset"), QStringLiteral("Accessibility"), macBundleId()}
      );
      if (code == 0)
        qInfo("accessibility permission: removed the old entry, asking again");
      else
        qWarning("accessibility permission: could not remove the old entry, tccutil returned %d", code);
      openAccessibilitySettings();
    } else if (clicked == continueButton) {
      qWarning("accessibility permission: not granted, continuing without it, sharing will not work until it is given");
      return AccessibilityChoice::Continue;
    } else {
      return AccessibilityChoice::Quit;
    }
  }
}
#endif
