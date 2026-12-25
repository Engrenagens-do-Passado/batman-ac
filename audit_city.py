"""@brief Measure City HUD translation coverage without publishing lines, names or package IDs."""

import argparse
from collections import Counter, defaultdict
from contextlib import closing
import json
from pathlib import Path
import sqlite3


def normalize(text: str) -> str:
    """@brief Match the HUD's four space characters while preserving punctuation and Unicode."""
    return " ".join(part for part in text.replace("\r", " ").replace("\n", " ").replace("\t", " ").split(" ") if part)


def tracks(database: sqlite3.Connection, language: str) -> dict:
    """@brief Read only triggered phrases, in the same order as CaptionCatalog.ReadTriggered."""
    events = defaultdict(list)
    for row in database.execute(
        "SELECT event_id, start_ms, body, name, rgb FROM localized_cue "
        "WHERE locale=? AND start_ms IS NOT NULL AND end_ms IS NULL ORDER BY event_id,start_ms,id",
        [language],
    ):
        if not row["event_id"].startswith("dialogue:") or not normalize(row["body"]):
            raise ValueError("Invalid City dialogue row")
        events[row["event_id"]].append(row)
    if not events:
        raise ValueError("No dialogue for " + language)
    return events


def pairing(source: list, target: list) -> str:
    """@brief Single phrases align by event. Split lines also require every boundary to match."""
    if not target:
        return "missingEvent"
    if len(source) != len(target):
        return "differentCount"
    if len(source) > 1 and any(left["start_ms"] != right["start_ms"] for left, right in zip(source, target)):
        return "differentTimes"
    return "aligned"


def audit(database: sqlite3.Connection, hud: str, language: str) -> dict:
    """@brief Count consensus translations and label conflicts separately for plain and named submissions."""
    database.row_factory = sqlite3.Row
    games = database.execute("SELECT title_id,build_id FROM game").fetchall()
    if len(games) != 1 or games[0]["title_id"] != "batman-arkham-city" or games[0]["build_id"] != "steam-3718300":
        raise ValueError("Expected Arkham City GOTY 3718300")
    sources = tracks(database, hud)
    targets = tracks(database, language)
    alignment = Counter()
    keys = defaultdict(set)
    speakers = defaultdict(set)
    plain = Counter()
    labeled = Counter()
    for event, rows in sources.items():
        translated = targets.get(event, [])
        status = pairing(rows, translated)
        alignment[status] += len(rows)
        for index, row in enumerate(rows):
            body = normalize(row["body"])
            plain[body] += 1
            identities = [body]
            if row["name"]:
                label = normalize(row["name"] + ": " + body)
                labeled[label] += 1
                identities.append(label)
            for key in identities:
                if status != "aligned":
                    keys[key].add(None)
                    continue
                destination = translated[index]
                keys[key].add(normalize(destination["body"]))
                speakers[key].add(json.dumps([destination["name"], destination["rgb"]]) if destination["name"] else None)
    return {
        "game": games[0]["title_id"], "build": games[0]["build_id"], "hud": hud, "language": language,
        "sourceEvents": len(sources), "sourceLines": plain.total(),
        "targetLines": sum(map(len, targets.values())), "alignment": dict(alignment),
        "plain": summarize(plain, keys, speakers), "withLabel": summarize(labeled, keys, speakers),
    }


def summarize(counts: Counter, translations: dict, speakers: dict) -> dict:
    """@brief An unresolved duplicate invalidates every occurrence of the same HUD string."""
    result = Counter()
    for key, count in counts.items():
        if None in translations[key]:
            result["unaligned"] += count
        elif len(translations[key]) != 1:
            result["ambiguous"] += count
        elif None in speakers[key] or len(speakers[key]) != 1:
            result["translatedWithoutName"] += count
        else:
            result["translatedWithName"] += count
    return {"distinctInputs": len(counts), "lines": counts.total(), **result}


def main() -> None:
    """@brief Refuse an absent database and open the verified source read-only."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("database", type=Path)
    parser.add_argument("--hud", default="en")
    parser.add_argument("--language", default="pt-BR")
    options = parser.parse_args()
    uri = options.database.resolve(strict=True).as_uri() + "?mode=ro"
    with closing(sqlite3.connect(uri, uri=True)) as db:
        print(json.dumps(audit(db, options.hud, options.language), indent=2))


if __name__ == "__main__":
    main()
