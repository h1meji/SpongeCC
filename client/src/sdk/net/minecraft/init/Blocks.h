#pragma once

#include <string>
#include <vector>

#include <jni/jni.h>

#include "java/java.h"

#include "sdk/net/minecraft/block/Block.h"
#include "sdk/net/minecraft/block/BlockBeacon.h"
#include "sdk/net/minecraft/block/BlockBush.h"
#include "sdk/net/minecraft/block/BlockCactus.h"
#include "sdk/net/minecraft/block/BlockCauldron.h"
#include "sdk/net/minecraft/block/BlockChest.h"
#include "sdk/net/minecraft/block/BlockDaylightDetector.h"
#include "sdk/net/minecraft/block/BlockDeadBush.h"
#include "sdk/net/minecraft/block/BlockDoublePlant.h"
#include "sdk/net/minecraft/block/BlockDynamicLiquid.h"
#include "sdk/net/minecraft/block/BlockFire.h"
#include "sdk/net/minecraft/block/BlockFlower.h"
#include "sdk/net/minecraft/block/BlockGrass.h"
#include "sdk/net/minecraft/block/BlockHopper.h"
#include "sdk/net/minecraft/block/BlockLeaves.h"
#include "sdk/net/minecraft/block/BlockMycelium.h"
#include "sdk/net/minecraft/block/BlockPistonBase.h"
#include "sdk/net/minecraft/block/BlockPistonExtension.h"
#include "sdk/net/minecraft/block/BlockPistonMoving.h"
#include "sdk/net/minecraft/block/BlockPortal.h"
#include "sdk/net/minecraft/block/BlockRedstoneComparator.h"
#include "sdk/net/minecraft/block/BlockRedstoneRepeater.h"
#include "sdk/net/minecraft/block/BlockRedstoneWire.h"
#include "sdk/net/minecraft/block/BlockReed.h"
#include "sdk/net/minecraft/block/BlockSand.h"
#include "sdk/net/minecraft/block/BlockSkull.h"
#include "sdk/net/minecraft/block/BlockSlab.h"
#include "sdk/net/minecraft/block/BlockStainedGlass.h"
#include "sdk/net/minecraft/block/BlockStainedGlassPane.h"
#include "sdk/net/minecraft/block/BlockStaticLiquid.h"
#include "sdk/net/minecraft/block/BlockTallGrass.h"
#include "sdk/net/minecraft/block/BlockTripWireHook.h"

