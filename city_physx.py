"""@brief Build an optional PhysX directory for a new, isolated Arkham City installation."""

from dataclasses import dataclass
from hashlib import sha256
from io import BytesIO
from pathlib import Path
from zipfile import ZipFile


## @brief Official Windows archive for the same public UnhobbleX release.
WINDOWS = "772da9bf75854325c076a888999e70394314de4e16c2b91cd79ea3c56379eb99"
## @brief Steam 3718300 ships a private 2.8.4.6 core. Other Arkham builds are not interchangeable.
CORE = "fd1d9b38c8005de233146ad5f509065820a7603bcaaa0fe48b2ced44160b08ff"
## @brief Refuse to stack loaders or import another mod as the original.
ORIGINAL = "dffd56f7e54fa10f744b62a24c9d17d484e99e4e64181401a5e4ce10d42e4220"


def checked(path: Path, digest: str) -> bytes:
    """@brief Read once and verify exactly the bytes that will be used for local staging."""
    data = path.read_bytes()
    if sha256(data).hexdigest() != digest:
        raise ValueError(f"Unexpected SHA-256 for {path}")
    return data


@dataclass(frozen=True)
class PhysXOption:
    """@brief Explicit opt-in to the tested CPU modes with dependencies supplied by the player."""

    ## @brief Original ZIP from the official v0.0.2 Windows release.
    windows: Path
    ## @brief Off retains the original algorithm. Exact enables parallel work on supported CPU simulations.
    mode: str

    def prepare(self, binary: Path) -> dict[str, bytes]:
        """@brief Verify the local build before creating any output and extract only named release members."""
        if self.mode not in {"off", "exact"}:
            raise ValueError("Choose off or exact")
        checked(binary.parent / "PhysXCore.dll", CORE)
        original = checked(binary.parent / "PhysXLoader.dll", ORIGINAL)
        with ZipFile(BytesIO(checked(self.windows, WINDOWS))) as windows:
            loader = windows.read("UnhobbleX-0.0.2/UnhobbleX-files/loader/PhysXLoader.dll")
            license_text = windows.read("UnhobbleX-0.0.2/LICENSE")
            notices = windows.read("UnhobbleX-0.0.2/THIRD_PARTY_NOTICES.txt")
        return {
            "PhysXLoader.dll": loader,
            "PhysXLoader.dll.orig": original,
            "physx_par.txt": b"12\n" if self.mode == "exact" else b"0\n",
            "par_nokeys.txt": b"",
            "remaster/LICENSE": license_text,
            "remaster/THIRD_PARTY_NOTICES.txt": notices,
        }
