/*
 * KVMspace -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 MyEvent Labs
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QList>
#include <QString>
#include <QUrl>

/**
 * @brief A file attached to a published release
 */
struct UpdateAsset
{
  QString name;
  QUrl url;
  //! Lower case hex SHA-256 of the file as published with the release, empty when unknown
  QString sha256;
  qint64 size = 0;

  bool isValid() const
  {
    return !name.isEmpty() && url.isValid();
  }
};

/**
 * @brief The newest published release, as reported by the update check
 */
struct UpdateInfo
{
  QString version;
  QUrl pageUrl;
  QString notes;
  QList<UpdateAsset> assets;

  bool isValid() const
  {
    return !version.isEmpty();
  }
};
