"""@brief Check a rebuilt City TV catalog against the original multilingual import, without printing dialogue."""

import argparse
from contextlib import closing
import json
from pathlib import Path
import sqlite3


def compare(db: sqlite3.Connection) -> dict:
    """@brief Require identical non-TV data, movie timings, source characters and complete credited translations."""
    for schema in ["main", "previous"]:
        games = db.execute(f"SELECT title_id,build_id FROM {schema}.game").fetchall()
        if len(games) != 1 or games[0][0] != "batman-arkham-city" or games[0][1] != "steam-3718300":
            raise ValueError("Expected City GOTY 3718300")
    for source in ["main", "previous"]:
        target = "previous" if source == "main" else "main"
        for projection, condition in [
            ["*", "end_ms IS NULL"],
            ["event_id,id,locale,start_ms,end_ms,kind,origin,voice_type", "end_ms IS NOT NULL"],
        ]:
            difference = db.execute(f"SELECT {projection} FROM {source}.localized_cue WHERE {condition} "
                                    f"EXCEPT SELECT {projection} FROM {target}.localized_cue WHERE {condition} LIMIT 1")
            if difference.fetchone() is not None:
                raise ValueError("Dialogue or movie metadata changed")
    counts = {}
    total = 0
    for row in db.execute("""
        SELECT old.locale, old.body, new.body, new.speaker_id, new.name, new.rgb,
               old.speaker_id, old.name, old.rgb
        FROM previous.localized_cue AS old JOIN main.localized_cue AS new USING(event_id,id,locale)
        WHERE old.end_ms IS NOT NULL
    """):
        total += 1
        locale, original, replacement, speaker, name, rgb, old_speaker, old_name, old_rgb = row
        if "@TVMOVIE." in original or "@PDLC." in original:
            if speaker != original.split("@", 1)[0].strip() or not name or rgb is None:
                raise ValueError("Missing or changed City speaker")
            if not replacement.strip() or "@TVMOVIE." in replacement or "@PDLC." in replacement:
                raise ValueError("Missing or unresolved City text")
            counts[locale] = counts.get(locale, 0) + 1
        elif original != replacement or speaker != old_speaker or name != old_name or rgb != old_rgb:
            raise ValueError("Literal movie caption changed")
    if total != 760 or len(counts) != 11 or sum(counts.values()) != 518:
        raise ValueError("Unexpected multilingual City baseline")
    return {"movieCues": total, "resolved": sum(counts.values()), "byLocale": counts, "dialogueChanged": False}


def main() -> None:
    """@brief Both inputs must exist and remain read-only throughout the comparison."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("previous", type=Path)
    parser.add_argument("rebuilt", type=Path)
    options = parser.parse_args()
    with closing(sqlite3.connect(options.rebuilt.resolve(strict=True).as_uri() + "?mode=ro", uri=True)) as db:
        db.execute("ATTACH DATABASE ? AS previous", [options.previous.resolve(strict=True).as_uri() + "?mode=ro"])
        db.execute("PRAGMA temp_store=MEMORY")
        print(json.dumps(compare(db), indent=2, sort_keys=True))


if __name__ == "__main__":
    main()
