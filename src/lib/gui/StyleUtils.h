/*
 * KVMspace -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 MyEvent Labs
 * SPDX-FileCopyrightText: (C) 2024 Synergy App Ltd
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QApplication>
#include <QDir>
#include <QFileInfoList>
#include <QFontDatabase>
#include <QIcon>
#include <QPalette>
#include <QStyle>
#include <QStyleHints>

#include "common/Constants.h"

namespace kvmspace::gui {

/**
 * @brief Detects dark mode in a universal manner (all Qt versions).
 * Until better platform support is added, it's more reliable to use the old way (compare text and window lightness),
 * because the newer versions in Qt 6.5+ are not always correct and some return `UnknownScheme`.
 * https://www.qt.io/blog/dark-mode-on-windows-11-with-qt-6.5
 */
inline bool isDarkMode()
{
  const QPalette defaultPalette;
  const auto text = defaultPalette.color(QPalette::WindowText);
  const auto window = defaultPalette.color(QPalette::Window);
  return text.lightness() > window.lightness();
}
/**
 * @brief get a string for the iconMode
 * @returns "dark" or "light"
 */
inline QString iconMode()
{
  return isDarkMode() ? QStringLiteral("dark") : QStringLiteral("light");
}

inline void updateIconTheme()
{
  // Sets the fallback icon path and fallback theme
  const auto themeName = QStringLiteral("%1-%2").arg(kAppId, iconMode());
  if (QIcon::themeName().isEmpty() || QIcon::themeName().startsWith(kAppId))
    QIcon::setThemeName(themeName);
  else
    QIcon::setFallbackThemeName(themeName);
  QIcon::setFallbackSearchPaths({QStringLiteral(":/icons/%1").arg(themeName)});
}

inline const auto kColorSchemeSystem = QStringLiteral("system");
inline const auto kColorSchemeLight = QStringLiteral("light");
inline const auto kColorSchemeDark = QStringLiteral("dark");

/**
 * @brief A complete palette for a forced light or dark appearance
 * Used where the platform can not switch the appearance of a single application.
 */
inline QPalette forcedPalette(bool dark)
{
  const QColor accent(0xA6, 0x31, 0x20);
  QPalette p;
  if (dark) {
    const QColor window(0x11, 0x1A, 0x24);
    const QColor base(0x0D, 0x14, 0x1C);
    const QColor text(0xF4, 0xF1, 0xEA);
    const QColor disabled(0x7A, 0x80, 0x88);
    p.setColor(QPalette::Window, window);
    p.setColor(QPalette::WindowText, text);
    p.setColor(QPalette::Base, base);
    p.setColor(QPalette::AlternateBase, window);
    p.setColor(QPalette::ToolTipBase, base);
    p.setColor(QPalette::ToolTipText, text);
    p.setColor(QPalette::Text, text);
    p.setColor(QPalette::PlaceholderText, disabled);
    p.setColor(QPalette::Button, QColor(0x1C, 0x2A, 0x3C));
    p.setColor(QPalette::ButtonText, text);
    p.setColor(QPalette::BrightText, Qt::white);
    p.setColor(QPalette::Link, QColor(0xF0, 0x8A, 0x75));
    p.setColor(QPalette::LinkVisited, QColor(0xD9, 0x9A, 0x8E));
    p.setColor(QPalette::Highlight, accent);
    p.setColor(QPalette::HighlightedText, Qt::white);
    p.setColor(QPalette::Light, QColor(0x3A, 0x42, 0x4E));
    p.setColor(QPalette::Midlight, QColor(0x30, 0x37, 0x42));
    p.setColor(QPalette::Mid, QColor(0x24, 0x2A, 0x33));
    p.setColor(QPalette::Dark, QColor(0x0C, 0x0F, 0x13));
    p.setColor(QPalette::Shadow, Qt::black);
    p.setColor(QPalette::Disabled, QPalette::WindowText, disabled);
    p.setColor(QPalette::Disabled, QPalette::Text, disabled);
    p.setColor(QPalette::Disabled, QPalette::ButtonText, disabled);
  } else {
    const QColor window(0xF4, 0xF1, 0xEA);
    const QColor text(0x10, 0x1D, 0x2B);
    const QColor disabled(0x8A, 0x8F, 0x96);
    p.setColor(QPalette::Window, window);
    p.setColor(QPalette::WindowText, text);
    p.setColor(QPalette::Base, Qt::white);
    p.setColor(QPalette::AlternateBase, window);
    p.setColor(QPalette::ToolTipBase, Qt::white);
    p.setColor(QPalette::ToolTipText, text);
    p.setColor(QPalette::Text, text);
    p.setColor(QPalette::PlaceholderText, disabled);
    p.setColor(QPalette::Button, QColor(0xE9, 0xE5, 0xDC));
    p.setColor(QPalette::ButtonText, text);
    p.setColor(QPalette::BrightText, Qt::white);
    p.setColor(QPalette::Link, QColor(0x8C, 0x29, 0x1A));
    p.setColor(QPalette::LinkVisited, QColor(0x6E, 0x2A, 0x20));
    p.setColor(QPalette::Highlight, accent);
    p.setColor(QPalette::HighlightedText, Qt::white);
    p.setColor(QPalette::Light, Qt::white);
    p.setColor(QPalette::Midlight, QColor(0xEE, 0xEB, 0xE3));
    p.setColor(QPalette::Mid, QColor(0xC9, 0xC4, 0xB9));
    p.setColor(QPalette::Dark, QColor(0xA8, 0xA3, 0x98));
    p.setColor(QPalette::Shadow, QColor(0x60, 0x5C, 0x54));
    p.setColor(QPalette::Disabled, QPalette::WindowText, disabled);
    p.setColor(QPalette::Disabled, QPalette::Text, disabled);
    p.setColor(QPalette::Disabled, QPalette::ButtonText, disabled);
  }
  return p;
}

