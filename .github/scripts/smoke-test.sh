#!/usr/bin/env bash
# Starts a server and a client from the built package on this machine and
# checks that the client connects to the server over TLS.
# Usage: smoke-test.sh <path to kvmspace-core>
set -u

core="$1"
port=24811
work="$(mktemp -d)"
native() { if command -v cygpath >/dev/null 2>&1; then cygpath -m "$1"; else echo "$1"; fi; }
nwork="$(native "$work")"

mkdir -p "$work/server/tls" "$work/client/tls"

# Git Bash on Windows rewrites an argument that starts with one slash as a path
subject="/CN=KVMspace"
[ "${RUNNER_OS:-}" = "Windows" ] && subject="//CN=KVMspace"
openssl req -x509 -nodes -days 2 -newkey rsa:2048 -subj "$subject" \
  -keyout "$work/key.pem" -out "$work/cert.pem" > "$work/openssl.log" 2>&1 || {
  echo "FAIL: could not create a certificate"
  cat "$work/openssl.log"
  exit 1
}
cat "$work/key.pem" "$work/cert.pem" > "$work/server/tls/kvmspace.pem"
cp "$work/server/tls/kvmspace.pem" "$work/client/tls/kvmspace.pem"

fingerprint="$(openssl x509 -in "$work/cert.pem" -noout -fingerprint -sha256 | sed 's/.*=//; s/://g' | tr 'A-F' 'a-f')"
echo "v2:sha256:$fingerprint" > "$work/client/tls/trusted-servers"
# An installed Windows build keeps trusted fingerprints in the system folder
if [ "${RUNNER_OS:-}" = "Windows" ]; then
  mkdir -p /c/ProgramData/KVMspace/tls
  cp "$work/client/tls/trusted-servers" /c/ProgramData/KVMspace/tls/trusted-servers
fi

cat > "$work/server/layout.conf" <<LAYOUT
section: links
	smoke-server:
		right = smoke-client
	smoke-client:
		left = smoke-server
end
LAYOUT

cat > "$work/server/KVMspace.conf" <<CONF
[core]
computerName=smoke-server
port=$port
preventSleep=false

[computer_smoke-server]
name=smoke-server

[computer_smoke-client]
name=smoke-client

[server]
externalConfig=true
externalConfigFile=$nwork/server/layout.conf

[security]
tlsEnabled=true
checkPeerFingerprints=false
certificate=$nwork/server/tls/kvmspace.pem

[log]
level=DEBUG
CONF

cat > "$work/client/KVMspace.conf" <<CONF
[core]
computerName=smoke-client
port=$port
preventSleep=false

[client]
remoteHost=127.0.0.1

[security]
tlsEnabled=true
certificate=$nwork/client/tls/kvmspace.pem

[log]
level=DEBUG
CONF

server_log="$work/server.log"
client_log="$work/client.log"
server_pid=""
client_pid=""

finish() {
  [ -n "$client_pid" ] && kill "$client_pid" 2>/dev/null
  [ -n "$server_pid" ] && kill "$server_pid" 2>/dev/null
  sleep 1
  [ -n "$client_pid" ] && kill -9 "$client_pid" 2>/dev/null
  [ -n "$server_pid" ] && kill -9 "$server_pid" 2>/dev/null
  echo "::group::server log"; cat "$server_log" 2>/dev/null; echo "::endgroup::"
  echo "::group::client log"; cat "$client_log" 2>/dev/null; echo "::endgroup::"
}

wait_for() { # file, text, seconds
  local i=0
  while [ "$i" -lt "$3" ]; do
    grep -q "$2" "$1" 2>/dev/null && return 0
    sleep 1
    i=$((i + 1))
  done
  return 1
}

"$core" server --new-instance --settings "$nwork/server/KVMspace.conf" > "$server_log" 2>&1 &
server_pid=$!
if ! wait_for "$server_log" "started server" 30; then
  echo "FAIL: the server did not start"
  finish
  exit 1
fi
echo "server started"

"$core" client --new-instance --settings "$nwork/client/KVMspace.conf" > "$client_log" 2>&1 &
client_pid=$!
if ! wait_for "$server_log" 'client "smoke-client" has connected' 40; then
  echo "FAIL: the client did not connect to the server"
  finish
  exit 1
fi
if ! wait_for "$client_log" "connected to server" 10; then
  echo "FAIL: the client did not report a connection"
  finish
  exit 1
fi

if ! kill -0 "$server_pid" 2>/dev/null || ! kill -0 "$client_pid" 2>/dev/null; then
  echo "FAIL: a process stopped after connecting"
  finish
  exit 1
fi

echo "PASS: client connected to server over TLS"
finish
exit 0
