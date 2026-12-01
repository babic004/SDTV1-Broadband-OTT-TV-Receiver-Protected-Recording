#!/usr/bin/env bash
# Zaustavlja procese koje je pokrenuo scripts/run_demo.sh (Chrome demo profil, middleware, head-end).
# Upotreba: scripts/stop_demo.sh [--quiet]
RUN_DIR="$HOME/.local/share/o03-receiver/run"
QUIET="${1:-}"
for name in chrome middleware headend; do
  pid_file="$RUN_DIR/$name.pid"
  [ -f "$pid_file" ] || continue
  pid="$(cat "$pid_file")"
  if kill -0 "$pid" 2>/dev/null; then
    kill "$pid" && [ "$QUIET" != "--quiet" ] && echo "Zaustavljen $name (pid $pid)"
  fi
  rm -f "$pid_file"
done
# Procesi pokrenuti ručno (van run_demo.sh) zauzimaju iste portove — upozori.
if [ "$QUIET" != "--quiet" ]; then
  for port in 8080 8090 8091; do
    if ss -ltn "sport = :$port" 2>/dev/null | grep -q LISTEN; then
      echo "Upozorenje: port $port je i dalje zauzet (proces nije pokrenut preko run_demo.sh)"
    fi
  done
fi
exit 0
