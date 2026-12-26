/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 MyEvent Labs
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QList>
#include <QPair>
#include <QString>

namespace deskflow::gui {

/**
 * @brief What the main window knows and the report cannot work out by itself
 */
struct TroubleshootingData
{
  QString mode;
  QString processState;
  QString connectionState;
  QString serverLayout;
  QString log;
};

/**
 * @brief Builds one block of text that describes this install and its recent log,
 * made to be pasted into an AI assistant or an issue.
 */
class TroubleshootingReport
{
public:
  using Sections = QList<QPair<QString, QString>>;

  //! The most log lines a report carries, counted from the end of the log
  inline static const qsizetype kMaxLogLines = 400;

  //! The whole report for this computer
  static QString build(const TroubleshootingData &data);

  //! Lays out the sections and the log as Markdown
  static QString format(const Sections &sections, const QString &log, qsizetype totalLogLines);

  //! Replaces the home folder, which holds the user name, with ~
  static QString redact(const QString &text, const QString &homePath);

  //! The last maxLines lines of text
  static QString lastLines(const QString &text, qsizetype maxLines);

  //! True for settings whose value must never leave the computer
  static bool isSecretKey(const QString &key);

private:
  static QString systemSection();
  static QString displaySection();
  static QString networkSection();
  static QString settingsSection();
};

} // namespace deskflow::gui
