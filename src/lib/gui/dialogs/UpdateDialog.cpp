/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 MyEvent Labs
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "UpdateDialog.h"

#include "common/Constants.h"
#include "common/UrlConstants.h"
#include "common/VersionInfo.h"

#include <QClipboard>
#include <QDebug>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcess>
#include <QProgressBar>
#include <QPushButton>
#include <QSaveFile>
#include <QStandardPaths>
#include <QSysInfo>
#include <QTextBrowser>
#include <QVBoxLayout>

#include <utility>

namespace {
//! Give up on a download that sends nothing for this long (ms)
const auto kDownloadTimeout = 30000;
const auto kPlatformWindows = QStringLiteral("windows");
const auto kPlatformMac = QStringLiteral("macos");
const auto kPlatformArch = QStringLiteral("arch");
} // namespace

UpdateDialog::UpdateDialog(const UpdateInfo &info, QWidget *parent)
    : QDialog(parent),
      m_info{info},
      m_platform{currentPlatform()},
      m_network{new QNetworkAccessManager(this)},
      m_lblStatus{new QLabel(this)},
      m_progress{new QProgressBar(this)},
      m_btnInstall{new QPushButton(this)},
      m_btnPage{new QPushButton(this)},
      m_btnClose{new QPushButton(this)}
{
  setWindowTitle(tr("%1 update").arg(kAppName));
  setMinimumWidth(fontMetrics().averageCharWidth() * 70);

  if (!m_platform.isEmpty())
    m_asset = selectAsset(m_info, m_platform, QSysInfo::currentCpuArchitecture());

  auto *lblTitle = new QLabel(tr("%1 %2 is available").arg(kAppName, m_info.version), this);
  auto titleFont = lblTitle->font();
  titleFont.setBold(true);
  titleFont.setPointSizeF(titleFont.pointSizeF() * 1.3);
  lblTitle->setFont(titleFont);

  auto *lblCurrent = new QLabel(tr("You have version %1.").arg(kDisplayVersion), this);

  auto *notes = new QTextBrowser(this);
  notes->setOpenExternalLinks(true);
  notes->setMarkdown(m_info.notes.isEmpty() ? tr("No release notes were published.") : m_info.notes);
  notes->setMaximumHeight(fontMetrics().height() * 12);

  m_progress->setVisible(false);
  m_progress->setRange(0, 0);

  m_lblStatus->setWordWrap(true);
  m_lblStatus->setTextInteractionFlags(Qt::TextSelectableByMouse);
  if (m_asset.isValid()) {
    m_lblStatus->setText(
        tr("The installer is downloaded over HTTPS and checked against the SHA-256 published with the release "
           "before it is opened.")
    );
  } else {
    m_lblStatus->setText(tr("This release has no installer for this computer. Open the release page to get it."));
  }

  m_btnInstall->setText(tr("Download and install"));
  m_btnInstall->setVisible(m_asset.isValid());
  m_btnInstall->setDefault(m_asset.isValid());
  m_btnPage->setText(tr("View release page"));
  m_btnClose->setText(tr("Later"));

  auto *buttons = new QHBoxLayout;
  buttons->addWidget(m_btnPage);
  buttons->addStretch(1);
  buttons->addWidget(m_btnClose);
  buttons->addWidget(m_btnInstall);

  auto *mainLayout = new QVBoxLayout(this);
  mainLayout->addWidget(lblTitle);
  mainLayout->addWidget(lblCurrent);
  mainLayout->addWidget(notes, 1);
  mainLayout->addWidget(m_progress);
  mainLayout->addWidget(m_lblStatus);
  mainLayout->addLayout(buttons);

  connect(m_btnInstall, &QPushButton::clicked, this, &UpdateDialog::startDownload);
  connect(m_btnPage, &QPushButton::clicked, this, &UpdateDialog::openReleasePage);
  connect(m_btnClose, &QPushButton::clicked, this, &UpdateDialog::reject);
  connect(this, &QDialog::rejected, this, &UpdateDialog::cancelDownload);
}