class Blocks
{
public:
  Blocks()
  {
    // Initialize all blocks through Blocks.getRegisteredBlock(String)
    allBlocks.clear();
    allBlocks.reserve(198);

    air = GetBlock<Block>("air");
    stone = GetBlock<Block>("stone");
    grass = GetBlock<BlockGrass>("grass");
    dirt = GetBlock<Block>("dirt");
    cobblestone = GetBlock<Block>("cobblestone");
    planks = GetBlock<Block>("planks");
    sapling = GetBlock<Block>("sapling");
    bedrock = GetBlock<Block>("bedrock");
    flowing_water = GetBlock<BlockDynamicLiquid>("flowing_water");
    water = GetBlock<BlockStaticLiquid>("water");
    flowing_lava = GetBlock<BlockDynamicLiquid>("flowing_lava");
    lava = GetBlock<BlockStaticLiquid>("lava");
    sand = GetBlock<BlockSand>("sand");
    gravel = GetBlock<Block>("gravel");
    gold_ore = GetBlock<Block>("gold_ore");
    iron_ore = GetBlock<Block>("iron_ore");
    coal_ore = GetBlock<Block>("coal_ore");
    log = GetBlock<Block>("log");
    log2 = GetBlock<Block>("log2");
    leaves = GetBlock<BlockLeaves>("leaves");
    leaves2 = GetBlock<BlockLeaves>("leaves2");
    sponge = GetBlock<Block>("sponge");
    glass = GetBlock<Block>("glass");
    lapis_ore = GetBlock<Block>("lapis_ore");
    lapis_block = GetBlock<Block>("lapis_block");
    dispenser = GetBlock<Block>("dispenser");
    sandstone = GetBlock<Block>("sandstone");
    noteblock = GetBlock<Block>("noteblock");
    bed = GetBlock<Block>("bed");
    golden_rail = GetBlock<Block>("golden_rail");
    detector_rail = GetBlock<Block>("detector_rail");
    sticky_piston = GetBlock<BlockPistonBase>("sticky_piston");
    web = GetBlock<Block>("web");
    tallgrass = GetBlock<BlockTallGrass>("tallgrass");
    deadbush = GetBlock<BlockDeadBush>("deadbush");
    piston = GetBlock<BlockPistonBase>("piston");
    piston_head = GetBlock<BlockPistonExtension>("piston_head");
    wool = GetBlock<Block>("wool");
    piston_extension = GetBlock<BlockPistonMoving>("piston_extension");
    yellow_flower = GetBlock<BlockFlower>("yellow_flower");
    red_flower = GetBlock<BlockFlower>("red_flower");
    brown_mushroom = GetBlock<BlockBush>("brown_mushroom");
    red_mushroom = GetBlock<BlockBush>("red_mushroom");
    gold_block = GetBlock<Block>("gold_block");
    iron_block = GetBlock<Block>("iron_block");
    double_stone_slab = GetBlock<BlockSlab>("double_stone_slab");
    stone_slab = GetBlock<BlockSlab>("stone_slab");
    brick_block = GetBlock<Block>("brick_block");
    tnt = GetBlock<Block>("tnt");
    bookshelf = GetBlock<Block>("bookshelf");
    mossy_cobblestone = GetBlock<Block>("mossy_cobblestone");
    obsidian = GetBlock<Block>("obsidian");
    torch = GetBlock<Block>("torch");
    fire = GetBlock<BlockFire>("fire");
    mob_spawner = GetBlock<Block>("mob_spawner");
    oak_stairs = GetBlock<Block>("oak_stairs");
    chest = GetBlock<BlockChest>("chest");
    redstone_wire = GetBlock<BlockRedstoneWire>("redstone_wire");
    diamond_ore = GetBlock<Block>("diamond_ore");
    diamond_block = GetBlock<Block>("diamond_block");
    crafting_table = GetBlock<Block>("crafting_table");
    wheat = GetBlock<Block>("wheat");
    farmland = GetBlock<Block>("farmland");
    furnace = GetBlock<Block>("furnace");
    lit_furnace = GetBlock<Block>("lit_furnace");
    standing_sign = GetBlock<Block>("standing_sign");
    oak_door = GetBlock<Block>("wooden_door");
    spruce_door = GetBlock<Block>("spruce_door");
    birch_door = GetBlock<Block>("birch_door");
    jungle_door = GetBlock<Block>("jungle_door");
    acacia_door = GetBlock<Block>("acacia_door");
    dark_oak_door = GetBlock<Block>("dark_oak_door");
    ladder = GetBlock<Block>("ladder");
    rail = GetBlock<Block>("rail");
    stone_stairs = GetBlock<Block>("stone_stairs");
    wall_sign = GetBlock<Block>("wall_sign");
    lever = GetBlock<Block>("lever");
    stone_pressure_plate = GetBlock<Block>("stone_pressure_plate");
    iron_door = GetBlock<Block>("iron_door");
    wooden_pressure_plate = GetBlock<Block>("wooden_pressure_plate");
    redstone_ore = GetBlock<Block>("redstone_ore");
    lit_redstone_ore = GetBlock<Block>("lit_redstone_ore");
    unlit_redstone_torch = GetBlock<Block>("unlit_redstone_torch");
    redstone_torch = GetBlock<Block>("redstone_torch");
    stone_button = GetBlock<Block>("stone_button");
    snow_layer = GetBlock<Block>("snow_layer");
    ice = GetBlock<Block>("ice");
    snow = GetBlock<Block>("snow");
    cactus = GetBlock<BlockCactus>("cactus");
    clay = GetBlock<Block>("clay");
    reeds = GetBlock<BlockReed>("reeds");
    jukebox = GetBlock<Block>("jukebox");
    oak_fence = GetBlock<Block>("fence");
    spruce_fence = GetBlock<Block>("spruce_fence");
    birch_fence = GetBlock<Block>("birch_fence");
    jungle_fence = GetBlock<Block>("jungle_fence");
    dark_oak_fence = GetBlock<Block>("dark_oak_fence");
    acacia_fence = GetBlock<Block>("acacia_fence");
    pumpkin = GetBlock<Block>("pumpkin");
    netherrack = GetBlock<Block>("netherrack");
    soul_sand = GetBlock<Block>("soul_sand");
    glowstone = GetBlock<Block>("glowstone");
    portal = GetBlock<BlockPortal>("portal");
    lit_pumpkin = GetBlock<Block>("lit_pumpkin");
    cake = GetBlock<Block>("cake");
    unpowered_repeater = GetBlock<BlockRedstoneRepeater>("unpowered_repeater");
    powered_repeater = GetBlock<BlockRedstoneRepeater>("powered_repeater");
    trapdoor = GetBlock<Block>("trapdoor");
    monster_egg = GetBlock<Block>("monster_egg");
    stonebrick = GetBlock<Block>("stonebrick");
    brown_mushroom_block = GetBlock<Block>("brown_mushroom_block");
    red_mushroom_block = GetBlock<Block>("red_mushroom_block");
    iron_bars = GetBlock<Block>("iron_bars");
    glass_pane = GetBlock<Block>("glass_pane");
    melon_block = GetBlock<Block>("melon_block");
    pumpkin_stem = GetBlock<Block>("pumpkin_stem");
    melon_stem = GetBlock<Block>("melon_stem");
    vine = GetBlock<Block>("vine");
    oak_fence_gate = GetBlock<Block>("fence_gate");
    spruce_fence_gate = GetBlock<Block>("spruce_fence_gate");
    birch_fence_gate = GetBlock<Block>("birch_fence_gate");
    jungle_fence_gate = GetBlock<Block>("jungle_fence_gate");
    dark_oak_fence_gate = GetBlock<Block>("dark_oak_fence_gate");
    acacia_fence_gate = GetBlock<Block>("acacia_fence_gate");
    brick_stairs = GetBlock<Block>("brick_stairs");
    stone_brick_stairs = GetBlock<Block>("stone_brick_stairs");
    mycelium = GetBlock<BlockMycelium>("mycelium");
    waterlily = GetBlock<Block>("waterlily");
    nether_brick = GetBlock<Block>("nether_brick");
    nether_brick_fence = GetBlock<Block>("nether_brick_fence");
    nether_brick_stairs = GetBlock<Block>("nether_brick_stairs");
    nether_wart = GetBlock<Block>("nether_wart");
    enchanting_table = GetBlock<Block>("enchanting_table");
    brewing_stand = GetBlock<Block>("brewing_stand");
    cauldron = GetBlock<BlockCauldron>("cauldron");
    end_portal = GetBlock<Block>("end_portal");
    end_portal_frame = GetBlock<Block>("end_portal_frame");
    end_stone = GetBlock<Block>("end_stone");
    dragon_egg = GetBlock<Block>("dragon_egg");
    redstone_lamp = GetBlock<Block>("redstone_lamp");
    lit_redstone_lamp = GetBlock<Block>("lit_redstone_lamp");
    double_wooden_slab = GetBlock<BlockSlab>("double_wooden_slab");
    wooden_slab = GetBlock<BlockSlab>("wooden_slab");
    cocoa = GetBlock<Block>("cocoa");
    sandstone_stairs = GetBlock<Block>("sandstone_stairs");
    emerald_ore = GetBlock<Block>("emerald_ore");
    ender_chest = GetBlock<Block>("ender_chest");
    tripwire_hook = GetBlock<BlockTripWireHook>("tripwire_hook");
    tripwire = GetBlock<Block>("tripwire");
    emerald_block = GetBlock<Block>("emerald_block");
    spruce_stairs = GetBlock<Block>("spruce_stairs");
    birch_stairs = GetBlock<Block>("birch_stairs");
    jungle_stairs = GetBlock<Block>("jungle_stairs");
    command_block = GetBlock<Block>("command_block");
    beacon = GetBlock<BlockBeacon>("beacon");
    cobblestone_wall = GetBlock<Block>("cobblestone_wall");
    flower_pot = GetBlock<Block>("flower_pot");
    carrots = GetBlock<Block>("carrots");
    potatoes = GetBlock<Block>("potatoes");
    wooden_button = GetBlock<Block>("wooden_button");
    skull = GetBlock<BlockSkull>("skull");
    anvil = GetBlock<Block>("anvil");
    trapped_chest = GetBlock<Block>("trapped_chest");
    light_weighted_pressure_plate = GetBlock<Block>("light_weighted_pressure_plate");
    heavy_weighted_pressure_plate = GetBlock<Block>("heavy_weighted_pressure_plate");
    unpowered_comparator = GetBlock<BlockRedstoneComparator>("unpowered_comparator");
    powered_comparator = GetBlock<BlockRedstoneComparator>("powered_comparator");
    daylight_detector = GetBlock<BlockDaylightDetector>("daylight_detector");
    daylight_detector_inverted = GetBlock<BlockDaylightDetector>("daylight_detector_inverted");
    redstone_block = GetBlock<Block>("redstone_block");
    quartz_ore = GetBlock<Block>("quartz_ore");
    hopper = GetBlock<BlockHopper>("hopper");
    quartz_block = GetBlock<Block>("quartz_block");
    quartz_stairs = GetBlock<Block>("quartz_stairs");
    activator_rail = GetBlock<Block>("activator_rail");
    dropper = GetBlock<Block>("dropper");
    stained_hardened_clay = GetBlock<Block>("stained_hardened_clay");
    barrier = GetBlock<Block>("barrier");
    iron_trapdoor = GetBlock<Block>("iron_trapdoor");
    hay_block = GetBlock<Block>("hay_block");
    carpet = GetBlock<Block>("carpet");
    hardened_clay = GetBlock<Block>("hardened_clay");
    coal_block = GetBlock<Block>("coal_block");
    packed_ice = GetBlock<Block>("packed_ice");
    acacia_stairs = GetBlock<Block>("acacia_stairs");
    dark_oak_stairs = GetBlock<Block>("dark_oak_stairs");
    slime_block = GetBlock<Block>("slime");
    double_plant = GetBlock<BlockDoublePlant>("double_plant");
    stained_glass = GetBlock<BlockStainedGlass>("stained_glass");
    stained_glass_pane = GetBlock<BlockStainedGlassPane>("stained_glass_pane");
    prismarine = GetBlock<Block>("prismarine");
    sea_lantern = GetBlock<Block>("sea_lantern");
    standing_banner = GetBlock<Block>("standing_banner");
    wall_banner = GetBlock<Block>("wall_banner");
    red_sandstone = GetBlock<Block>("red_sandstone");
    red_sandstone_stairs = GetBlock<Block>("red_sandstone_stairs");
    double_stone_slab2 = GetBlock<BlockSlab>("double_stone_slab2");
    stone_slab2 = GetBlock<BlockSlab>("stone_slab2");
  }

