/*
 * KVMspace -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 MyEvent Labs
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QString>

namespace kvmspace::gui::loginitem {

//! Command line option the login entry passes, the app then starts in the background
inline const auto kBackgroundOption = QStringLiteral("background");

/**
 * @brief Whether this copy of the app can be started when the user signs in.
 * False for a portable copy, and on macOS for a copy outside the Applications folder.
 */
bool isSupported();

/**
 * @brief Adds or removes the entry that starts the app when the user signs in.
 * Safe to call on every start: the entry is rewritten so it follows the app when it moves.
 * @return false when the entry could not be written or removed
 */
bool apply(bool enabled);

} // namespace kvmspace::gui::loginitem