UpdateDialog::~UpdateDialog()
{
  cancelDownload();
}

QString UpdateDialog::currentPlatform()
{
#if defined(Q_OS_WIN)
  return kPlatformWindows;
#elif defined(Q_OS_MACOS)
  return kPlatformMac;
#else
  // Arch based systems (Arch, Omarchy and friends) install the package file with pacman.
  // Other distributions get their package from the release page.
  if (!QStandardPaths::findExecutable(QStringLiteral("pacman")).isEmpty())
    return kPlatformArch;
  return {};
#endif
}

UpdateAsset UpdateDialog::selectAsset(const UpdateInfo &info, const QString &platform, const QString &cpuArchitecture)
{
  const auto cpu = cpuArchitecture.toLower();
  const bool arm = cpu.contains(QStringLiteral("arm")) || cpu.contains(QStringLiteral("aarch64"));

  QString suffix;
  QString osToken;
  QStringList cpuTokens;
  if (platform == kPlatformWindows) {
    suffix = QStringLiteral(".msi");
    osToken = QStringLiteral("-win-");
    cpuTokens =
        arm ? QStringList{QStringLiteral("arm64")} : QStringList{QStringLiteral("x64"), QStringLiteral("amd64")};
  } else if (platform == kPlatformMac) {
    suffix = QStringLiteral(".dmg");
    osToken = QStringLiteral("-macos-");
    cpuTokens =
        arm ? QStringList{QStringLiteral("arm64")} : QStringList{QStringLiteral("x86_64"), QStringLiteral("x64")};
  } else if (platform == kPlatformArch) {
    suffix = QStringLiteral(".pkg.tar.zst");
    osToken = QStringLiteral("-arch");
    cpuTokens =
        arm ? QStringList{QStringLiteral("aarch64"), QStringLiteral("arm64")} : QStringList{QStringLiteral("x86_64")};
  } else {
    return {};
  }

  for (const auto &asset : info.assets) {
    const auto name = asset.name.toLower();
    if (!name.endsWith(suffix) || !name.contains(osToken))
      continue;
    for (const auto &token : std::as_const(cpuTokens)) {
      if (name.contains(token))
        return asset;
    }
  }
  return {};
}

void UpdateDialog::setBusy(bool busy)
{
  m_progress->setVisible(busy);
  m_btnInstall->setEnabled(!busy);
  m_btnClose->setText(busy ? tr("Cancel") : tr("Close"));
}

void UpdateDialog::showError(const QString &message)
{
  setBusy(false);
  m_btnInstall->setText(tr("Try again"));
  m_lblStatus->setText(tr("%1 The update was not installed and your current version is unchanged. "
                          "You can also get the installer from the release page.")
                           .arg(message));
}

void UpdateDialog::startDownload()
{
  if (m_reply || !m_asset.isValid())
    return;

  if (m_asset.url.scheme() != QLatin1String("https")) {
    showError(tr("The download address is not secure."));
    return;
  }

  if (m_asset.sha256.isEmpty()) {
    showError(tr("The release has no checksum for this installer, so it cannot be checked."));
    return;
  }

  auto dirPath = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
  if (dirPath.isEmpty() || !QDir().mkpath(dirPath))
    dirPath = QStandardPaths::writableLocation(QStandardPaths::TempLocation);

  // only the file name of the asset is used, never a path from the server
  m_filePath = QDir(dirPath).filePath(QFileInfo(m_asset.name).fileName());
  m_file = std::make_unique<QSaveFile>(m_filePath);
  if (!m_file->open(QIODevice::WriteOnly)) {
    showError(tr("Could not write to %1.").arg(QDir::toNativeSeparators(m_filePath)));
    m_file.reset();
    return;
  }

  m_hash.reset();
  setBusy(true);
  m_progress->setRange(0, 0);
  m_lblStatus->setText(tr("Downloading %1...").arg(m_asset.name));

  QNetworkRequest request(m_asset.url);
  request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("%1 %2").arg(kAppName, kVersion));
  request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
  request.setTransferTimeout(kDownloadTimeout);

  m_reply = m_network->get(request);
  connect(m_reply, &QNetworkReply::readyRead, this, &UpdateDialog::downloadReadyRead);
  connect(m_reply, &QNetworkReply::downloadProgress, this, &UpdateDialog::downloadProgress);
  connect(m_reply, &QNetworkReply::finished, this, &UpdateDialog::downloadFinished);
}

