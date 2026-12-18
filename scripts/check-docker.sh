#!/usr/bin/env bash
set -euo pipefail
export CRANK_BIND=127.0.0.1
export COMPOSE_PROJECT_NAME=crankhub-smoke
trap 'docker compose down --remove-orphans' EXIT
docker compose up -d --build --wait --wait-timeout 90
for file in feed/*.txt; do
    curl -fsS --max-time 10 "http://127.0.0.1:8080/$file" | cmp "$file" -
done
test "$(curl -sS -o /dev/null -w '%{http_code}' http://127.0.0.1:8080/server.py)" = 404
echo 'Verified Docker catalog and all games'
