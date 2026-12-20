# Main Levels Config

Edit main levels at runtime based on config.

**Requires:** Geometry Dash **2.2081** and Geode **5.11.2**.

Everything lives in the mod's [config dir](https://docs.geode-sdk.org/functions/geode/dirs/getModConfigDir). Basic [tutorial video](https://youtu.be/VTVOser006E).

## Tools i think you would needy for:

**Main Levels Config** allows you load and save secret coins (that disappear without hack) but this **add them to create tab**:

<mod:legowiifun.unlisted_objects_in_editor>

## Config dir layout

```
<config dir>/
├─ levels/
│  ├─ _list.txt          which levels are shown in LevelSelectLayer
│  ├─ <id>.object.ini    level properties (name, difficulty, stars, ...)
│  └─ <id>.string.txt    the level data itself
├─ audio/<id>.mp3        (or audio.<id>.mp3)
├─ sfx/<id>.ogg          (or sfx.<id>.ogg)
└─ songs/<id>.<ext>      (or song.<id>.<ext>)
```

Missing files are generated automatically from the game's defaults the first time they are needed.

## Level configuration

Each main level can have its own config file: `levels/<id>.object.ini`

```ini
[GJGameLevel]
m_levelName = "Stereo Madness"
m_difficulty = 1
m_stars = 1
m_audioTrack = 0
m_songIDs = ""
m_sfxIDs = ""
m_twoPlayerMode = false
m_capacityString = ""
```

**Supported fields** (section `[GJGameLevel]`):

- `m_levelID` - level id
- `m_levelName` - level display name (JSON string, plain text works too)
- `m_difficulty` - 0 = undefined, 1 = Easy, 2 = Normal, 3 = Hard, 4 = Harder, 5 = Insane, 6 = Demon
- `m_stars` - star count
- `m_audioTrack` / `m_songID` - audio track ID (`m_songID` is an alias of `m_audioTrack`)
- `m_songIDs`, `m_sfxIDs` - lists of custom song/sfx IDs
- `m_twoPlayerMode` - true/false
- `m_capacityString` - capacity string

Keys that are missing get added automatically with the current value, so you only have to keep the ones you want to change.
If the file can't be loaded the level is shown as `[INI ERROR]: ...` and **the file is not touched**.

Level string is stored in `levels/<id>.string.txt` (auto-saved when editing in editor).

## Level listing

`levels/_list.txt` controls LevelSelectLayer pages. Format: `1,2,3` or ranges `1:5,7,9:12` (reversed ranges like `5:1` work too).
`-1` is the "Coming Soon" page and `-2` is the Tower page. Spaces are ignored, invalid entries are skipped.
An empty list shows the Coming Soon page.

Edit it via **Geode settings button** (gear icon in mod popup) - opens real-time list editor.

## Editor integration

When editing a main level:

- **Gear button** opens config popup (name, difficulty, stars, track)
- **Coin button** converts all User Coins -> Secret Coins with auto-numbering
- **Trash button** resets level to default or removes from listing

## Custom audio assets

The mod allows you to override/add game's audio assets by placing your own files inside the mod's **config directory**.
Supported paths (relative to config dir):

- **Audio**: `audio/<id>.mp3` or `audio.<id>.mp3`
- **SFX**: `sfx/<id>.ogg` or `sfx.<id>.ogg`
- **Songs**: `songs/<id>.<ext>` or `song.<id>.<ext>`

The extension (`.mp3` or `.ogg`) must match the original file's extension used by the game.
The mod checks these custom locations **before** falling back to default game paths.

---

#### <cr>The mod uses Cocos2d's file system. Config dir is NOT the only place - any path added to search priorities works.
`Resource packs, geode resources, mod resources root`</c>

---

## Custom difficulty icons

Place `diffIcon_<ID>_btn_001.png` (ID has two digits, e.g. `diffIcon_03_btn_001.png`) anywhere in search paths to override difficulty sprite.

## Misc

- Level position is remembered when entering Secret Door / Tower
- `verifyLevelIntegrity` is bypassed for main levels

## Building

Requires the [Geode SDK](https://docs.geode-sdk.org/getting-started/) **v5.11.2** (`GEODE_SDK` environment variable, `geode sdk install` / `geode sdk update v5.11.2` with the Geode CLI) and a C++23 compiler.

```
cmake -B build
cmake --build build --config RelWithDebInfo
```

The pure-C++ list parser has unit tests that don't need Geode:

```
g++ -std=c++17 -Isrc tests/listing_test.cpp -o listing_test && ./listing_test
```
