/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 MyEvent Labs
 * SPDX-FileCopyrightText: (C) 2012 Synergy App Ltd
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "UpdateInfo.h"

#include <QObject>
#include <QString>

class QNetworkAccessManager;
class QNetworkReply;

class VersionChecker : public QObject
{
  Q_OBJECT
public:
  explicit VersionChecker(QObject *parent = nullptr);
  void checkLatest() const;

  /**
   * @brief The newest release seen by the last successful check
   * @return an invalid UpdateInfo until a check has found a newer version
   */
  const UpdateInfo &latest() const
  {
    return m_latest;
  }

  /**
   * @brief Reads the reply of the update server
   * Accepts a GitHub "latest release" JSON document, or a plain version string.
   * @return an invalid UpdateInfo when the reply holds no usable version
   */
  static UpdateInfo parseResponse(const QByteArray &body);

  static int compareVersions(const QString &left, const QString &right);

public Q_SLOTS:
  void replyFinished(QNetworkReply *reply);
Q_SIGNALS:
  void updateFound(const QString &version);
  void upToDate();
  void checkFailed(const QString &reason);

private:
  /**
   * \brief Converts a string stage to a integer value
   * \param stage The string containing the stage version
   * \return An integer representation of the stage, the higher the number the
   * more recent the version
   */
  static int getStageVersion(QString stage);
  QNetworkAccessManager *m_network = nullptr;
  UpdateInfo m_latest;
};
