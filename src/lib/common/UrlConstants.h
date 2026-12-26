/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2024 Synergy App Ltd
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QString>

// important: this is used for settings paths on some platforms,
// and must not be a url. qt automatically converts this to reverse domain
// notation (rdn), e.g. org.deskflow
const auto kOrgDomain = QStringLiteral("deskflow.org");

// MyEvent Labs edition: this build is published from its own repository, so the
// download, issue and update urls point there and not at the upstream project.
const auto kRepoSlug = QStringLiteral("MyEvent-Labs/deskflow");
const auto kUrlApp = QStringLiteral("https://github.com/%1").arg(kRepoSlug);
const auto kUrlHelp = QStringLiteral("%1/issues").arg(kUrlApp);
const auto kUrlDownload = QStringLiteral("%1/releases/latest").arg(kUrlApp);
const auto kUrlWiki = QStringLiteral("https://github.com/deskflow/deskflow/wiki");
const auto kUrlUpdateCheck = QStringLiteral("https://api.github.com/repos/%1/releases/latest").arg(kRepoSlug);
const auto kUrlUpstream = QStringLiteral("https://github.com/deskflow/deskflow");

const auto kVendorName = QStringLiteral("MyEvent Labs");
const auto kUrlVendor = QStringLiteral("https://www.myevent-labs.io");
const auto kUrlVendorLinkedIn = QStringLiteral("https://www.linkedin.com/company/myevent-labs");
const auto kUrlVendorInstagram = QStringLiteral("https://www.instagram.com/myeventlabs");
const auto kUrlVendorFacebook = QStringLiteral("https://www.facebook.com/profile.php?id=61594440112583");
const auto kUrlVendorX = QStringLiteral("https://x.com/MyEventLabs");
const auto kUrlVendorThreads = QStringLiteral("https://www.threads.com/@myeventlabs");
const auto kUrlVendorTikTok = QStringLiteral("https://www.tiktok.com/@myeventlabs");
const auto kUrlVendorYouTube = QStringLiteral("https://youtube.com/@myevent-labs");

#if defined(Q_OS_LINUX)
const auto kUrlGnomeTrayFix = QStringLiteral("https://extensions.gnome.org/extension/615/appindicator-support/");
#endif
