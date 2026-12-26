/*
 * KVMspace -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 MyEvent Labs
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include <QTest>

class UpdaterTests : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  void parseGithubRelease();
  void parsePlainVersion();
  void parseRejectsBadReplies();
  void compareVersions();
  void selectAssetPerPlatform();
  void selectAssetMissing();
  void reportKeepsLastLines();
  void reportHidesHomeFolder();
  void reportLayout();
  void reportSecretKeys();
};
