#include <Geode/Geode.hpp>
#include <Geode/ui/GeodeUI.hpp>

using namespace geode::prelude;

#include <SimpleIni.h>
#include "Listing.hpp"

#define fileExists fileExistsInSearchPaths
#define SETTING(type, key_name) Mod::get()->getSettingValue<type>(key_name)

using mlc::parseListingIDs;
using mlc::createListingIDs;

// Values in the ini / text inputs are stored as JSON strings ("My \"level\"").
// If the text is not valid JSON (hand edited file, half typed input) it is used as plain text,
// instead of polluting the level name with a parser error.
std::string escDEC(std::string str) {
    auto result = matjson::parse(str);
    if (result.err()) return str;
    return result.unwrapOrDefault().asString().unwrapOr(str).c_str();
}
std::string escENC(std::string str) {
    return matjson::Value(str).dump().c_str();
}

// Writes a config file (path relative to the config dir / search paths).
// If the game already resolves the file somewhere (e.g. a resource pack) that copy is updated,
// otherwise it is created in the mod config dir. Never writes to a relative path / the working directory.
inline void mlcWriteConfigFile(std::string const& filename, std::string const& content) {
    CCFileUtils::get()->m_fullPathCache.erase(filename.c_str());
    if (fileExists(filename.c_str())) {
        auto path = CCFileUtils::get()->fullPathForFilename(filename.c_str(), false);
        if (auto err = file::writeString(path.c_str(), content).err()) {
            log::error("{}.writeString({}): {}", __FUNCTION__, filename, err.value());
        }
    }
    else {
        auto newfp = Mod::get()->getConfigDir() / filename;
        file::createDirectoryAll(newfp.parent_path()).err();
        if (auto err = file::writeString(newfp, content).err()) {
            log::error("{}.writeString({}): {}", __FUNCTION__, filename, err.value());
        }
    }
}

$execute{
    for (auto path : {
        (Mod::get()->getConfigDir()),
        (Mod::get()->getSaveDir()),
        (Mod::get()->getTempDir())
    }) CCFileUtils::get()->addPriorityPath(utils::string::pathToString(path).c_str());
};

#ifndef EXCLUDE_MLC_LEVELS_MODIFICATION

#include <Geode/modify/LocalLevelManager.hpp>
class $modify(MLE_LocalLevelManager, LocalLevelManager) {
    std::string getMainLevelString(int id) {
        //log::debug("{}({})", __FUNCTION__, id);

        auto filename = "levels/" + utils::numToString(id) + ".string.txt";
        CCFileUtils::get()->m_fullPathCache.erase(filename.c_str());
        if (!fileExists(filename.c_str())) {
            auto newfp = Mod::get()->getConfigDir() / filename;
            file::createDirectoryAll(newfp.parent_path()).err();
            if (auto err = file::writeString(
                newfp, LocalLevelManager::getMainLevelString(id).c_str()
            ).err()) log::error("{}.writeString: {}", __FUNCTION__, err.value());
        }

        auto path = CCFileUtils::get()->fullPathForFilename(filename.c_str(), !"why");
        auto read = file::readString(path.c_str());
        if (auto err = read.err()) {
            //yea
            log::error("{}.readString: {}", __FUNCTION__, err.value());
            //whyyy the fuuuuck i done that
            std::string errlevel = R"(kS38,1_110_2_110_3_112_6_1000_7_1_15_0_18_0_8_1|1_0_2_0_3_0_6_1001_7_1_15_0_18_0_8_1|1_0_2_102_3_255_11_255_12_255_13_255_4_-1_6_1009_7_1_15_1_18_0_8_1|1_255_2_255_3_255_6_1002_5_1_7_1_15_0_18_0_8_1|1_40_2_125_3_255_11_255_12_255_13_255_4_-1_6_1013_7_1_15_1_18_0_8_1|1_40_2_125_3_255_11_255_12_255_13_255_4_-1_6_1014_7_1_15_1_18_0_8_1|1_255_2_255_3_255_6_1004_7_1_15_0_18_0_8_1|1_255_2_255_3_255_6_1003_7_1_15_0_18_0_8_1|1_125_2_255_3_0_11_255_12_255_13_255_4_-1_6_1005_5_1_7_1_15_1_18_0_8_1|1_0_2_255_3_255_11_255_12_255_13_255_4_-1_6_1006_5_1_7_1_15_1_18_0_8_1|,kA13,0,kA15,0,kA16,0,kA14,,kA6,0,kA7,0,kA25,0,kA17,0,kA18,0,kS39,0,kA2,1,kA3,0,kA8,0,kA4,0,kA9,0,kA10,0,kA22,1,kA23,0,kA24,0,kA27,0,kA40,0,kA48,0,kA41,0,kA42,0,kA28,0,kA29,0,kA31,0,kA32,0,kA36,0,kA43,0,kA44,0,kA45,0,kA46,0,kA47,0,kA33,0,kA34,0,kA35,0,kA37,0,kA38,0,kA39,0,kA19,0,kA26,0,kA20,0,kA21,0,kA11,0;
1,2925,2,-45,3,135,155,1,36,1,111,1,112,1,113,20,114,1;
1,1934,2,-45,3,105,155,1,13,1,36,1,406,1,421,1,422,0.5,10,0.5;
1,914,2,495,3,135,155,2,128,0.5,129,0.5,31,YXNk;
1,2899,2,-45,3,165,155,1,36,1,532,1;)";
            errlevel = string::replace(errlevel, "YXNk", ZipUtils::base64URLEncode(
                "Failed to load " + filename + "!\n" + err.value()
            ).c_str());
            return errlevel;
        }

