"""Checks Data/*.json: every reference exists and every item can really be obtained."""
import json, pathlib, sys
D = pathlib.Path(__file__).resolve().parent.parent / "Data"
jobs, items, recipes, quests = (json.loads((D / f"{n}.json").read_text(encoding="utf-8")) for n in ("jobs", "items", "recipes", "quests"))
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
bad += [f"{j}: job makes, gathers and gives nothing" for j in sorted(J - {r["job"] for r in recipes} - {i["gathered_by"] for i in items} - {q["given_by"] for q in quests})]
print("\n".join(bad) or f"OK: {len(jobs)} jobs, {len(items)} items, {len(recipes)} recipes, {len(quests)} quests")
sys.exit(bool(bad))