/**
 * @brief The look of buttons, fields, tabs and scroll bars
 * Colours match forcedPalette, so the style sheet and the palette always agree.
 */
inline QString brandStyleSheet(bool dark)
{
  const auto surface = dark ? QStringLiteral("#152030") : QStringLiteral("#ffffff");
  const auto text = dark ? QStringLiteral("#f4f1ea") : QStringLiteral("#101d2b");
  const auto muted = dark ? QStringLiteral("#aab8c2") : QStringLiteral("#4a5663");
  const auto line = dark ? QStringLiteral("#2a3a4e") : QStringLiteral("#d8d2c5");
  const auto hover = dark ? QStringLiteral("#1c2a3c") : QStringLiteral("#eeebe3");
  const auto disabled = dark ? QStringLiteral("#7a8088") : QStringLiteral("#8a8f96");
  const auto accent = dark ? QStringLiteral("#e4573d") : QStringLiteral("#a63120");
  const auto accentStrong = dark ? QStringLiteral("#f0705a") : QStringLiteral("#8c291a");
  const auto onAccent = dark ? QStringLiteral("#10161d") : QStringLiteral("#ffffff");

  return QStringLiteral(
             "QPushButton { padding: 6px 14px; border: 1px solid %4; border-radius: 8px; background: %1; color: %2; }"
             "QPushButton:hover { border-color: %7; }"
             "QPushButton:pressed { background: %5; }"
             "QPushButton:disabled { color: %6; background: transparent; }"
             "QPushButton:default { background: %7; border-color: %7; color: %9; font-weight: 600; }"
             "QPushButton:default:hover { background: %8; border-color: %8; }"
             "QPushButton:default:disabled { background: %4; border-color: %4; color: %6; }"
             "QPushButton:flat { border: none; background: transparent; padding: 4px; }"
             "QPushButton:flat:hover { background: %5; }"
             "QLineEdit, QPlainTextEdit, QTextEdit { border: 1px solid %4; border-radius: 8px; padding: 5px 8px;"
             " background: %1; color: %2; selection-background-color: %7; selection-color: %9; }"
             "QLineEdit:focus { border-color: %7; }"
             "QLineEdit:disabled { color: %6; }"
             "QCheckBox::indicator, QGroupBox::indicator { width: 16px; height: 16px; border: 1px solid %3;"
             " border-radius: 4px; background: %1; }"
             "QCheckBox::indicator:hover, QGroupBox::indicator:hover { border-color: %7; }"
             "QCheckBox::indicator:checked, QGroupBox::indicator:checked { background: %7; border-color: %7;"
             " image: url(:/image/check-%10.svg); }"
             "QCheckBox::indicator:disabled, QGroupBox::indicator:disabled { border-color: %4; }"
             "QRadioButton::indicator { width: 16px; height: 16px; border: 1px solid %3; border-radius: 9px;"
             " background: %1; }"
             "QRadioButton::indicator:hover { border-color: %7; }"
             "QRadioButton::indicator:checked { width: 8px; height: 8px; border: 5px solid %7; background: %9; }"
             "QRadioButton::indicator:disabled { border-color: %4; }"
             "QGroupBox { border: 1px solid %4; border-radius: 10px; margin-top: 12px; padding-top: 8px; }"
             "QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top left; left: 12px; padding: 0 4px;"
             " color: %3; }"
             "QTabWidget::pane { border: 1px solid %4; border-radius: 10px; top: -1px; }"
             "QTabBar::tab { padding: 7px 14px; border: none; border-bottom: 2px solid transparent; color: %3;"
             " background: transparent; }"
             "QTabBar::tab:hover { color: %2; }"
             "QTabBar::tab:selected { color: %2; border-bottom-color: %7; }"
             "QToolTip { border: 1px solid %4; border-radius: 6px; padding: 4px 6px; background: %1; color: %2; }"
             "QScrollBar:vertical { width: 12px; margin: 0; background: transparent; }"
             "QScrollBar:horizontal { height: 12px; margin: 0; background: transparent; }"
             "QScrollBar::handle { background: %4; border-radius: 4px; margin: 2px; }"
             "QScrollBar::handle:vertical { min-height: 28px; }"
             "QScrollBar::handle:horizontal { min-width: 28px; }"
             "QScrollBar::handle:hover { background: %3; }"
             "QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }"
             "QScrollBar::add-page, QScrollBar::sub-page { background: none; }"
             "QMenuBar::item { padding: 5px 10px; border-radius: 6px; background: transparent; }"
             "QMenuBar::item:selected { background: %5; }"
  )
      .arg(
          surface, text, muted, line, hover, disabled, accent, accentStrong, onAccent,
          dark ? QStringLiteral("dark") : QStringLiteral("light")
      );
}