        return read.unwrapOr(LocalLevelManager::getMainLevelString(id));
    };
};

#include <Geode/modify/LevelTools.hpp>
class $modify(MLE_LevelTools, LevelTools) {
    inline static GJGameLevel* DefaultLevel = nullptr;
    static GJGameLevel* getLevel(int levelID, bool dontGetLevelString) {
        //log::debug("{}({}, {})", __FUNCTION__, levelID, dontGetLevelString);

        auto level = DefaultLevel ? DefaultLevel : LevelTools::getLevel(levelID, dontGetLevelString);

        if (levelID == -1) level->m_levelName = "{Coming Soon Page}";
        if (levelID == -2) level->m_levelName = "{The Tower Page}";

        level->m_levelID = levelID; // -1, -2 for listing exists. no default id pls
        level->m_levelType = DefaultLevel == level ? level->m_levelType : GJLevelType::Main;

        if (levelID < 0) return level;

        auto filename = "levels/" + utils::numToString(levelID) + ".object.ini";
        CCFileUtils::get()->m_fullPathCache.erase(filename.c_str());
        if (!fileExists(filename.c_str())) {
            // Create default ini file
            auto newfp = Mod::get()->getConfigDir() / filename;
            file::createDirectoryAll(newfp.parent_path()).err();
            if (auto err = file::writeString(
                newfp, "; Automatically generated."
            ).err()) log::error("{}.writeString: {}", __FUNCTION__, err.value());
            // Write default str file
            LocalLevelManager::sharedState()->getMainLevelString(levelID);
        }

        auto path = CCFileUtils::get()->fullPathForFilename(filename.c_str(), !"why");

        CSimpleIni Ini;
        auto sierr = Ini.LoadFile(path.c_str());

        // The file is rewritten only when a key was missing (first run / new field),
        // not on every getLevel call, and never when it failed to load (would wipe the user's file).
        bool dirty = false;
        auto missing = [&](const char* key) {
            if (Ini.KeyExists("GJGameLevel", key)) return false;
            dirty = true;
            return true;
        };

        //m_levelID
        if (missing("m_levelID")) Ini.SetLongValue(
            "GJGameLevel", "m_levelID", level->m_levelID, "; Level ID "
        );
        else level->m_levelID = Ini.GetLongValue("GJGameLevel", "m_levelID");

        //m_sLevelName
        if (missing("m_levelName")) Ini.SetValue(
            "GJGameLevel", "m_levelName", escENC(level->m_levelName.c_str()).c_str(), "; Level name"
        );
        else level->m_levelName = escDEC(Ini.GetValue("GJGameLevel", "m_levelName")).c_str();

        //m_difficulty
        if (missing("m_difficulty")) Ini.SetLongValue(
            "GJGameLevel", "m_difficulty",
            (int)level->m_difficulty,
            "; Difficulties that LevelPage layer supports:\n"
            "; undef = 0,\n"
            "; Easy = 1,\n"
            "; Normal = 2,\n"
            "; Hard = 3,\n"
            "; Harder = 4,\n"
            "; Insane = 5,\n"
            "; Demon = 6"
        );
        else level->m_difficulty = (GJDifficulty)Ini.GetLongValue("GJGameLevel", "m_difficulty");

        //m_stars
        if (missing("m_stars")) Ini.SetLongValue(
            "GJGameLevel", "m_stars", level->m_stars.value(), "; Stars"
        );
        else level->m_stars = Ini.GetLongValue("GJGameLevel", "m_stars");

        //m_audioTrack
        if (missing("m_audioTrack")) Ini.SetLongValue(
            "GJGameLevel", "m_audioTrack", level->m_audioTrack, "; Audio Track ID"
        );
        else level->m_audioTrack = Ini.GetLongValue("GJGameLevel", "m_audioTrack");

        //m_songID (kept as an alias of m_audioTrack for compatibility with already generated files)
        if (missing("m_songID")) Ini.SetLongValue(
            "GJGameLevel", "m_songID", level->m_audioTrack, "; Song ID (same as m_audioTrack)"
        );
        else level->m_audioTrack = Ini.GetLongValue("GJGameLevel", "m_songID");

        //m_songIDs
        if (missing("m_songIDs")) Ini.SetValue(
            "GJGameLevel", "m_songIDs", escENC(level->m_songIDs.c_str()).c_str(), "; List of Song IDs"
        );
        else level->m_songIDs = escDEC(Ini.GetValue("GJGameLevel", "m_songIDs")).c_str();

        //m_sfxIDs
        if (missing("m_sfxIDs")) Ini.SetValue(
            "GJGameLevel", "m_sfxIDs", escENC(level->m_sfxIDs.c_str()).c_str(), "; List of SFX IDs"
        );
        else level->m_sfxIDs = escDEC(Ini.GetValue("GJGameLevel", "m_sfxIDs")).c_str();

        //m_twoPlayerMode
        if (missing("m_twoPlayerMode")) Ini.SetBoolValue(
            "GJGameLevel", "m_twoPlayerMode", level->m_twoPlayerMode, "; Two player mode (true/false)"
        );
        else level->m_twoPlayerMode = Ini.GetBoolValue("GJGameLevel", "m_twoPlayerMode");

        //m_capacityString
        if (missing("m_capacityString")) Ini.SetValue(
            "GJGameLevel", "m_capacityString", escENC(level->m_capacityString.c_str()).c_str(), "; Capacity String"
        );
        else level->m_capacityString = escDEC(Ini.GetValue("GJGameLevel", "m_capacityString")).c_str();

        if (sierr < 0) {
            auto err = std::string();
            if (sierr == SI_FAIL) err = "Generic failure";
            if (sierr == SI_NOMEM) err = "Out of memory";
            if (sierr == SI_FILE) err = "File error\n" + std::string(strerror(errno));
            level->m_levelName = "[INI ERROR]: " + err;
            level->m_difficulty = GJDifficulty::Harder;
        }
        else if (dirty) Ini.SaveFile(path.c_str());

        return level;
    };
    static bool verifyLevelIntegrity(std::string p0, int p1) {
        return true;
    }
    static std::string getAudioFileName(int p0) {
        //log::debug("{}:{}({})", __func__, __LINE__, p0);
        if (auto as = fmt::format("audio.{}.mp3", p0); fileExists(as.c_str())) return as.c_str();
        if (auto as = fmt::format("audio/{}.mp3", p0); fileExists(as.c_str())) return as.c_str();
        return LevelTools::getAudioFileName(p0).c_str();
    };
};

