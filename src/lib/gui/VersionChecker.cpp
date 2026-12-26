/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 MyEvent Labs
 * SPDX-FileCopyrightText: (C) 2012 Synergy App Ltd
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "VersionChecker.h"

#include "common/Settings.h"
#include "common/VersionInfo.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <climits>

namespace {
//! Give up on an update check that sends nothing for this long (ms)
const auto kCheckTimeout = 15000;
} // namespace

VersionChecker::VersionChecker(QObject *parent) : QObject(parent), m_network{new QNetworkAccessManager(this)}
{
  connect(m_network, &QNetworkAccessManager::finished, this, &VersionChecker::replyFinished, Qt::UniqueConnection);
}

void VersionChecker::checkLatest() const
{
  const QString url = Settings::value(Settings::Gui::UpdateCheckUrl).toString();
  qDebug("checking for updates at: %s", qPrintable(url));
  auto request = QNetworkRequest(url);
  auto userAgent = QString("%1 %2 on %3").arg(kAppName, kVersion, QSysInfo::prettyProductName());
  request.setHeader(QNetworkRequest::UserAgentHeader, userAgent);
  request.setRawHeader("Accept", "application/vnd.github+json, text/plain");
  request.setTransferTimeout(kCheckTimeout);
  m_network->get(request);
}

UpdateInfo VersionChecker::parseResponse(const QByteArray &body)
{
  static const QRegularExpression versionRe(QStringLiteral("^\\d+\\.\\d+\\.\\d+([.-][0-9A-Za-z.-]+)?$"));

  UpdateInfo info;
  const auto text = body.trimmed();
  QString version;

  if (text.startsWith('{')) {
    const auto doc = QJsonDocument::fromJson(text);
    if (!doc.isObject())
      return info;

    const auto release = doc.object();
    version = release.value(QStringLiteral("tag_name")).toString().trimmed();
    info.pageUrl = QUrl(release.value(QStringLiteral("html_url")).toString());
    info.notes = release.value(QStringLiteral("body")).toString();

    const auto assets = release.value(QStringLiteral("assets")).toArray();
    for (const auto &value : assets) {
      const auto object = value.toObject();
      UpdateAsset asset;
      asset.name = object.value(QStringLiteral("name")).toString();
      asset.url = QUrl(object.value(QStringLiteral("browser_download_url")).toString());
      asset.size = object.value(QStringLiteral("size")).toInteger();

      // the digest is published as "sha256:<hex>"
      const auto digest = object.value(QStringLiteral("digest")).toString();
      static const auto digestPrefix = QStringLiteral("sha256:");
      if (digest.startsWith(digestPrefix, Qt::CaseInsensitive))
        asset.sha256 = digest.mid(digestPrefix.size()).trimmed().toLower();

      if (asset.isValid())
        info.assets.append(asset);
    }
  } else {
    version = QString::fromUtf8(text);
  }

  if (version.startsWith('v', Qt::CaseInsensitive))
    version.remove(0, 1);

  if (versionRe.match(version).hasMatch())
    info.version = version;

  return info;
}

void VersionChecker::replyFinished(QNetworkReply *reply)
{
  reply->deleteLater();
  const auto httpStatus = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
  if (reply->error() != QNetworkReply::NoError) {
    qWarning("version check server error: %s", qPrintable(reply->errorString()));
    qWarning("error checking for updates, http status: %d", httpStatus);
    Q_EMIT checkFailed(reply->errorString());
    return;
  }

  qDebug("version check server success, http status: %d", httpStatus);

  const auto info = parseResponse(reply->readAll());
  if (!info.isValid()) {
    qWarning() << "version check response has no usable version";
    Q_EMIT checkFailed(tr("The update server sent a reply that could not be read."));
    return;
  }

  qDebug("version check response: %s", qPrintable(info.version));

  if (compareVersions(kVersion, info.version) > 0) {
    qWarning().noquote() //
        << QStringLiteral("current version %1 out of date, update available: %2").arg(kVersion, info.version);
    m_latest = info;
    Q_EMIT updateFound(info.version);
  } else {
    qDebug().noquote() << QStringLiteral("current version %1 is upto date").arg(kVersion);
    Q_EMIT upToDate();
  }
}

int VersionChecker::getStageVersion(QString stage)
{
  const char *stableName = "stable";
  const char *rcName = "rc";
  const char *betaName = "beta";

  // use max int for stable so it's always the highest value.
  const int stableValue = INT_MAX;
  const int rcValue = 2;
  const int betaValue = 1;
  const int otherValue = 0;

  if (stage.isEmpty() || stage == stableName) {
    return stableValue;
  } else if (stage.startsWith(rcName, Qt::CaseInsensitive)) {
    static QRegularExpression re("\\d*", QRegularExpression::CaseInsensitiveOption);
    auto match = re.match(stage);
    if (match.hasMatch()) {
      // return the rc value plus the rc number (e.g. 2 + 1)
      // this should be ok since stable is max int.
      return rcValue + match.captured(1).toInt();
    }
  } else if (stage == betaName) {
    return betaValue;
  }

  return otherValue;
}

int VersionChecker::compareVersions(const QString &left, const QString &right)
{
  if (left.compare(right) == 0)
    return 0; // versions are same.

  QStringList leftParts = left.split("-");
  QStringList rightParts = right.split("-");

  QString leftNumber = leftParts.at(0);
  QString rightNumber = rightParts.at(0);

  QStringList leftNumberParts = leftNumber.split(".");
  QStringList rightNumberParts = rightNumber.split(".");

  // a version needs at least major.minor.patch, without it there is nothing to compare
  if (leftNumberParts.size() < 3 || rightNumberParts.size() < 3)
    return 0;

  auto leftStagePart = leftParts.size() > 1 ? leftParts.at(1) : "";
  auto rightStagePart = rightParts.size() > 1 ? rightParts.at(1) : "";

  const int leftMajor = leftNumberParts.at(0).toInt();
  const int leftMinor = leftNumberParts.at(1).toInt();
  const int leftPatch = leftNumberParts.at(2).toInt();
  const int leftStage = getStageVersion(leftStagePart);

  const int rightMajor = rightNumberParts.at(0).toInt();
  const int rightMinor = rightNumberParts.at(1).toInt();
  const int rightPatch = rightNumberParts.at(2).toInt();
  const int rightStage = getStageVersion(rightStagePart);

  const bool rightWins =
      (rightMajor > leftMajor) || ((rightMajor >= leftMajor) && (rightMinor > leftMinor)) ||
      ((rightMajor >= leftMajor) && (rightMinor >= leftMinor) && (rightPatch > leftPatch)) ||
      ((rightMajor >= leftMajor) && (rightMinor >= leftMinor) && (rightPatch >= leftPatch) && (rightStage > leftStage));

  return rightWins ? 1 : -1;
}
