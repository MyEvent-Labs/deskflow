/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 MyEvent Labs
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "UpdaterTests.h"

#include "gui/VersionChecker.h"
#include "gui/dialogs/UpdateDialog.h"

namespace {
const auto kSha = QStringLiteral("9f86d081884c7d659a2feaa0c55ad015a3bf4f1b2b0b822cd15d6c15b0f00a08");

QByteArray releaseJson()
{
  const auto asset = QStringLiteral(
      R"({"name":"%1","size":1234,"digest":"sha256:%2",)"
      R"("browser_download_url":"https://github.com/MyEvent-Labs/deskflow/releases/download/v1.28.0/%1"})"
  );
  const QStringList names = {
      QStringLiteral("deskflow-1.28.0-win-x64.msi"),
      QStringLiteral("deskflow-1.28.0-win-x64-portable.zip"),
      QStringLiteral("deskflow-1.28.0-win-arm64.msi"),
      QStringLiteral("deskflow-1.28.0-macos-arm64.dmg"),
      QStringLiteral("deskflow-1.28.0-macos-x86_64.dmg"),
      QStringLiteral("deskflow-1.28.0-arch-x86_64.pkg.tar.zst"),
      QStringLiteral("deskflow-1.28.0-debian-trixie-x86_64.deb"),
      QStringLiteral("sums.txt"),
  };
  QStringList assets;
  for (const auto &name : names)
    assets.append(asset.arg(name, kSha));

  return QStringLiteral(
             R"({"tag_name":"v1.28.0","html_url":"https://github.com/MyEvent-Labs/deskflow/releases/tag/v1.28.0",)"
             R"("body":"Notes","assets":[%1]})"
  )
      .arg(assets.join(','))
      .toUtf8();
}
} // namespace

void UpdaterTests::parseGithubRelease()
{
  const auto info = VersionChecker::parseResponse(releaseJson());
  QVERIFY(info.isValid());
  QCOMPARE(info.version, QStringLiteral("1.28.0"));
  QCOMPARE(info.notes, QStringLiteral("Notes"));
  QCOMPARE(info.pageUrl.host(), QStringLiteral("github.com"));
  QCOMPARE(info.assets.size(), qsizetype(8));
  QCOMPARE(info.assets.first().sha256, kSha);
  QCOMPARE(info.assets.first().size, qint64(1234));
  QCOMPARE(info.assets.first().url.scheme(), QStringLiteral("https"));
}

void UpdaterTests::parsePlainVersion()
{
  QCOMPARE(VersionChecker::parseResponse("1.27.3\n").version, QStringLiteral("1.27.3"));
  QCOMPARE(VersionChecker::parseResponse("v1.27.3").version, QStringLiteral("1.27.3"));
  QVERIFY(VersionChecker::parseResponse("1.27.3").assets.isEmpty());
}

void UpdaterTests::parseRejectsBadReplies()
{
  QVERIFY(!VersionChecker::parseResponse("").isValid());
  QVERIFY(!VersionChecker::parseResponse("<html>Not Found</html>").isValid());
  QVERIFY(!VersionChecker::parseResponse("{\"message\":\"Not Found\"}").isValid());
  QVERIFY(!VersionChecker::parseResponse("{broken").isValid());
  QVERIFY(!VersionChecker::parseResponse("1.27").isValid());
}

void UpdaterTests::compareVersions()
{
  // a positive result means the right hand version is newer
  QVERIFY(VersionChecker::compareVersions(QStringLiteral("1.27.0.0"), QStringLiteral("1.27.1")) > 0);
  QVERIFY(VersionChecker::compareVersions(QStringLiteral("1.27.1.0"), QStringLiteral("1.28.0")) > 0);
  QVERIFY(VersionChecker::compareVersions(QStringLiteral("1.28.0.0"), QStringLiteral("1.27.9")) < 0);
  QCOMPARE(VersionChecker::compareVersions(QStringLiteral("1.27.1"), QStringLiteral("1.27.1")), 0);
  QCOMPARE(VersionChecker::compareVersions(QStringLiteral("1.27"), QStringLiteral("1.27.1")), 0);
}

void UpdaterTests::selectAssetPerPlatform()
{
  const auto info = VersionChecker::parseResponse(releaseJson());
  const auto name = [&info](const char *platform, const char *cpu) {
    return UpdateDialog::selectAsset(info, QString::fromLatin1(platform), QString::fromLatin1(cpu)).name;
  };

  QCOMPARE(name("windows", "x86_64"), QStringLiteral("deskflow-1.28.0-win-x64.msi"));
  QCOMPARE(name("windows", "arm64"), QStringLiteral("deskflow-1.28.0-win-arm64.msi"));
  QCOMPARE(name("macos", "arm64"), QStringLiteral("deskflow-1.28.0-macos-arm64.dmg"));
  QCOMPARE(name("macos", "x86_64"), QStringLiteral("deskflow-1.28.0-macos-x86_64.dmg"));
  QCOMPARE(name("arch", "x86_64"), QStringLiteral("deskflow-1.28.0-arch-x86_64.pkg.tar.zst"));
}

void UpdaterTests::selectAssetMissing()
{
  const auto info = VersionChecker::parseResponse(releaseJson());
  QVERIFY(!UpdateDialog::selectAsset(info, QStringLiteral("arch"), QStringLiteral("arm64")).isValid());
  QVERIFY(!UpdateDialog::selectAsset(info, QStringLiteral("debian"), QStringLiteral("x86_64")).isValid());
  QVERIFY(!UpdateDialog::selectAsset(UpdateInfo{}, QStringLiteral("windows"), QStringLiteral("x86_64")).isValid());
}

QTEST_MAIN(UpdaterTests)
