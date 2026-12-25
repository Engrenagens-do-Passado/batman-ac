"""@brief Test the optional PhysX release checks without distributing archives or game files."""

import unittest
from io import BytesIO
from pathlib import Path
from unittest.mock import patch
from zipfile import ZipFile

from city_physx import CORE, ORIGINAL, WINDOWS, PhysXOption, checked


def archive(entries: dict[str, bytes]) -> bytes:
    """@brief Make a minimal, in-memory release layout to exercise the explicit member allowlist."""
    stream = BytesIO()
    with ZipFile(stream, "w") as package:
        for name, payload in entries.items():
            package.writestr(name, payload)
    return stream.getvalue()


class PhysXTests(unittest.TestCase):
    """@brief Verify rejection paths and separation between subtitle staging and optional dependencies."""

    def test_wrong_release(self):
        """@brief A different ZIP with the same name must never reach extraction."""
        with patch.object(Path, "read_bytes", return_value=b"wrong"):
            for expected in (WINDOWS, CORE, ORIGINAL):
                with self.assertRaisesRegex(ValueError, "SHA-256"):
                    checked(Path("wrong"), expected)

    def test_invalid_mode(self):
        """@brief Experimental modes must not silently change the appearance of a scene."""
        with self.assertRaisesRegex(ValueError, "off or exact"):
            PhysXOption(Path("w"), "plus").prepare(Path("BatmanAC.exe"))

    def test_verified_members(self):
        """@brief Preserve the original loader, disable shortcuts and never unpack unrelated ZIP members."""
        windows = archive({
            "UnhobbleX-0.0.2/UnhobbleX-files/loader/PhysXLoader.dll": b"new",
            "UnhobbleX-0.0.2/LICENSE": b"license",
            "UnhobbleX-0.0.2/THIRD_PARTY_NOTICES.txt": b"notices",
            "../other": b"unrelated",
        })
        for mode, threads in (("off", b"0\n"), ("exact", b"12\n")):
            with patch("city_physx.checked", side_effect=[b"core", b"old", windows]) as check:
                files = PhysXOption(Path("w"), mode).prepare(Path("BatmanAC.exe"))
                self.assertEqual([call.args[1] for call in check.call_args_list], [CORE, ORIGINAL, WINDOWS])
                self.assertEqual(files["PhysXLoader.dll.orig"], b"old")
                self.assertEqual(files["PhysXLoader.dll"], b"new")
                self.assertEqual(files["physx_par.txt"], threads)
                self.assertEqual(files["par_nokeys.txt"], b"")
                self.assertNotIn("remaster/unhobblex_live.py", files)
                self.assertNotIn("../other", files)

    def test_missing_member(self):
        """@brief Reject a missing loader even if a similarly named file exists in a different directory."""
        with patch("city_physx.checked", side_effect=[b"core", b"old", archive({"PhysXLoader.dll": b"bad"})]):
            with self.assertRaises(KeyError):
                PhysXOption(Path("w"), "off").prepare(Path("BatmanAC.exe"))


if __name__ == "__main__":
    unittest.main()
