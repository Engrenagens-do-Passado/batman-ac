"""@brief Stage a marked, single-line HelenHook preview for an isolated Arkham City test."""

import argparse
from contextlib import closing
import hashlib
import json
from pathlib import Path
import shutil
import sqlite3
import subprocess


## @brief These builds use the same Steam distribution on Windows and Proton.
BUILD = "steam-3718300"
## @brief Only this executable has been checked with the preview pack.
DIGEST = "b63ab98f5463d5a636597f1e20e615fb33631d06e344cd507ecd9aab51f0a332"
## @brief Isolate settings and evidence from any eventual live City subtitle profile.
PACK = "batman-city-caption-preview"
## @brief Pin the manifest and the resolver to this checkout, independently of the working directory.
MODULE = Path(__file__).resolve().parents[2] / "tools" / "GameAccessibility"


def resolve(profile: Path, *, live: bool = False) -> dict:
    """@brief Resolve the active mode independently so preview capabilities never enable gameplay."""
    manifest = "city" if live else "city-preview"
    context = "city-live" if live else "city-preview"
    invocation = ["node", str(MODULE / "dist/cli.js"), "resolve",
                  str(MODULE / f"examples/games/{manifest}.json"), str(profile),
                  "--context", str(MODULE / f"examples/contexts/{context}.json")]
    result = subprocess.run(invocation, check=True, stdout=subprocess.PIPE, encoding="utf-8")
    plan = json.loads(result.stdout)
    if not plan["ready"] or any(item["outcome"] != "met" for item in plan["results"].values()
                                if not live or "target" in item):
        raise ValueError("City requires exact matches for the requested controls")
    settings = plan["settings"]
    required = {"city.names", "city.size", "city.captionLanguage", "city.background"}
    if not required.issubset(settings) or set(settings) - required - {"city.colors"}:
        raise ValueError("Set the caption language, size, names and background explicitly")
    if settings["city.names"] and "city.colors" not in settings:
        raise ValueError("Specify speaker colors when names are visible")
    return plan


def write(path: Path, document: dict) -> None:
    """@brief Refuse existing files, including prior profile output."""
    with path.open("x", encoding="utf-8") as stream:
        json.dump(document, stream, indent=2)
        stream.write("\n")


def stage(binary: Path, database: Path, profile: Path, destination: Path) -> None:
    """@brief Require the known game, database, sample and profile before creating a standalone directory."""
    if binary.name != "BatmanAC.exe" or hashlib.sha256(binary.read_bytes()).hexdigest() != DIGEST:
        raise ValueError("Expected BatmanAC.exe from Steam 3718300")
    plan = resolve(profile)
    config = plan["settings"]
    locale = {1: "pt-BR", 2: "en"}[config["city.captionLanguage"]]
    with closing(sqlite3.connect(database.resolve(strict=True).as_uri() + "?mode=ro", uri=True)) as db:
        if db.execute("SELECT title_id,build_id FROM game").fetchall() != [("batman-arkham-city", BUILD)]:
            raise ValueError("Wrong City catalog")
        sample = db.execute("SELECT name FROM localized_cue WHERE locale=? AND event_id=? "
                            "AND start_ms IS NOT NULL AND end_ms IS NULL",
                            [locale, "dialogue:Church_B1_Ch2.upk#4697"]).fetchall()
        if len(sample) != 1 or not sample[0][0]:
            raise ValueError("The localized sample is missing or ambiguous")
    destination.mkdir()
    write(destination / "plan.json", plan)
    home = destination / "helengamehook"
    folder = home / "packs" / PACK
    build = folder / "builds" / BUILD
    build.mkdir(parents=True)
    (home / "config").mkdir()
    write(home / "config/packs.json", {"enabledPacksByExecutable": {binary.name: [PACK]}})
    write(folder / "pack.json", {
        "schemaVersion": 1, "id": PACK, "name": "Arkham City caption preview",
        "targets": [{"gameId": "batman-arkham-city", "executables": [binary.name]}],
        "builds": [BUILD], "config": [
            {"key": key, "type": "int", "defaultValue": value} for key, value in config.items()
        ],
    })
    write(build / "build.json", {
        "id": BUILD, "executable": binary.name, "match": {"fileSize": binary.stat().st_size, "sha256": DIGEST},
        "startupCommands": [], "enableD3d9TextureReplacementHooks": True,
    })
    write(build / "hooks.json", {"hooks": [], "runtimeSlots": [], "stateObservers": []})
    shutil.copyfile(database, build / "captions.db")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binary", type=Path)
    parser.add_argument("database", type=Path)
    parser.add_argument("profile", type=Path)
    parser.add_argument("destination", type=Path)
    options = parser.parse_args()
    stage(options.binary, options.database, options.profile, options.destination)
