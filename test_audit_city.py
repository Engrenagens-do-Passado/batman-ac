"""@brief Verify pairing, denial of ambiguous identities, and City-specific database checks."""

import sqlite3
import unittest
from contextlib import closing

from audit_city import audit, normalize


class CityAuditTests(unittest.TestCase):
    """@brief Each test uses an independent, in-memory model of the catalog's public view."""

    def create(self) -> sqlite3.Connection:
        """@brief Create the minimal public catalog contract with a verified City identity."""
        db = sqlite3.connect(":memory:")
        db.executescript("""
            CREATE TABLE game(title_id,build_id);
            INSERT INTO game VALUES('batman-arkham-city','steam-3718300');
            CREATE TABLE localized_cue(event_id,id,locale,start_ms,end_ms,body,name,rgb);
        """)
        return db

    def test_repeated_line(self):
        """@brief Keep both translations only when the speaker resolves the ambiguous plain text."""
        with closing(self.create()) as db:
            db.executescript("""
                INSERT INTO localized_cue VALUES
                ('dialogue:a',0,'en',0,NULL,'You!','A',1),
                ('dialogue:b',0,'en',0,NULL,'You!','B',2),
                ('dialogue:a',0,'pt-BR',0,NULL,'Você!','A',1),
                ('dialogue:b',0,'pt-BR',0,NULL,'Vocês!','B',2),
                ('movie:c',0,'en',0,1000,'Movie','A',1);
            """)
            result = audit(db, "en", "pt-BR")
            self.assertEqual(result["plain"]["ambiguous"], 2)
            self.assertEqual(result["withLabel"]["translatedWithName"], 2)
            self.assertEqual(result["sourceLines"], 2)
            db.execute("UPDATE localized_cue SET body='Você!' WHERE locale='pt-BR'")
            self.assertEqual(audit(db, "en", "pt-BR")["plain"]["translatedWithoutName"], 2)

    def test_split_mismatch(self):
        """@brief A divergent start invalidates the whole split event, including the first phrase."""
        with closing(self.create()) as db:
            db.executescript("""
                INSERT INTO localized_cue VALUES
                ('dialogue:a',0,'en',0,NULL,'One',NULL,NULL),
                ('dialogue:a',1,'en',1500,NULL,'Two',NULL,NULL),
                ('dialogue:a',0,'pt-BR',0,NULL,'Um',NULL,NULL),
                ('dialogue:a',1,'pt-BR',1700,NULL,'Dois',NULL,NULL);
            """)
            self.assertEqual(audit(db, "en", "pt-BR")["alignment"], {"differentTimes": 2})
            db.execute("DELETE FROM localized_cue WHERE id=1 AND locale='pt-BR'")
            self.assertEqual(audit(db, "en", "pt-BR")["alignment"], {"differentCount": 2})

    def test_identity(self):
        """@brief Do not accept a missing locale, foreign build or accidental punctuation change."""
        self.assertEqual(normalize(" a\t B!\r\n"), "a B!")
        with closing(self.create()) as db:
            with self.assertRaisesRegex(ValueError, "No dialogue"):
                audit(db, "en", "pt-BR")
            db.execute("UPDATE game SET build_id='another-build'")
            with self.assertRaisesRegex(ValueError, "3718300"):
                audit(db, "en", "pt-BR")


if __name__ == "__main__":
    unittest.main()
