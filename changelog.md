# v1.0.0-beta.7

- Targets Geometry Dash 2.2081 and Geode 5.11.2 (file paths, error handling and scene switching adapted from Geode 6 APIs)
- Fixed `m_sfxIDs` from the level config being applied to `m_songIDs` (SFX list was never loaded and the song list got overwritten)
- Config files are now written only when something changed (no more disk writes on every level load and every 0.1s in the list editor)
- A level `.ini` that fails to load is no longer overwritten with defaults
- Invalid values in `_list.txt` are skipped instead of becoming level `0`; spaces are allowed; huge ranges are limited
- Files are always written inside the config dir (never to the game's working directory) when they didn't exist yet
- Names that aren't valid JSON are used as plain text instead of getting a parser error appended to the level name
- Fixed a possible crash when confirming "Edit Main Level" after the level cell was already gone
- Level list editor: "Add ID" with an empty field no longer adds level `0`
- Code cleanup: list parsing moved to `Listing.hpp` (with unit tests in `tests/`)
