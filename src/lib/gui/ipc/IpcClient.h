/*
 * KVMspace -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2025-2026 Synergy App Ltd
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QObject>

class QLocalSocket;

namespace kvmspace::gui::ipc {

class IpcClient : public QObject
{
  Q_OBJECT

  // Represents underlying socket state and whether the server responded to the hello message.
  enum class State
  {
    Unconnected,
    Connecting,
    Connected,
    Disconnecting,
  };

public:
  /**
   * @param retryLimit how many times to try before giving up
   * @param retryDelay milliseconds to wait between tries
   */
  explicit IpcClient(
      QObject *parent, const QString &socketName, const QString &typeName, int retryLimit = 3, int retryDelay = 0
  );
  void connectToServer();
  void disconnectFromServer();

  bool isConnected() const
  {
    return m_state == State::Connected;
  }

Q_SIGNALS:
  void connected();
  void connectionFailed();
  void serverShutdown();
  void versionMismatch();

private Q_SLOTS:
  void handleDisconnected();
  void handleErrorOccurred();
  void handleReadyRead();

protected:
  virtual void processCommand(const QString &command, const QStringList &parts)
  {
    Q_UNUSED(command)
    Q_UNUSED(parts)
  }

  void sendMessage(const QString &message);

private:
  void attemptConnection();
  void handleHandshakeMessage(const QStringList &parts);

  QLocalSocket *m_socket;
  State m_state{State::Unconnected};
  QString m_socketName;
  QByteArray m_readBuffer;
  int m_retryCount{0};
  int m_retryLimit;
  int m_retryDelay;
  bool m_retryPending{false};
  QString m_typeName;
};

} // namespace kvmspace::gui::ipc
