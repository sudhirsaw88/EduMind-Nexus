#!/bin/sh
set -e

if [ ! -f /tmp/edumind.db ]; then
  cp /app/seed.db /tmp/edumind.db
fi

export EDUMIND_DB=/tmp/edumind.db
export EDUMIND_STATIC_DIR=/app/public
export EDUMIND_COOKIE_SECURE=1

if [ -n "${PORT:-}" ]; then
  export PORT
fi

exec /app/edumind_server
