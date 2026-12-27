// SPDX-FileCopyrightText: 2026 Max Chernyak
// SPDX-License-Identifier: MIT

#pragma once
#include <cstdint>

// Places in GOG's heroes4.exe, English Complete 3.0.
// Prefer to keep guest addresses here or in the game wrapper that uses them.
namespace flip::game {
using Address = uint32_t;
namespace va {
constexpr Address Top = 0xABACF4;        // t_window* paint root
constexpr Address Modal = 0xABACE4;      // t_window* input root (720C80)
constexpr Address Focus = 0xABACD0;      // t_window* keyboard focus
constexpr Address Back = 0xAD254C;       // DirectDraw offscreen surface
constexpr Address Hit = 0x7212E0;        // cdecl(x,y) -> t_window*, includes capture
constexpr Address Move = 0x71EEE0;       // t_window::move(parent rect*, repaint)
constexpr Address Invalidate = 0x71FD10; // t_window::invalidate(local rect*)
constexpr Address MapResize = 0x4F5480;  // t_adventure_map_window::on_size(rect*)
constexpr Address MapScroll = 0x4F8F40;  // t_adventure_map_window::scroll_to(x,y), clamped
}
namespace vt { // primary vtables
constexpr Address Memory16 = 0x97D1B4, Raw16 = 0x97D924; // 16-bit t_memory_bitmap, t_bitmap_raw_16
constexpr Address MainMenu = 0x98BABC, MenuButton = 0x98BA44;
constexpr Address Adventure = 0x979720, Map = 0x979BC0, AIProgress = 0x978CF0;
constexpr Address CombatResults = 0x98686C, CreatureSelect = 0x985264;
constexpr Address CombatOptions = 0x9867A4;
constexpr Address Combat = 0x984388, Battlefield = 0x97D1BC, Town = 0x9966E4;
constexpr Address Cinematic = 0x986574; // fullscreen movie
constexpr Address Bink = 0x97D600, Progress = 0x98ED34;
constexpr Address Mouse = 0x98D174, Drag = 0x9880FC, Balloon = 0x988EF4;
constexpr Address BitmapLayer = 0x97D884, CachedLayer = 0x97D80C, Button = 0x97E0A4, Toggle = 0x995C9C;
constexpr Address Window = 0x988864; // t_window, the base every other window overrides
constexpr Address DropTarget = 0x984C34, Portrait = 0x985184, CreatureInfo = 0x9851F0, SkillIcon = 0x994494, SpellIcon = 0x994A54;
constexpr Address CreatureIcon = 0x98502C, DragArtifact = 0x988014, IconGroup = 0x97D704, Background = 0x99836C;
constexpr Address BasicDialog = 0x97CA98, RawBitmap = 0x97D9CC;
constexpr Address CombatModel = 0x9828E0, Split = 0x995444, Recruit = 0x9902B8, CreaturePortal = 0x986918;
constexpr Address Marketplace = 0x98705C, ViewWorld = 0x987DF0;
constexpr Address Shop = 0x97DA60, ShopButton = 0x97DACC;
constexpr Address Build = 0x97E490, BuildingDetail = 0x97E188;
constexpr Address Chest = 0x997CA4, SkillChoice = 0x9943F4, ArtifactIcon = 0x97BCC4, LuckIcon = 0x98AD64, MoraleIcon = 0x98D094;
constexpr Address ArmyDialog = 0x97AD24, ArmyDialogGarrison = 0x97B124, ArmyDialogTown = 0x97B000, ArmyInfo = 0x97B1D0;
constexpr Address People = 0x9852D0; // t_creature_toggle_window: heroes to pick from
// What one finds on the map, each with a story and often a hero to pick.
constexpr Address MagicGem = 0x986EE4, School = 0x987770, WarInstitute = 0x987F18, KnowledgeTree = 0x987A58;
constexpr Address Altar = 0x985974, Beastmaster = 0x985A58, ManaVortex = 0x986FC0, Teleporter = 0x98798C;
constexpr Address Coliseum = 0x986630, EnemyRuns = 0x9869C4, Charm = 0x98641C, Seminary = 0x993910;
constexpr Address Garrison = 0x986BE0, Spoils = 0x985C8C;
constexpr Address Sanctuary = 0x990960;
constexpr Address Caravans = 0x986270, CaravanTo = 0x986190, CaravansComing = 0x986338, CaravansHere = 0x9860B0;
constexpr Address CreatureArray = 0x984CA8, Morale = 0x98D100, Luck = 0x97AF50, Tavern = 0x98A5F8, MageGuild = 0x98B538;
constexpr Address NewMap = 0x98D524, NewMapOptions = 0x98D654, Campaign = 0x985E10, Scenario = 0x985D9C, ScenarioInfo = 0x990CD0;
constexpr Address QuestLog = 0x98EEB0, Score = 0x98784C, CampaignScore = 0x985EB4, Options = 0x98DACC;
constexpr Address Overview = 0x98A864, ForHire = 0x98A774; // in it, by each town
constexpr Address Castle = 0x97ED08, SaveGame = 0x9876AC, LoadGame = 0x986E54;
constexpr Address Scrollbar = 0x993604, ScrollMenu = 0x993460, Popup = 0x98EC1C;
constexpr Address Text = 0x995A2C, ScrollingText = 0x995AAC, Edit = 0x9959AC;
}
}