#include <Geode/modify/MusicDownloadManager.hpp>
class $modify(MLE_MusicDownloadManager, MusicDownloadManager) {
    std::string pathForSFX(int id) {
        //log::debug("{}:{}({})", __func__, __LINE__, id);
        std::filesystem::path ref = MusicDownloadManager::pathForSFX(id).c_str();
        std::string ext = utils::string::pathToString(ref.extension());
        if (auto as = fmt::format("sfx/{}{}", id, ext); fileExists(as.c_str())) {
            return CCFileUtils::get()->fullPathForFilename(as.c_str(), 0);
        }
        if (auto as = fmt::format("sfx.{}{}", id, ext); fileExists(as.c_str())) {
            return CCFileUtils::get()->fullPathForFilename(as.c_str(), 0);
        }
        return MusicDownloadManager::pathForSFX(id);
    };
    std::string pathForSong(int id) {
        //log::debug("{}:{}({})", __func__, __LINE__, id);
        if (auto sc = CCScene::get())
            if (sc->getChildByType<LoadingLayer>(0))
                return MusicDownloadManager::pathForSong(id);
        std::filesystem::path ref = MusicDownloadManager::pathForSong(id).c_str();
        std::string ext = utils::string::pathToString(ref.extension());
        if (auto as = fmt::format("songs/{}{}", id, ext); fileExists(as.c_str())) {
            return CCFileUtils::get()->fullPathForFilename(as.c_str(), 0);
        }
        if (auto as = fmt::format("song.{}{}", id, ext); fileExists(as.c_str())) {
            return CCFileUtils::get()->fullPathForFilename(as.c_str(), 0);
        }
        return MusicDownloadManager::pathForSong(id);
    }
};