void UpdateDialog::cancelDownload()
{
  if (!m_reply)
    return;

  auto *reply = m_reply;
  m_reply = nullptr;
  reply->disconnect(this);
  reply->abort();
  reply->deleteLater();

  if (m_file) {
    m_file->cancelWriting();
    m_file.reset();
  }
}

void UpdateDialog::downloadReadyRead()
{
  if (!m_reply || !m_file)
    return;

  const auto data = m_reply->readAll();
  m_hash.addData(data);
  if (m_file->write(data) != data.size()) {
    cancelDownload();
    showError(tr("Could not write to %1, the disk may be full.").arg(QDir::toNativeSeparators(m_filePath)));
  }
}

void UpdateDialog::downloadProgress(qint64 received, qint64 total)
{
  if (total <= 0)
    return;

  // scale to percent so files over 2 GiB do not overflow the progress bar
  m_progress->setRange(0, 100);
  m_progress->setValue(static_cast<int>((received * 100) / total));
}

void UpdateDialog::downloadFinished()
{
  if (!m_reply || !m_file)
    return;

  // take what is left before the reply goes away
  downloadReadyRead();
  if (!m_reply || !m_file)
    return;

  auto *reply = m_reply;
  m_reply = nullptr;
  reply->deleteLater();

  if (reply->error() != QNetworkReply::NoError) {
    m_file->cancelWriting();
    m_file.reset();
    showError(tr("The download failed: %1.").arg(reply->errorString()));
    return;
  }

  const auto actual = QString::fromLatin1(m_hash.result().toHex());
  if (actual.compare(m_asset.sha256, Qt::CaseInsensitive) != 0) {
    m_file->cancelWriting();
    m_file.reset();
    qWarning().noquote() << "update checksum mismatch, expected" << m_asset.sha256 << "got" << actual;
    showError(tr("The downloaded file does not match the published checksum, so it was deleted."));
    return;
  }

  const bool saved = m_file->commit();
  m_file.reset();
  if (!saved) {
    showError(tr("Could not save %1.").arg(QDir::toNativeSeparators(m_filePath)));
    return;
  }

  qInfo().noquote() << "update downloaded and verified:" << m_filePath;
  setBusy(false);
  m_btnInstall->setVisible(false);
  openInstaller();
}

void UpdateDialog::openInstaller()
{
  const auto nativePath = QDir::toNativeSeparators(m_filePath);

  if (m_platform == kPlatformWindows) {
    if (QProcess::startDetached(QStringLiteral("msiexec.exe"), {QStringLiteral("/i"), nativePath})) {
      m_lblStatus->setText(
          tr("The checksum matched and the installer is open. Follow its steps, it restarts %1 for you.").arg(kAppName)
      );
    } else {
      m_lblStatus->setText(tr("The checksum matched. Open this file to install the update: %1").arg(nativePath));
    }
    return;
  }

  if (m_platform == kPlatformMac) {
    QDesktopServices::openUrl(QUrl::fromLocalFile(m_filePath));
    m_lblStatus->setText(
        tr("The checksum matched and the disk image is open. Quit %1, drag the new %1 to Applications, "
           "then open it again.")
            .arg(kAppName)
    );
    return;
  }

  const auto command = QStringLiteral("sudo pacman -U '%1'").arg(m_filePath);
  QGuiApplication::clipboard()->setText(command);
  m_lblStatus->setText(
      tr("The checksum matched. Run this in a terminal to install the update, it has been copied to the "
         "clipboard: %1")
          .arg(command)
  );
}

void UpdateDialog::openReleasePage() const
{
  QDesktopServices::openUrl(m_info.pageUrl.isValid() ? m_info.pageUrl : QUrl(kUrlDownload));
}
