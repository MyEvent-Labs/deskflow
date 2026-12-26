/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2024 Chris Rizzitello <sithlord48@gmail.com>
 * SPDX-FileCopyrightText: (C) 2012 - 2016 Synergy App Ltd
 * SPDX-FileCopyrightText: (C) 2008 Volker Lanz <vl@fidra.de>
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "AboutDialog.h"
#include "ui_AboutDialog.h"

#include "common/Constants.h"
#include "common/Settings.h"
#include "common/UrlConstants.h"
#include "common/VersionInfo.h"

#include <QClipboard>
#include <QLabel>

AboutDialog::AboutDialog(QWidget *parent) : QDialog(parent), ui{std::make_unique<Ui::AboutDialog>()}
{
  ui->setupUi(this);

  const int px = (fontMetrics().height() * 6);
  const QSize pixmapSize(px, px);
  ui->lblIcon->setFixedSize(pixmapSize);

  ui->lblIcon->setPixmap(
      QPixmap(QIcon::fromTheme(kRevFqdnName).pixmap(QSize().scaled(pixmapSize, Qt::KeepAspectRatio)))
  );

  ui->btnCopyVersion->setIcon(QIcon::fromTheme(QIcon::ThemeIcon::EditCopy));
  connect(ui->btnCopyVersion, &QPushButton::clicked, this, &AboutDialog::copyVersionText);

  ui->lblVersion->setText(kDisplayVersion);
  ui->lblDescription->setText(kAppDescription);
  ui->lblCopyright->setText(kCopyright);

  // MyEvent Labs edition: who publishes this build, where to follow them, and where it comes from
  const auto link = [](const QString &url, const QString &text) {
    return QStringLiteral("<a href=\"%1\">%2</a>").arg(url, text);
  };
  const QStringList socials = {
      link(kUrlVendor, tr("Website")),
      link(kUrlVendorLinkedIn, QStringLiteral("LinkedIn")),
      link(kUrlVendorInstagram, QStringLiteral("Instagram")),
      link(kUrlVendorFacebook, QStringLiteral("Facebook")),
      link(kUrlVendorX, QStringLiteral("X")),
      link(kUrlVendorThreads, QStringLiteral("Threads")),
      link(kUrlVendorTikTok, QStringLiteral("TikTok")),
      link(kUrlVendorYouTube, QStringLiteral("YouTube")),
  };
  auto *lblEdition = new QLabel(this);
  lblEdition->setTextFormat(Qt::RichText);
  lblEdition->setOpenExternalLinks(true);
  lblEdition->setWordWrap(true);
  lblEdition->setText(QStringLiteral("<p><b>%1</b><br/>%2</p><p>%3</p><p>%4</p>")
                          .arg(
                              QString::fromUtf8(kEditionName),
                              tr("Published by %1, based on the open source %2 project.")
                                  .arg(link(kUrlVendor, kVendorName), link(kUrlUpstream, QStringLiteral("Deskflow"))),
                              socials.join(QStringLiteral(" &middot; ")), link(kUrlApp, tr("Source code and releases"))
                          ));
  ui->verticalLayout->insertWidget(ui->verticalLayout->indexOf(ui->lblCopyright) + 1, lblEdition);

  // Use non-breaking space in each awesome dev name so names are not split across lines.
  QStringList devsNbsp;
  for (const auto &dev : s_awesomeDevs) {
    QString withNbsp = dev;
    devsNbsp.append(withNbsp.replace(" ", QStringLiteral("&nbsp;")));
  }

  ui->lblImportantDevs->setTextFormat(Qt::RichText);
  ui->lblImportantDevs->setText(QStringLiteral("%1\n").arg(devsNbsp.join(", ")));

  ui->btnOk->setDefault(true);
  connect(ui->btnOk, &QPushButton::clicked, this, &AboutDialog::close);
}

void AboutDialog::copyVersionText() const
{
  QString infoString = QStringLiteral("%1: %2 (%3)\nQt: %4\nSystem: %5")
                           .arg(kAppName, kVersion, kVersionGitSha, qVersion(), QSysInfo::prettyProductName());
  if (Settings::isPortableMode()) {
    infoString.append(QStringLiteral("\nPortable Mode"));
  }
#ifdef Q_OS_LINUX
  infoString.append(QStringLiteral("\nSession: %1 (%2)")
                        .arg(qEnvironmentVariable("XDG_CURRENT_DESKTOP"), qEnvironmentVariable("XDG_SESSION_TYPE")));
#endif
  QGuiApplication::clipboard()->setText(infoString);
}

AboutDialog::~AboutDialog() = default;
