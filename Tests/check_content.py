"""Checks merged game content: every reference exists and every item can really be obtained.

python3 Tests/check_content.py                 the base game
python3 Tests/check_content.py merged.json     base plus mods, as written by modcheck
"""
import json, pathlib, sys
ROOT = pathlib.Path(__file__).resolve().parent.parent
if len(sys.argv) > 1:
    raw = json.loads(pathlib.Path(sys.argv[1]).read_text(encoding="utf-8"))
    LISTS = {"jobs", "items", "recipes", "quests", "guilds", "businesses"}
    content = {k: list(v.values()) if k in LISTS else v for k, v in raw.items()}
else:
    content = {f.stem: json.loads(f.read_text(encoding="utf-8")) for f in (ROOT / "Mods/base/data").glob("*.json")}
jobs, items, recipes, quests = (content[n] for n in ("jobs", "items", "recipes", "quests"))
J = {j["id"] for j in jobs}; I = {i["id"] for i in items}; bad = []
for n, rows in (("job", jobs), ("item", items), ("quest", quests)):
    if len({r["id"] for r in rows}) != len(rows): bad.append(f"duplicate {n} id")
for i in items:
    if i["gathered_by"] and i["gathered_by"] not in J: bad.append(f"{i['id']}: unknown job {i['gathered_by']}")
for r in recipes:
    if r["job"] not in J: bad.append(f"recipe {r['makes']}: unknown job {r['job']}")
    bad += [f"recipe {r['makes']}: unknown item {x}" for x in [r["makes"], *r["uses"]] if x not in I]
for q in quests:
    if q["given_by"] not in J: bad.append(f"quest {q['id']}: unknown job {q['given_by']}")
    bad += [f"quest {q['id']}: unknown item {x}" for x in q["brings"] if x not in I]
have = {i["id"] for i in items if i["gathered_by"]}
while True:
    new = {r["makes"] for r in recipes if set(r["uses"]) <= have} - have
    if not new: break
    have |= new
bad += [f"{x}: no way to obtain it" for x in sorted(I - have)]
used = {x for r in recipes for x in r["uses"]} | {x for q in quests for x in q["brings"]}
bad += [f"{i['id']}: material nothing uses" for i in items if i["kind"] in ("material", "part") and i["id"] not in used]
bad += [f"{j}: job makes, gathers and gives nothing" for j in sorted(J - {r["job"] for r in recipes} - {i["gathered_by"] for i in items} - {q["given_by"] for q in quests} - {j["id"] for j in jobs if j.get("paid_by")})]
biz, guilds = content["businesses"], content["guilds"]
plan = json.loads((ROOT / "Docs/Preproduction/systems.json").read_text(encoding="utf-8"))
for b in biz:
    bad += [f"business {b['id']}: unknown job {x}" for x in [b["owner"], *b["hires"]] if x not in J]
    bad += [f"business {b['id']}: unknown item {x}" for x in b["sells"] if x not in I]
for x in guilds: bad += [f"guild {x['id']}: unknown job {j}" for j in x["for_jobs"] if j not in J]
stage = {x["id"]: x["stage"] for x in plan["systems"]}
if len(stage) != len(plan["systems"]): bad.append("duplicate system id")
for x in plan["systems"]:
    if not 1 <= x["stage"] <= len(plan["stages"]): bad.append(f"system {x['id']}: unknown stage")
    for n in x["needs"]:
        if n not in stage: bad.append(f"system {x['id']}: needs unknown system {n}")
        elif stage[n] > x["stage"]: bad.append(f"system {x['id']}: needs {n}, which is built later")
fac, law = content["factions"], content["law"]
g = fac["government"]
for n, rows in (("rank", g["ranks"]), ("wanted", law["wanted"])):
    if [r["level"] for r in rows] != list(range(1, len(rows) + 1)): bad.append(f"{n} levels are not 1..{len(rows)} in order")
powers = [p for r in g["ranks"] for p in r["gains"]] + g["separate_from_the_ranks"]["powers"]
if len(set(powers)) != len(powers): bad.append("a power is granted twice")
seen = [r["name"] for r in g["ranks"]]
for i, r in enumerate(g["ranks"]):
    if r["chosen_by"] in seen[: i + 1]: bad.append(f"rank {r['name']}: chosen by a rank that is not above it")
if len({c["id"] for c in law["crimes"]}) != len(law["crimes"]): bad.append("duplicate crime id")
for c in law["crimes"]:
    if not 1 <= c["heat"] <= len(law["wanted"]): bad.append(f"crime {c['id']}: heat out of range")
    if c["cell_minutes"] > law["limits"]["max_cell_minutes"]: bad.append(f"crime {c['id']}: sentence over the limit")
print("\n".join(bad) or f"OK: {len(jobs)} jobs, {len(items)} items, {len(recipes)} recipes, {len(quests)} quests, {len(g['ranks'])} ranks, {len(law['crimes'])} crimes, {len(biz)} business types, {len(guilds)} guilds, {len(stage)} systems")
sys.exit(bool(bad))
