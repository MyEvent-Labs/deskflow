/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 MyEvent Labs
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "TroubleshootingReport.h"

#include "common/Constants.h"
#include "common/PlatformInfo.h"
#include "common/Settings.h"
#include "common/UrlConstants.h"
#include "common/VersionInfo.h"

#include <QDateTime>
#include <QDir>
#include <QGuiApplication>
#include <QHostAddress>
#include <QNetworkInterface>
#include <QScreen>
#include <QStringList>
#include <QSysInfo>

namespace deskflow::gui {

namespace {

QString line(const QString &name, const QString &value)
{
  return QStringLiteral("- %1: %2").arg(name, value.isEmpty() ? QStringLiteral("(not set)") : value);
}

QString yesNo(bool value)
{
  return value ? QStringLiteral("yes") : QStringLiteral("no");
}

} // namespace

QString TroubleshootingReport::build(const TroubleshootingData &data)
{
  const auto home = QDir::homePath();

  QStringList state;
  state.append(line(QStringLiteral("Mode"), data.mode));
  state.append(line(QStringLiteral("Core process"), data.processState));
  state.append(line(QStringLiteral("Connection"), data.connectionState));
  state.append(line(QStringLiteral("TLS enabled"), yesNo(Settings::value(Settings::Security::TlsEnabled).toBool())));
  state.append(line(QStringLiteral("Port"), Settings::value(Settings::Core::Port).toString()));
  state.append(line(QStringLiteral("Log level"), Settings::logLevelText()));

  Sections sections;
  sections.append({QStringLiteral("System"), systemSection()});
  sections.append({QStringLiteral("Displays"), displaySection()});
  sections.append({QStringLiteral("Network addresses"), networkSection()});
  sections.append({QStringLiteral("State"), state.join('\n')});
  sections.append({QStringLiteral("Settings changed from the defaults"), settingsSection()});
  if (!data.serverLayout.trimmed().isEmpty()) {
    sections.append(
        {QStringLiteral("Server configuration"), QStringLiteral("```\n%1\n```").arg(data.serverLayout.trimmed())}
    );
  }

  for (auto &section : sections)
    section.second = redact(section.second, home);

  const auto totalLines = data.log.isEmpty() ? qsizetype(0) : data.log.count('\n') + 1;
  return format(sections, redact(lastLines(data.log, kMaxLogLines), home), totalLines);
}

QString TroubleshootingReport::format(const Sections &sections, const QString &log, qsizetype totalLogLines)
{
  QStringList out;
  out.append(QStringLiteral("# %1 troubleshooting report").arg(QString::fromUtf8(kAppName)));
  out.append(QString());
  out.append(QStringLiteral("Generated %1. Source code: %2")
                 .arg(QDateTime::currentDateTimeUtc().toString(Qt::ISODate), kUrlApp));

  for (const auto &[title, body] : sections) {
    out.append(QString());
    out.append(QStringLiteral("## %1").arg(title));
    out.append(QString());
    out.append(body.isEmpty() ? QStringLiteral("(nothing to report)") : body);
  }

  const auto shownLines = log.isEmpty() ? qsizetype(0) : log.count('\n') + 1;
  out.append(QString());
  out.append(QStringLiteral("## Log (last %1 of %2 lines)").arg(shownLines).arg(totalLogLines));
  out.append(QString());
  out.append(QStringLiteral("```"));
  out.append(log.isEmpty() ? QStringLiteral("(the log is empty)") : log);
  out.append(QStringLiteral("```"));
  out.append(QString());

  return out.join('\n');
}

QString TroubleshootingReport::redact(const QString &text, const QString &homePath)
{
  if (homePath.size() < 2)
    return text;

  auto result = text;
  result.replace(QDir::toNativeSeparators(homePath), QStringLiteral("~"), Qt::CaseInsensitive);
  result.replace(QDir::fromNativeSeparators(homePath), QStringLiteral("~"), Qt::CaseInsensitive);
  return result;
}

QString TroubleshootingReport::lastLines(const QString &text, qsizetype maxLines)
{
  if (maxLines <= 0)
    return {};

  const auto lines = text.split('\n');
  if (lines.size() <= maxLines)
    return text;

  return lines.mid(lines.size() - maxLines).join('\n');
}

bool TroubleshootingReport::isSecretKey(const QString &key)
{
  return key.contains(QStringLiteral("token"), Qt::CaseInsensitive);
}

QString TroubleshootingReport::systemSection()
{
  QStringList out;
  out.append(line(
      QStringLiteral("App"), QStringLiteral("%1 %2 (%3), %4")
                                 .arg(
                                     QString::fromUtf8(kAppName), QString::fromUtf8(kVersion),
                                     QString::fromUtf8(kVersionGitSha), QString::fromUtf8(kEditionName)
                                 )
  ));
  out.append(line(
      QStringLiteral("Qt"),
      QStringLiteral("%1 (built with %2)").arg(QString::fromUtf8(qVersion()), QStringLiteral(QT_VERSION_STR))
  ));
  out.append(line(
      QStringLiteral("Operating system"),
      QStringLiteral("%1, kernel %2 %3")
          .arg(QSysInfo::prettyProductName(), QSysInfo::kernelType(), QSysInfo::kernelVersion())
  ));
  out.append(line(
      QStringLiteral("CPU"),
      QStringLiteral("%1 (app built for %2)").arg(QSysInfo::currentCpuArchitecture(), QSysInfo::buildCpuArchitecture())
  ));
  out.append(line(QStringLiteral("Qt platform"), QGuiApplication::platformName()));

  if (!deskflow::platform::isWindows() && !deskflow::platform::isMac()) {
    out.append(line(QStringLiteral("Session type"), qEnvironmentVariable("XDG_SESSION_TYPE")));
    out.append(line(QStringLiteral("Desktop"), qEnvironmentVariable("XDG_CURRENT_DESKTOP")));
    out.append(line(QStringLiteral("Flatpak"), yesNo(deskflow::platform::isFlatpak())));
    out.append(line(QStringLiteral("Snap"), yesNo(deskflow::platform::isSnap())));
  }

  out.append(line(QStringLiteral("Portable mode"), yesNo(Settings::isPortableMode())));
  out.append(line(QStringLiteral("Settings file"), Settings::settingsFile()));
  return out.join('\n');
}

QString TroubleshootingReport::displaySection()
{
  QStringList out;
  const auto screens = QGuiApplication::screens();
  for (const auto *screen : screens) {
    const auto g = screen->geometry();
    out.append(QStringLiteral("- %1: %2x%3 at %4,%5, scale %6")
                   .arg(screen->name())
                   .arg(g.width())
                   .arg(g.height())
                   .arg(g.x())
                   .arg(g.y())
                   .arg(screen->devicePixelRatio()));
  }
  return out.join('\n');
}

QString TroubleshootingReport::networkSection()
{
  QStringList out;
  const auto addresses = QNetworkInterface::allAddresses();
  for (const auto &address : addresses) {
    if (address.isLoopback() || address.isLinkLocal())
      continue;
    out.append(QStringLiteral("- %1").arg(address.toString()));
  }
  return out.join('\n');
}

QString TroubleshootingReport::settingsSection()
{
  QStringList out;
  const auto keys = Settings::validKeys();
  for (const auto &key : keys) {
    if (key.contains('%') || key == Settings::Gui::WindowGeometry)
      continue;

    const auto value = Settings::value(key).toString();
    if (value == Settings::defaultValue(key).toString())
      continue;

    out.append(QStringLiteral("- %1 = %2").arg(key, isSecretKey(key) ? QStringLiteral("(hidden)") : value));
  }
  return out.join('\n');
}

} // namespace deskflow::gui
