#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
g++ -O2 -std=c++20 -Iinclude src/roster_test.cpp -o /tmp/roster_test && /tmp/roster_test
g++ -O2 -std=c++20 -Iinclude src/story_test.cpp -o /tmp/story_test && /tmp/story_test
g++ -O2 -std=c++20 -Iinclude src/rollback_test.cpp src/simulation.cpp -o /tmp/rollback_test && /tmp/rollback_test
python3 -c 'import pathlib; s=pathlib.Path("web/index.html").read_text(); ids=["p1-sel","p2-sel","st-sel","ch-sel","ch-win","ch-reset","csu-hud","csu-input-hud","csu-ov-chk"]; missing=[i for i in ids if i not in s]; assert not missing, f"Missing HUD IDs: {missing}"; print("WEB_HUD_CHECK_PASS")'
echo "ALL_CHECKS_PASS"
