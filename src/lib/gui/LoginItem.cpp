/*
 * KVMspace -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 MyEvent Labs
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "LoginItem.h"

#include "common/Constants.h"
#include "common/Settings.h"

#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>

namespace kvmspace::gui::loginitem {

namespace {

QString appPath()
{
  // An AppImage is mounted at a new path on every start, the image itself is the thing to run
  const auto appImage = qEnvironmentVariable("APPIMAGE");
  if (!appImage.isEmpty())
    return appImage;
  return QCoreApplication::applicationFilePath();
}

[[maybe_unused]] bool writeFile(const QString &path, const QString &content)
{
  if (!QDir().mkpath(QFileInfo(path).absolutePath())) {
    qWarning("start at sign in: could not create the folder for %s", qUtf8Printable(path));
    return false;
  }

  if (QFile existing(path); existing.open(QIODevice::ReadOnly) && existing.readAll() == content.toUtf8())
    return true;

  QSaveFile file(path);
  if (!file.open(QIODevice::WriteOnly) || file.write(content.toUtf8()) < 0 || !file.commit()) {
    qWarning("start at sign in: could not write %s", qUtf8Printable(path));
    return false;
  }
  qInfo("start at sign in: on (%s)", qUtf8Printable(path));
  return true;
}

[[maybe_unused]] bool removeFile(const QString &path)
{
  if (!QFile::exists(path))
    return true;
  if (!QFile::remove(path)) {
    qWarning("start at sign in: could not remove %s", qUtf8Printable(path));
    return false;
  }
  qInfo("start at sign in: off");
  return true;
}

#if defined(Q_OS_WIN)

const auto kRunKey = QStringLiteral("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run");

bool applyPlatform(bool enabled)
{
  QSettings run(kRunKey, QSettings::NativeFormat);
  const auto name = QString::fromLatin1(kAppName);
  if (!enabled) {
    if (run.contains(name)) {
      run.remove(name);
      qInfo("start at sign in: off");
    }
  } else {
    const auto exe = QDir::toNativeSeparators(appPath());
    const auto command = QStringLiteral("\"%1\" --%2").arg(exe, kBackgroundOption);
    if (run.value(name).toString() != command) {
      run.setValue(name, command);
      qInfo("start at sign in: on");
    }
  }
  run.sync();
  if (run.status() != QSettings::NoError) {
    qWarning("start at sign in: could not change the Windows startup entry");
    return false;
  }
  return true;
}

#elif defined(Q_OS_MACOS)

const auto kPlist = QStringLiteral(R"(<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
  <key>Label</key>
  <string>%1.login</string>
  <key>ProgramArguments</key>
  <array>
    <string>%2</string>
    <string>--%3</string>
  </array>
  <key>RunAtLoad</key>
  <true/>
  <key>ProcessType</key>
  <string>Interactive</string>
</dict>
</plist>
)");

QString entryPath()
{
  const auto id = QString::fromLatin1(kRevFqdnName);
  return QStringLiteral("%1/Library/LaunchAgents/%2.login.plist").arg(QDir::homePath(), id);
}

bool applyPlatform(bool enabled)
{
  if (!enabled)
    return removeFile(entryPath());

  const auto plist = kPlist.arg(QString::fromLatin1(kRevFqdnName), appPath().toHtmlEscaped(), kBackgroundOption);
  return writeFile(entryPath(), plist);
}

#else

const auto kDesktopEntry = QStringLiteral(R"([Desktop Entry]
Type=Application
Name=%1
Exec="%2" --%3
Icon=%4
Terminal=false
X-GNOME-Autostart-enabled=true
)");

QString entryPath()
{
  const auto configDir = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
  return QStringLiteral("%1/autostart/%2.desktop").arg(configDir, QString::fromLatin1(kRevFqdnName));
}

bool applyPlatform(bool enabled)
{
  if (!enabled)
    return removeFile(entryPath());

  auto exec = appPath();
  exec.replace(QLatin1Char('\\'), QStringLiteral("\\\\")).replace(QLatin1Char('"'), QStringLiteral("\\\""));
  const auto name = QString::fromLatin1(kAppName);
  const auto icon = QString::fromLatin1(kRevFqdnName);
  return writeFile(entryPath(), kDesktopEntry.arg(name, exec, kBackgroundOption, icon));
}

#endif

} // namespace

bool isSupported()
{
  if (Settings::isPortableMode())
    return false;
#if defined(Q_OS_MACOS)
  // A copy on a disk image or in Downloads is moved or deleted later, do not point a login entry at it
  return QCoreApplication::applicationFilePath().contains(QStringLiteral("/Applications/"));
#else
  return true;
#endif
}

bool apply(bool enabled)
{
  if (!isSupported()) {
    qDebug("start at sign in: not available for this copy of the app");
    return false;
  }
  return applyPlatform(enabled);
}

} // namespace kvmspace::gui::loginitem