/**
 * @brief Whether the operating system is set to a dark appearance
 */
inline bool systemPrefersDark()
{
  const auto scheme = QGuiApplication::styleHints()->colorScheme();
  if (scheme == Qt::ColorScheme::Dark)
    return true;
  if (scheme == Qt::ColorScheme::Light)
    return false;
  const auto palette = QApplication::style()->standardPalette();
  return palette.color(QPalette::WindowText).lightness() > palette.color(QPalette::Window).lightness();
}

/**
 * @brief Applies the appearance chosen in the preferences
 * @param scheme "system" follows the operating system, "light" and "dark" force that appearance
 */
inline void applyColorScheme(const QString &scheme)
{
  const bool dark = scheme == kColorSchemeDark;
  const bool light = scheme == kColorSchemeLight;

#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
  auto requested = Qt::ColorScheme::Unknown;
  if (dark)
    requested = Qt::ColorScheme::Dark;
  else if (light)
    requested = Qt::ColorScheme::Light;
  QGuiApplication::styleHints()->setColorScheme(requested);
#endif

#if defined(Q_OS_MACOS)
  // macOS draws its own controls, only a forced appearance on older Qt needs a palette
#if QT_VERSION < QT_VERSION_CHECK(6, 8, 0)
  if (dark || light)
    QApplication::setPalette(forcedPalette(dark));
  else
    QApplication::setPalette(QPalette());
#endif
#else
  // Windows and Linux use the KVMspace colours and control shapes in both appearances
  const bool useDark = dark || (!light && systemPrefersDark());
  QApplication::setPalette(forcedPalette(useDark));
  qApp->setStyleSheet(brandStyleSheet(useDark));
#endif

  updateIconTheme();
}
} // namespace kvmspace::gui

inline QFont fixedFont()
{
#if defined(Q_OS_WIN)
  QFont f({"Hack", "Liberation Mono", "Monospace", "Andale Mono"});
  f.setStyleHint(QFont::Monospace);
#else
  QFont f = QFontDatabase::systemFont(QFontDatabase::FixedFont);
#endif

#if defined(Q_OS_MACOS)
  f.setPointSize(12);
#endif
  return f;
}
