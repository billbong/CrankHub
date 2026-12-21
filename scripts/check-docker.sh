#!/usr/bin/env bash
set -euo pipefail
export CRANK_BIND=127.0.0.1 CRANK_PORT=0
export COMPOSE_PROJECT_NAME=crankhub-smoke
trap 'docker compose down --remove-orphans' EXIT
docker compose up -d --build --wait --wait-timeout 90
base="http://$(docker compose port catalog 8080)"
for file in feed/*.txt; do
    curl -fsS --max-time 10 "$base/$file" | cmp "$file" -
done
test "$(curl -sS -o /dev/null -w '%{http_code}' "$base/server.py")" = 404
echo 'Verified Docker catalog and all games'