#endif//EXCLUDE_MLC_LEVELS_MODIFICATION

#ifndef EXCLUDE_MLC_LISTING_OVERTAKE

#include <Geode/modify/BoomScrollLayer.hpp>
class $modify(BoomScrollLayerLevelSelectExt, BoomScrollLayer) {
    static BoomScrollLayer* create(cocos2d::CCArray * pages, int unk1, bool unk2, cocos2d::CCArray * unk3, DynamicScrollDelegate * delegate) {
        if (delegate and unk3) {
            if (auto layer = exact_cast<LevelSelectLayer*>(delegate)) { //is created for LevelSelectLayer
                auto file = "levels/_list.txt";
                CCFileUtils::get()->m_fullPathCache.erase(file);
                if (!fileExists(file)) { // Create default file
                    auto path = Mod::get()->getConfigDir() / file;
                    file::createDirectoryAll(path.parent_path()).err();
                    //fuck
                    std::vector<int> ids;
                    for (auto level : CCArrayExt<GJGameLevel*>(unk3)) ids.push_back(level->m_levelID);
                    //write
                    if (auto err = file::writeString(
                        path, createListingIDs(ids)
                    ).err()) log::error("{}.writeString: {}", __FUNCTION__, err.value());
                }
                auto path = CCFileUtils::get()->fullPathForFilename(file, !"why");
                auto read = file::readString(path.c_str());

                if (read.err()) {
                    log::error("{}.readString: {}", __FUNCTION__, read.err().value());
                    if (layer) queueInMainThread( // hi Node IDs
                        [file, read, layer = Ref(layer)] {
                            auto label = CCLabelBMFont::create(
                                fmt::format("Error reading {}:\n{}", file, read.err().value()).c_str(),
                                "bigFont.fnt"
                            );
                            label->setID("err-label"_spr);
                            label->setAlignment(kCCTextAlignmentCenter);
                            label->setWidth(500.000f);
                            label->setPosition(layer->getContentSize() / 2);
                            layer->addChild(label, 999);
                            limitNodeSize(label, layer->getContentSize() * 0.4f, 999.f, 0.1f);
                        }
                    );
                }

                unk3->removeAllObjects();

                for (auto id : parseListingIDs(read.unwrapOr(""))) unk3->addObject(
                    GameLevelManager::get()->getMainLevel(id, 0)
                );

                if (!unk3->count()) {
                    unk3->addObject(GameLevelManager::get()->getMainLevel(-1, 0));
                    if (pages) for (auto page : CCArrayExt<CCNode*>(pages)) page->setScale(0.f);
                }
            };
        }
        return BoomScrollLayer::create(pages, unk1, unk2, unk3, delegate);
    }
};

#include <Geode/modify/LevelSelectLayer.hpp>
class $modify(MLE_LevelSelectExt, LevelSelectLayer) {
    inline static int LastPlayedPage, LastPlayedPageLevelID, ForceNextTo;
    void keyDown(cocos2d::enumKeyCodes p0, double p1) {
        LevelSelectLayer::keyDown(p0, p1);
        if (auto scroll = typeinfo_cast<BoomScrollLayer*>(this->m_scrollLayer)) {
            MLE_LevelSelectExt::ForceNextTo = scroll->m_page;
        }
    }
    bool init(int instpage) {
        if (instpage + 1 == LastPlayedPageLevelID) instpage = LastPlayedPage;
        if (ForceNextTo) { instpage = ForceNextTo; ForceNextTo = 0; }
        return LevelSelectLayer::init(instpage);
    }
};

