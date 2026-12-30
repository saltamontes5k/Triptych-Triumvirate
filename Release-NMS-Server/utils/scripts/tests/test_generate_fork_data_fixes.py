"""The generator's bot table part: python3 -m unittest discover -s utils/scripts/tests"""
import pathlib
import sys
import unittest

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1]))
import generate_fork_data_fixes as generator  # noqa: E402

SCRIPT = """SET FOREIGN_KEY_CHECKS = 0;
-- a comment
DROP TABLE IF EXISTS `bot_data`;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `bot_data` (
  `id` int(11) NOT NULL
) ENGINE=InnoDB DEFAULT CHARSET=latin1;
LOCK TABLES `bot_data` WRITE;
/*!40000 ALTER TABLE `bot_data` DISABLE KEYS */;
INSERT INTO `bot_data` VALUES (1,'a;b'),(2,'it''s');
UNLOCK TABLES;
SET FOREIGN_KEY_CHECKS = 1;
"""


class BotTables(unittest.TestCase):
    def test_keeps_tables_and_rows_only(self):
        self.assertEqual(generator.bot_tables(SCRIPT), [(
            "bot_data",
            "CREATE TABLE `bot_data` (\n  `id` int(11) NOT NULL\n) ENGINE=InnoDB DEFAULT CHARSET=latin1",
            ["INSERT INTO `bot_data` VALUES (1,'a;b'),(2,'it''s')"],
        )])

    def test_refuses_what_it_does_not_know(self):
        for change in (
            ("UNLOCK TABLES;", "UNLOCK TABLES; ALTER TABLE `bot_data` DROP COLUMN `id`;"),
            ("DROP TABLE IF EXISTS `bot_data`", "DROP TABLE IF EXISTS `character_data`"),
            ("INSERT INTO `bot_data`", "INSERT INTO `bot_later`"),
            ("ENGINE=InnoDB", "ENGINE=MyISAM"),
            ("`bot_data`", "`bot_other`"),
        ):
            with self.subTest(change), self.assertRaises(ValueError):
                generator.bot_tables(SCRIPT.replace(*change))

    def test_the_servers_script(self):
        text = generator.render_bot_tables()
        self.assertEqual(text.count("CREATE TABLE `bot_"), 18)
        self.assertNotIn("DROP TABLE", text)


if __name__ == "__main__":
    unittest.main()
