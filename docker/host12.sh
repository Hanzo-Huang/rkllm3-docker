#!/usr/bin/env bash
set -euo pipefail
if [[ ${1:-serve} == serve ]]; then
  for file in /usr/bin/rkllm3-server /usr/lib/librknn3_api{,_rkcp}.so; do
    [[ -s "$file" ]] || { echo "Missing host runtime mount $file" >&2; exit 1; }
  done
  version=$(/usr/bin/rkllm3-server --help 2>&1 | sed -n 's/^version: \([^ ]*\).*/\1/p')
  [[ $version == 1.2.0 && ${RKNN3_TOOLKIT_VERSION:-1.2.0} == 1.2.0 ]] || {
    echo "This image requires RKNN3 server and model toolkit 1.2.0" >&2
    exit 1
  }
  # Host networking exposes the proxy's abstract socket. Keep HTTP private.
  export BIND_HOST=127.0.0.1
fi
exec /app/docker-entrypoint.sh "$@"
