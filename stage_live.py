"""@brief Stage the two City subtitle callbacks in a fresh isolated HelenHook pack."""

import argparse
from contextlib import closing
import hashlib
from pathlib import Path
import shutil
import sqlite3

from city_physx import PhysXOption
from stage_preview import BUILD, DIGEST, resolve, write

## @brief Kept separate from the preview so a fixed sample cannot cover live dialogue.
PACK = "batman-city-subtitles"


def bind(build: Path, channel: int) -> dict:
    """@brief Intercept only the borrowed FString copied by SetSubtitle or SetSubtitles on Steam 3718300."""
    if channel == 1:
        location = "0x00869068"
        original = "8B442424508D4C240C"
    elif channel == 2:
        location = "0x008334C8"
        original = "8B44242C508D4C240C"
    else:
        raise ValueError("Unknown City GFx channel")
    # Both wrappers copy the string immediately. The C callback returns the original
    # or a borrowed empty string. Leave the other two plural-wrapper arguments intact.
    prefix = bytes.fromhex(original[:8] + " 6A") + bytes([channel]) + bytes.fromhex("50 B8")
    bridge = prefix + bytes.fromhex("00000000 FFD0 83C408 " + original[8:] + " E900000000")
    name = f"city-subtitle-{channel}"
    asset = f"assets/native/{name}.bin"
    with (build / asset).open("xb") as stream:
        stream.write(bridge)
    return {
        "id": name, "module": "BatmanAC.exe", "rva": location, "expectedBytes": original,
        "action": "inline-jump-to-pack-blob", "overwriteLength": 9, "resumeOffsetFromTarget": 9,
        "blob": {"assetPath": asset, "entryOffset": 0, "relocations": [
            {"offset": len(prefix), "encoding": "abs32", "source": {
                "kind": "module-export", "module": "HelenGameHook.dll", "export": "HelenCitySubtitle"}},
            {"offset": len(bridge) - 4, "encoding": "rel32", "source": {"kind": "hook-resume"}},
        ]},
    }


def stage(binary: Path, database: Path, profile: Path, destination: Path,
          physx: PhysXOption | None = None, *, remaster: bool = False) -> None:
    """@brief Validate the exact executable, original HUD and translation before publishing the pack."""
    if binary.name != "BatmanAC.exe" or hashlib.sha256(binary.read_bytes()).hexdigest() != DIGEST:
        raise ValueError("Expected BatmanAC.exe from Steam 3718300")
    if destination.resolve().is_relative_to(binary.resolve().parents[2]):
        raise ValueError("Stage outside the game installation")
    extras = physx.prepare(binary) if physx is not None else {}
    plan = resolve(profile, live=True)
    settings = dict(plan["settings"])
    if not settings["city.names"]:
        settings["city.colors"] = 0
    display = {1: "pt-BR", 2: "en"}[settings["city.captionLanguage"]]
    with closing(sqlite3.connect(database.resolve(strict=True).as_uri() + "?mode=ro", uri=True)) as db:
        db.execute("PRAGMA trusted_schema=OFF")
        if db.execute("SELECT title_id,build_id FROM game").fetchall() != [("batman-arkham-city", BUILD)]:
            raise ValueError("Wrong City catalog")
        for locale in {"en", display}:
            if not db.execute("SELECT 1 FROM localized_cue WHERE locale=? AND event_id LIKE 'dialogue:%' "
                              "AND start_ms IS NOT NULL AND end_ms IS NULL LIMIT 1", [locale]).fetchone():
                raise ValueError("Missing HUD dialogue in " + locale)
    if remaster or extras:
        settings["city.remaster"] = 1
    destination.mkdir()
    write(destination / "plan.json", plan)
    home = destination / "helengamehook"
    pack = home / "packs" / PACK
    build = pack / "builds" / BUILD
    (build / "assets/native").mkdir(parents=True)
    (home / "config").mkdir()
    write(home / "config/packs.json", {"enabledPacksByExecutable": {binary.name: [PACK]}})
    write(pack / "pack.json", {
        "schemaVersion": 1, "id": PACK, "name": "Arkham City single-player subtitles",
        "targets": [{"gameId": "batman-arkham-city", "executables": [binary.name]}],
        "builds": [BUILD], "config": [
            {"key": key, "type": "int", "defaultValue": value} for key, value in settings.items()
        ],
    })
    write(build / "build.json", {
        "id": BUILD, "executable": binary.name, "match": {"fileSize": binary.stat().st_size, "sha256": DIGEST},
        "startupCommands": [], "enableD3d9TextureReplacementHooks": True,
    })
    write(build / "hooks.json", {"hooks": [bind(build, 1), bind(build, 2)], "runtimeSlots": [], "stateObservers": []})
    shutil.copyfile(database, build / "captions.db")
    for name, data in extras.items():
        target = destination / name
        target.parent.mkdir(exist_ok=True)
        with target.open("xb") as stream:
            stream.write(data)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binary", type=Path)
    parser.add_argument("database", type=Path)
    parser.add_argument("profile", type=Path)
    parser.add_argument("destination", type=Path)
    parser.add_argument("--remaster", action="store_true", help="Enable the in-game window menu for this session")
    parser.add_argument("--unhobblex", type=Path, metavar="WINDOWS_ZIP",
                        help="Use the official Windows 0.0.2 ZIP for local staging only")
    parser.add_argument("--physx", choices=("off", "exact"), help="Start in original or parallel mode")
    options = parser.parse_args()
    if bool(options.unhobblex) != bool(options.physx):
        parser.error("Supply --unhobblex and --physx together")
    extra = PhysXOption(options.unhobblex, options.physx) if options.unhobblex else None
    stage(options.binary, options.database, options.profile, options.destination, extra, remaster=options.remaster)