  ~Blocks()
  {
  }

  // Blocks
  inline static Block air;
  inline static Block stone;
  inline static BlockGrass grass;
  inline static Block dirt;
  inline static Block cobblestone;
  inline static Block planks;
  inline static Block sapling;
  inline static Block bedrock;
  inline static BlockDynamicLiquid flowing_water;
  inline static BlockStaticLiquid water;
  inline static BlockDynamicLiquid flowing_lava;
  inline static BlockStaticLiquid lava;
  inline static BlockSand sand;
  inline static Block gravel;
  inline static Block gold_ore;
  inline static Block iron_ore;
  inline static Block coal_ore;
  inline static Block log;
  inline static Block log2;
  inline static BlockLeaves leaves;
  inline static BlockLeaves leaves2;
  inline static Block sponge;
  inline static Block glass;
  inline static Block lapis_ore;
  inline static Block lapis_block;
  inline static Block dispenser;
  inline static Block sandstone;
  inline static Block noteblock;
  inline static Block bed;
  inline static Block golden_rail;
  inline static Block detector_rail;
  inline static BlockPistonBase sticky_piston;
  inline static Block web;
  inline static BlockTallGrass tallgrass;
  inline static BlockDeadBush deadbush;
  inline static BlockPistonBase piston;
  inline static BlockPistonExtension piston_head;
  inline static Block wool;
  inline static BlockPistonMoving piston_extension;
  inline static BlockFlower yellow_flower;
  inline static BlockFlower red_flower;
  inline static BlockBush brown_mushroom;
  inline static BlockBush red_mushroom;
  inline static Block gold_block;
  inline static Block iron_block;
  inline static BlockSlab double_stone_slab;
  inline static BlockSlab stone_slab;
  inline static Block brick_block;
  inline static Block tnt;
  inline static Block bookshelf;
  inline static Block mossy_cobblestone;
  inline static Block obsidian;
  inline static Block torch;
  inline static BlockFire fire;
  inline static Block mob_spawner;
  inline static Block oak_stairs;
  inline static BlockChest chest;
  inline static BlockRedstoneWire redstone_wire;
  inline static Block diamond_ore;
  inline static Block diamond_block;
  inline static Block crafting_table;
  inline static Block wheat;
  inline static Block farmland;
  inline static Block furnace;
  inline static Block lit_furnace;
  inline static Block standing_sign;
  inline static Block oak_door;
  inline static Block spruce_door;
  inline static Block birch_door;
  inline static Block jungle_door;
  inline static Block acacia_door;
  inline static Block dark_oak_door;
  inline static Block ladder;
  inline static Block rail;
  inline static Block stone_stairs;
  inline static Block wall_sign;
  inline static Block lever;
  inline static Block stone_pressure_plate;
  inline static Block iron_door;
  inline static Block wooden_pressure_plate;
  inline static Block redstone_ore;
  inline static Block lit_redstone_ore;
  inline static Block unlit_redstone_torch;
  inline static Block redstone_torch;
  inline static Block stone_button;
  inline static Block snow_layer;
  inline static Block ice;
  inline static Block snow;
  inline static BlockCactus cactus;
  inline static Block clay;
  inline static BlockReed reeds;
  inline static Block jukebox;
  inline static Block oak_fence;
  inline static Block spruce_fence;
  inline static Block birch_fence;
  inline static Block jungle_fence;
  inline static Block dark_oak_fence;
  inline static Block acacia_fence;
  inline static Block pumpkin;
  inline static Block netherrack;
  inline static Block soul_sand;
  inline static Block glowstone;
  inline static BlockPortal portal;
  inline static Block lit_pumpkin;
  inline static Block cake;
  inline static BlockRedstoneRepeater unpowered_repeater;
  inline static BlockRedstoneRepeater powered_repeater;
  inline static Block trapdoor;
  inline static Block monster_egg;
  inline static Block stonebrick;
  inline static Block brown_mushroom_block;
  inline static Block red_mushroom_block;
  inline static Block iron_bars;
  inline static Block glass_pane;
  inline static Block melon_block;
  inline static Block pumpkin_stem;
  inline static Block melon_stem;
  inline static Block vine;
  inline static Block oak_fence_gate;
  inline static Block spruce_fence_gate;
  inline static Block birch_fence_gate;
  inline static Block jungle_fence_gate;
  inline static Block dark_oak_fence_gate;
  inline static Block acacia_fence_gate;
  inline static Block brick_stairs;
  inline static Block stone_brick_stairs;
  inline static BlockMycelium mycelium;
  inline static Block waterlily;
  inline static Block nether_brick;
  inline static Block nether_brick_fence;
  inline static Block nether_brick_stairs;
  inline static Block nether_wart;
  inline static Block enchanting_table;
  inline static Block brewing_stand;
  inline static BlockCauldron cauldron;
  inline static Block end_portal;
  inline static Block end_portal_frame;
  inline static Block end_stone;
  inline static Block dragon_egg;
  inline static Block redstone_lamp;
  inline static Block lit_redstone_lamp;
  inline static BlockSlab double_wooden_slab;
  inline static BlockSlab wooden_slab;
  inline static Block cocoa;
  inline static Block sandstone_stairs;
  inline static Block emerald_ore;
  inline static Block ender_chest;
  inline static BlockTripWireHook tripwire_hook;
  inline static Block tripwire;
  inline static Block emerald_block;
  inline static Block spruce_stairs;
  inline static Block birch_stairs;
  inline static Block jungle_stairs;
  inline static Block command_block;
  inline static BlockBeacon beacon;
  inline static Block cobblestone_wall;
  inline static Block flower_pot;
  inline static Block carrots;
  inline static Block potatoes;
  inline static Block wooden_button;
  inline static BlockSkull skull;
  inline static Block anvil;
  inline static Block trapped_chest;
  inline static Block light_weighted_pressure_plate;
  inline static Block heavy_weighted_pressure_plate;
  inline static BlockRedstoneComparator unpowered_comparator;
  inline static BlockRedstoneComparator powered_comparator;
  inline static BlockDaylightDetector daylight_detector;
  inline static BlockDaylightDetector daylight_detector_inverted;
  inline static Block redstone_block;
  inline static Block quartz_ore;
  inline static BlockHopper hopper;
  inline static Block quartz_block;
  inline static Block quartz_stairs;
  inline static Block activator_rail;
  inline static Block dropper;
  inline static Block stained_hardened_clay;
  inline static Block barrier;
  inline static Block iron_trapdoor;
  inline static Block hay_block;
  inline static Block carpet;
  inline static Block hardened_clay;
  inline static Block coal_block;
  inline static Block packed_ice;
  inline static Block acacia_stairs;
  inline static Block dark_oak_stairs;
  inline static Block slime_block;
  inline static BlockDoublePlant double_plant;
  inline static BlockStainedGlass stained_glass;
  inline static BlockStainedGlassPane stained_glass_pane;
  inline static Block prismarine;
  inline static Block sea_lantern;
  inline static Block standing_banner;
  inline static Block wall_banner;
  inline static Block red_sandstone;
  inline static Block red_sandstone_stairs;
  inline static BlockSlab double_stone_slab2;
  inline static BlockSlab stone_slab2;

  // Every block in the game, in registration order (filled by the constructor)
  static const std::vector<Block> &GetAllBlocks() { return allBlocks; }

private:
  inline static std::vector<Block> allBlocks;

  template <typename T>
  static T GetBlock(const char *name)
  {
    static CMethodID getRegisteredBlockM = Sponge::Java::mapper->GetMethodID("Blocks", "getRegisteredBlock");

    JNIEnv *env = Sponge::Java::Env();
    jstring jname = env->NewStringUTF(name);
    jobject obj = Sponge::Java::mapper->CallMethod<jobject>(getRegisteredBlockM, nullptr, jname);
    env->DeleteLocalRef(jname);

    if (!obj)
    {
      LOG_ERROR("Failed to get block: %s", name);
      return T();
    }

    // Promote to a global ref so the cached block stays valid outside the current local frame/thread
    T block(env->NewGlobalRef(obj));
    env->DeleteLocalRef(obj);

    allBlocks.push_back(block);
    return block;
  }
};