#include <Geode/modify/LevelPage.hpp>
class $modify(MLE_LevelPageExt, LevelPage) {
    void updateDynamicPage(GJGameLevel * pLevel) { //dynamic page update function is hell
        Ref level = pLevel;
        LevelPage::updateDynamicPage(level);
        if (auto difficultySprite = m_difficultySprite) {
            auto diffID = static_cast<int>(level->m_difficulty);

            auto sz = difficultySprite->getContentSize(); //limitNodeSize

            auto frameName = fmt::format("diffIcon_{:02d}_btn_001.png", diffID);
            if (CCSpriteFrameCache::get()->m_pSpriteFrames->objectForKey(frameName.c_str())) {
                auto frame = CCSpriteFrameCache::get()->spriteFrameByName(frameName.c_str());
                if (frame) difficultySprite->setDisplayFrame(frame);
            }
            else {
                auto image = CCSprite::create(frameName.c_str());
                if (image) difficultySprite->setDisplayFrame(image->displayFrame());
            }

            limitNodeSize(difficultySprite, sz, 999.f, 0.1f);
        }
    }

    bool init(GJGameLevel * level) {
        if (!LevelPage::init(level)) return false;
        return true;
    }
    void onPlay(cocos2d::CCObject * sender) {
        if (auto a = getParent()) if (auto scroll = typeinfo_cast<BoomScrollLayer*>(a->getParent())) {
            MLE_LevelSelectExt::LastPlayedPage = scroll->pageNumberForPosition(this->getPosition());
            MLE_LevelSelectExt::LastPlayedPageLevelID = this->m_level->m_levelID.value();
        }
        LevelPage::onPlay(sender);
    }
    void saveCurrentPageForForceNextTo() {
        if (auto a = getParent()) if (auto scroll = typeinfo_cast<BoomScrollLayer*>(a->getParent())) {
            MLE_LevelSelectExt::ForceNextTo = scroll->pageNumberForPosition(this->getPosition());
        }
    }
    void onSecretDoor(CCObject * sender) { saveCurrentPageForForceNextTo(); LevelPage::onSecretDoor(sender); }
    void onTheTower(CCObject * sender) { saveCurrentPageForForceNextTo(); LevelPage::onTheTower(sender); }
};

#endif//EXCLUDE_MLC_LISTING_OVERTAKE

#ifndef EXCLUDE_MLC_INGAME_CONFIG_SUPPORT

inline bool isMainLevel(GJGameLevel* level) {
    return level && (level->m_levelType == GJLevelType::Main || level->getUserObject("main-level") != nullptr);
}

#include <Geode/modify/LevelEditorLayer.hpp>
class $modify(MLE_LevelEditorLayer, LevelEditorLayer) {
    bool saveLevel() {
        auto asd = LevelEditorLayer::saveLevel();
        auto level = m_level;
        if (isMainLevel(level)) {
            auto id = utils::numToString(level->m_levelID.value());
            mlcWriteConfigFile("levels/" + id + ".string.txt", level->m_levelString.c_str());
            mlcWriteConfigFile("levels/" + id + ".object.ini", std::string("; Rewritten by ") + (GameManager::get()->m_playerName).c_str());
            MLE_LevelTools::DefaultLevel = level;
            LevelTools::getLevel(level->m_levelID, true);
            MLE_LevelTools::DefaultLevel = nullptr;
            Notification::create("Level saved and files updated!", NotificationIcon::Success)->show();
        }
        return asd;
    }
};

#include <Geode/modify/EditorUI.hpp>
class $modify(MLE_EditorUI, EditorUI) {
    void showInfoPopup(float = 0.f) {
        auto pop = MDPopup::create(
            "Main Level Config Editor!"
            ,
            "Note:" "\n"
            "* Level settings button open special tools." "\n"
            "* Saving actually writes files." "\n"
            "\n"
            "This message says you actually edit main level..."
            , 
            "OK"
        );
        pop->m_scene = (this);
        pop->show();
    }
    bool init(LevelEditorLayer * editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;
        if (isMainLevel(m_editorLayer->m_level)) scheduleOnce(
            schedule_selector(MLE_EditorUI::showInfoPopup), 0.f
        );
        return true;
    }
    void openSetupWindows(float = 0.f) {
        auto popup = createQuickPopup(
            "Main Level Config",
            "\n \n \n \n \n \n",
            "Close", nullptr, [editor = Ref(m_editorLayer)](void*, bool qwe) {}
        );
        Ref level = m_editorLayer->m_level;
        //m_levelName
        auto m_levelNameINP = TextInput::create(300.f, "");
        m_levelNameINP->setCallback([level](auto& str) { level->m_levelName = escDEC(str).
