#!/usr/bin/env python3
"""
Dodaje (ili menja) korisnika head-end-a: u users.json se upisuje samo token, bez lozinke (interfaces.md Sek. 3).

Upotreba:  python3 headend/add_user.py <korisnik> <lozinka>
"""
import hashlib
import hmac
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))


def main():
    if len(sys.argv) != 3:
        print(__doc__)
        sys.exit(2)
    username, password = sys.argv[1], sys.argv[2]
    config = json.load(open(os.path.join(HERE, "headend_config.json")))
    token = hmac.new(config["server_secret"].encode(), f"{username}:{password}".encode(), hashlib.sha256).hexdigest()
    path = os.path.join(HERE, "users.json")
    users = json.load(open(path)) if os.path.exists(path) else {"users": {}}
    users["users"][username] = token
    json.dump(users, open(path, "w"), indent=2)
    print(f"Korisnik '{username}' upisan u {path}")


if __name__ == "__main__":
    main()
