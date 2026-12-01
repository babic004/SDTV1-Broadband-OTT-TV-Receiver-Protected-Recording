#!/usr/bin/env bash
# Demo „nedostajući” i „pogrešan” ključ nad snimkom (Q-03, TC-31; specification/interfaces.md Sek. 8).
#
# Upotreba:
#   scripts/demo_keys.sh missing <recording_id>   # sakrije .keys.json (preimenuje u .bak)
#   scripts/demo_keys.sh corrupt <recording_id>   # sačuva original u .bak i pokvari key_hex prvog unosa
#   scripts/demo_keys.sh restore <recording_id>   # vrati original iz .bak
#
# Putanja tabela ključeva čita se iz config/receiver.json (data_root + paths.sys_mem_keys).
set -euo pipefail

CMD="${1:-}"; ID="${2:-}"
[ -n "$CMD" ] && [ -n "$ID" ] || { sed -n '2,10p' "$0"; exit 2; }

CONF="$(dirname "$0")/../config/receiver.json"
KEYDIR="$(python3 -I -c '
import json, os, sys
c = json.load(open(sys.argv[1]))
root = os.path.expanduser(c["paths"]["data_root"])
print(os.path.join(root, c["paths"]["sys_mem_keys"]))
' "$CONF")"

F="$KEYDIR/$ID.keys.json"; B="$F.bak"

case "$CMD" in
  missing)
    [ -f "$F" ] || { echo "Nema fajla: $F" >&2; exit 1; }
    mv "$F" "$B"; echo "Tabela ključeva sakrivena: $B" ;;
  corrupt)
    [ -f "$F" ] || { echo "Nema fajla: $F" >&2; exit 1; }
    cp -p "$F" "$B"
    python3 -I - "$F" <<'PY'
import json, sys
p = sys.argv[1]
t = json.load(open(p))
e = t["entries"][0]
e["key_hex"] = "".join("%x" % (15 - int(ch, 16)) for ch in e["key_hex"])   # invertuje sve bitove ključa
json.dump(t, open(p, "w"), indent=2)
print("Pokvaren key_hex prvog unosa (segmenti %d-%d)" % (e["segment_start"], e["segment_end"]))
PY
    ;;
  restore)
    [ -f "$B" ] || { echo "Nema rezervne kopije: $B" >&2; exit 1; }
    mv "$B" "$F"; echo "Vraćeno: $F" ;;
  *) echo "Nepoznata komanda: $CMD" >&2; exit 2 ;;
esac
