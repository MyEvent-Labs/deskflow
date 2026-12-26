/*
 * KVMspace -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 MyEvent Labs
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "gui/UpdateInfo.h"

#include <QCryptographicHash>
#include <QDialog>

#include <memory>

class QLabel;
class QNetworkAccessManager;
class QNetworkReply;
class QProgressBar;
class QPushButton;
class QSaveFile;

/**
 * @brief Offers a newer release, downloads its installer, checks it and opens it
 *
 * The installer is only opened when its SHA-256 matches the one published with
 * the release, a download without a published checksum is refused.
 */
class UpdateDialog : public QDialog
{
  Q_OBJECT
public:
  explicit UpdateDialog(const UpdateInfo &info, QWidget *parent = nullptr);
  ~UpdateDialog() override;

  /**
   * @brief Picks the installer of a release for a platform
   * @param info the release
   * @param platform "windows", "macos" or "arch"
   * @param cpuArchitecture as reported by QSysInfo::currentCpuArchitecture
   * @return an invalid asset when the release has no installer for the platform
   */
  static UpdateAsset selectAsset(const UpdateInfo &info, const QString &platform, const QString &cpuArchitecture);

  /**
   * @brief The platform name of this computer for selectAsset
   * @return an empty string when updates are not installed from a downloaded file here
   */
  static QString currentPlatform();

private:
  void startDownload();
  void cancelDownload();
  void downloadReadyRead();
  void downloadProgress(qint64 received, qint64 total);
  void downloadFinished();
  void openInstaller();
  void openReleasePage() const;
  void showError(const QString &message);
  void setBusy(bool busy);

  UpdateInfo m_info;
  UpdateAsset m_asset;
  QString m_platform;
  QString m_filePath;
  QCryptographicHash m_hash{QCryptographicHash::Sha256};
  std::unique_ptr<QSaveFile> m_file;

  QNetworkAccessManager *m_network = nullptr;
  QNetworkReply *m_reply = nullptr;

  QLabel *m_lblStatus = nullptr;
  QProgressBar *m_progress = nullptr;
  QPushButton *m_btnInstall = nullptr;
  QPushButton *m_btnPage = nullptr;
  QPushButton *m_btnClose = nullptr;
};
