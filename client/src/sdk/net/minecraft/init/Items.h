#pragma once

#include <string>
#include <vector>

#include <jni/jni.h>

#include "java/java.h"

#include "sdk/net/minecraft/item/Item.h"
#include "sdk/net/minecraft/item/ItemArmor.h"
#include "sdk/net/minecraft/item/ItemArmorStand.h"
#include "sdk/net/minecraft/item/ItemBow.h"
#include "sdk/net/minecraft/item/ItemEmptyMap.h"
#include "sdk/net/minecraft/item/ItemEnchantedBook.h"
#include "sdk/net/minecraft/item/ItemFishingRod.h"
#include "sdk/net/minecraft/item/ItemMap.h"
#include "sdk/net/minecraft/item/ItemPotion.h"
#include "sdk/net/minecraft/item/ItemShears.h"

class Items
{
public:
  Items()
  {
    // Initialize all items through Items.getRegisteredItem(String)
    allItems.clear();
    allItems.reserve(187);

    iron_shovel = GetItem<Item>("iron_shovel");
    iron_pickaxe = GetItem<Item>("iron_pickaxe");
    iron_axe = GetItem<Item>("iron_axe");
    flint_and_steel = GetItem<Item>("flint_and_steel");
    apple = GetItem<Item>("apple");
    bow = GetItem<ItemBow>("bow");
    arrow = GetItem<Item>("arrow");
    coal = GetItem<Item>("coal");
    diamond = GetItem<Item>("diamond");
    iron_ingot = GetItem<Item>("iron_ingot");
    gold_ingot = GetItem<Item>("gold_ingot");
    iron_sword = GetItem<Item>("iron_sword");
    wooden_sword = GetItem<Item>("wooden_sword");
    wooden_shovel = GetItem<Item>("wooden_shovel");
    wooden_pickaxe = GetItem<Item>("wooden_pickaxe");
    wooden_axe = GetItem<Item>("wooden_axe");
    stone_sword = GetItem<Item>("stone_sword");
    stone_shovel = GetItem<Item>("stone_shovel");
    stone_pickaxe = GetItem<Item>("stone_pickaxe");
    stone_axe = GetItem<Item>("stone_axe");
    diamond_sword = GetItem<Item>("diamond_sword");
    diamond_shovel = GetItem<Item>("diamond_shovel");
    diamond_pickaxe = GetItem<Item>("diamond_pickaxe");
    diamond_axe = GetItem<Item>("diamond_axe");
    stick = GetItem<Item>("stick");
    bowl = GetItem<Item>("bowl");
    mushroom_stew = GetItem<Item>("mushroom_stew");
    golden_sword = GetItem<Item>("golden_sword");
    golden_shovel = GetItem<Item>("golden_shovel");
    golden_pickaxe = GetItem<Item>("golden_pickaxe");
    golden_axe = GetItem<Item>("golden_axe");
    string = GetItem<Item>("string");
    feather = GetItem<Item>("feather");
    gunpowder = GetItem<Item>("gunpowder");
    wooden_hoe = GetItem<Item>("wooden_hoe");
    stone_hoe = GetItem<Item>("stone_hoe");
    iron_hoe = GetItem<Item>("iron_hoe");
    diamond_hoe = GetItem<Item>("diamond_hoe");
    golden_hoe = GetItem<Item>("golden_hoe");
    wheat_seeds = GetItem<Item>("wheat_seeds");
    wheat = GetItem<Item>("wheat");
    bread = GetItem<Item>("bread");
    leather_helmet = GetItem<ItemArmor>("leather_helmet");
    leather_chestplate = GetItem<ItemArmor>("leather_chestplate");
    leather_leggings = GetItem<ItemArmor>("leather_leggings");
    leather_boots = GetItem<ItemArmor>("leather_boots");
    chainmail_helmet = GetItem<ItemArmor>("chainmail_helmet");
    chainmail_chestplate = GetItem<ItemArmor>("chainmail_chestplate");
    chainmail_leggings = GetItem<ItemArmor>("chainmail_leggings");
    chainmail_boots = GetItem<ItemArmor>("chainmail_boots");
    iron_helmet = GetItem<ItemArmor>("iron_helmet");
    iron_chestplate = GetItem<ItemArmor>("iron_chestplate");
    iron_leggings = GetItem<ItemArmor>("iron_leggings");
    iron_boots = GetItem<ItemArmor>("iron_boots");
    diamond_helmet = GetItem<ItemArmor>("diamond_helmet");
    diamond_chestplate = GetItem<ItemArmor>("diamond_chestplate");
    diamond_leggings = GetItem<ItemArmor>("diamond_leggings");
    diamond_boots = GetItem<ItemArmor>("diamond_boots");
    golden_helmet = GetItem<ItemArmor>("golden_helmet");
    golden_chestplate = GetItem<ItemArmor>("golden_chestplate");
    golden_leggings = GetItem<ItemArmor>("golden_leggings");
    golden_boots = GetItem<ItemArmor>("golden_boots");
    flint = GetItem<Item>("flint");
    porkchop = GetItem<Item>("porkchop");
    cooked_porkchop = GetItem<Item>("cooked_porkchop");
    painting = GetItem<Item>("painting");
    golden_apple = GetItem<Item>("golden_apple");
    sign = GetItem<Item>("sign");
    oak_door = GetItem<Item>("oak_door");
    spruce_door = GetItem<Item>("spruce_door");
    birch_door = GetItem<Item>("birch_door");
    jungle_door = GetItem<Item>("jungle_door");
    acacia_door = GetItem<Item>("acacia_door");
    dark_oak_door = GetItem<Item>("dark_oak_door");
    bucket = GetItem<Item>("bucket");
    water_bucket = GetItem<Item>("water_bucket");
    lava_bucket = GetItem<Item>("lava_bucket");
    minecart = GetItem<Item>("minecart");
    saddle = GetItem<Item>("saddle");
    iron_door = GetItem<Item>("iron_door");
    redstone = GetItem<Item>("redstone");
    snowball = GetItem<Item>("snowball");
    boat = GetItem<Item>("boat");
    leather = GetItem<Item>("leather");
    milk_bucket = GetItem<Item>("milk_bucket");
    brick = GetItem<Item>("brick");
    clay_ball = GetItem<Item>("clay_ball");
    reeds = GetItem<Item>("reeds");
    paper = GetItem<Item>("paper");
    book = GetItem<Item>("book");
    slime_ball = GetItem<Item>("slime_ball");
    chest_minecart = GetItem<Item>("chest_minecart");
    furnace_minecart = GetItem<Item>("furnace_minecart");
    egg = GetItem<Item>("egg");
    compass = GetItem<Item>("compass");
    fishing_rod = GetItem<ItemFishingRod>("fishing_rod");
    clock = GetItem<Item>("clock");
    glowstone_dust = GetItem<Item>("glowstone_dust");
    fish = GetItem<Item>("fish");
    cooked_fish = GetItem<Item>("cooked_fish");
    dye = GetItem<Item>("dye");
    bone = GetItem<Item>("bone");
    sugar = GetItem<Item>("sugar");
    cake = GetItem<Item>("cake");
    bed = GetItem<Item>("bed");
    repeater = GetItem<Item>("repeater");
    cookie = GetItem<Item>("cookie");
    filled_map = GetItem<ItemMap>("filled_map");
    shears = GetItem<ItemShears>("shears");
    melon = GetItem<Item>("melon");
    pumpkin_seeds = GetItem<Item>("pumpkin_seeds");
    melon_seeds = GetItem<Item>("melon_seeds");
    beef = GetItem<Item>("beef");
    cooked_beef = GetItem<Item>("cooked_beef");
    chicken = GetItem<Item>("chicken");
    cooked_chicken = GetItem<Item>("cooked_chicken");
    mutton = GetItem<Item>("mutton");
    cooked_mutton = GetItem<Item>("cooked_mutton");
    rabbit = GetItem<Item>("rabbit");
    cooked_rabbit = GetItem<Item>("cooked_rabbit");
    rabbit_stew = GetItem<Item>("rabbit_stew");
    rabbit_foot = GetItem<Item>("rabbit_foot");
    rabbit_hide = GetItem<Item>("rabbit_hide");
    rotten_flesh = GetItem<Item>("rotten_flesh");
    ender_pearl = GetItem<Item>("ender_pearl");
    blaze_rod = GetItem<Item>("blaze_rod");
    ghast_tear = GetItem<Item>("ghast_tear");
    gold_nugget = GetItem<Item>("gold_nugget");
    nether_wart = GetItem<Item>("nether_wart");
    potionitem = GetItem<ItemPotion>("potionitem");
    glass_bottle = GetItem<Item>("glass_bottle");
    spider_eye = GetItem<Item>("spider_eye");
    fermented_spider_eye = GetItem<Item>("fermented_spider_eye");
    blaze_powder = GetItem<Item>("blaze_powder");
    magma_cream = GetItem<Item>("magma_cream");
    brewing_stand = GetItem<Item>("brewing_stand");
    cauldron = GetItem<Item>("cauldron");
    ender_eye = GetItem<Item>("ender_eye");
    speckled_melon = GetItem<Item>("speckled_melon");
    spawn_egg = GetItem<Item>("spawn_egg");
    experience_bottle = GetItem<Item>("experience_bottle");
    fire_charge = GetItem<Item>("fire_charge");
    writable_book = GetItem<Item>("writable_book");
    written_book = GetItem<Item>("written_book");
    emerald = GetItem<Item>("emerald");
    item_frame = GetItem<Item>("item_frame");
    flower_pot = GetItem<Item>("flower_pot");
    carrot = GetItem<Item>("carrot");
    potato = GetItem<Item>("potato");
    baked_potato = GetItem<Item>("baked_potato");
    poisonous_potato = GetItem<Item>("poisonous_potato");
    map = GetItem<ItemEmptyMap>("map");
    golden_carrot = GetItem<Item>("golden_carrot");
    skull = GetItem<Item>("skull");
    carrot_on_a_stick = GetItem<Item>("carrot_on_a_stick");
    nether_star = GetItem<Item>("nether_star");
    pumpkin_pie = GetItem<Item>("pumpkin_pie");
    fireworks = GetItem<Item>("fireworks");
    firework_charge = GetItem<Item>("firework_charge");
    enchanted_book = GetItem<ItemEnchantedBook>("enchanted_book");
    comparator = GetItem<Item>("comparator");
    netherbrick = GetItem<Item>("netherbrick");
    quartz = GetItem<Item>("quartz");
    tnt_minecart = GetItem<Item>("tnt_minecart");
    hopper_minecart = GetItem<Item>("hopper_minecart");
    armor_stand = GetItem<ItemArmorStand>("armor_stand");
    iron_horse_armor = GetItem<Item>("iron_horse_armor");
    golden_horse_armor = GetItem<Item>("golden_horse_armor");
    diamond_horse_armor = GetItem<Item>("diamond_horse_armor");
    lead = GetItem<Item>("lead");
    name_tag = GetItem<Item>("name_tag");
    command_block_minecart = GetItem<Item>("command_block_minecart");
    record_13 = GetItem<Item>("record_13");
    record_cat = GetItem<Item>("record_cat");
    record_blocks = GetItem<Item>("record_blocks");
    record_chirp = GetItem<Item>("record_chirp");
    record_far = GetItem<Item>("record_far");
    record_mall = GetItem<Item>("record_mall");
    record_mellohi = GetItem<Item>("record_mellohi");
    record_stal = GetItem<Item>("record_stal");
    record_strad = GetItem<Item>("record_strad");
    record_ward = GetItem<Item>("record_ward");
    record_11 = GetItem<Item>("record_11");
    record_wait = GetItem<Item>("record_wait");
    prismarine_shard = GetItem<Item>("prismarine_shard");
    prismarine_crystals = GetItem<Item>("prismarine_crystals");
    banner = GetItem<Item>("banner");
  }

  ~Items()
  {
  }

  // Items
  inline static Item iron_shovel;
  inline static Item iron_pickaxe;
  inline static Item iron_axe;
  inline static Item flint_and_steel;
  inline static Item apple;
  inline static ItemBow bow;
  inline static Item arrow;
  inline static Item coal;
  inline static Item diamond;
  inline static Item iron_ingot;
  inline static Item gold_ingot;
  inline static Item iron_sword;
  inline static Item wooden_sword;
  inline static Item wooden_shovel;
  inline static Item wooden_pickaxe;
  inline static Item wooden_axe;
  inline static Item stone_sword;
  inline static Item stone_shovel;
  inline static Item stone_pickaxe;
  inline static Item stone_axe;
  inline static Item diamond_sword;
  inline static Item diamond_shovel;
  inline static Item diamond_pickaxe;
  inline static Item diamond_axe;
  inline static Item stick;
  inline static Item bowl;
  inline static Item mushroom_stew;
  inline static Item golden_sword;
  inline static Item golden_shovel;
  inline static Item golden_pickaxe;
  inline static Item golden_axe;
  inline static Item string;
  inline static Item feather;
  inline static Item gunpowder;
  inline static Item wooden_hoe;
  inline static Item stone_hoe;
  inline static Item iron_hoe;
  inline static Item diamond_hoe;
  inline static Item golden_hoe;
  inline static Item wheat_seeds;
  inline static Item wheat;
  inline static Item bread;
  inline static ItemArmor leather_helmet;
  inline static ItemArmor leather_chestplate;
  inline static ItemArmor leather_leggings;
  inline static ItemArmor leather_boots;
  inline static ItemArmor chainmail_helmet;
  inline static ItemArmor chainmail_chestplate;
  inline static ItemArmor chainmail_leggings;
  inline static ItemArmor chainmail_boots;
  inline static ItemArmor iron_helmet;
  inline static ItemArmor iron_chestplate;
  inline static ItemArmor iron_leggings;
  inline static ItemArmor iron_boots;
  inline static ItemArmor diamond_helmet;
  inline static ItemArmor diamond_chestplate;
  inline static ItemArmor diamond_leggings;
  inline static ItemArmor diamond_boots;
  inline static ItemArmor golden_helmet;
  inline static ItemArmor golden_chestplate;
  inline static ItemArmor golden_leggings;
  inline static ItemArmor golden_boots;
  inline static Item flint;
  inline static Item porkchop;
  inline static Item cooked_porkchop;
  inline static Item painting;
  inline static Item golden_apple;
  inline static Item sign;
  inline static Item oak_door;
  inline static Item spruce_door;
  inline static Item birch_door;
  inline static Item jungle_door;
  inline static Item acacia_door;
  inline static Item dark_oak_door;
  inline static Item bucket;
  inline static Item water_bucket;
  inline static Item lava_bucket;
  inline static Item minecart;
  inline static Item saddle;
  inline static Item iron_door;
  inline static Item redstone;
  inline static Item snowball;
  inline static Item boat;
  inline static Item leather;
  inline static Item milk_bucket;
  inline static Item brick;
  inline static Item clay_ball;
  inline static Item reeds;
  inline static Item paper;
  inline static Item book;
  inline static Item slime_ball;
  inline static Item chest_minecart;
  inline static Item furnace_minecart;
  inline static Item egg;
  inline static Item compass;
  inline static ItemFishingRod fishing_rod;
  inline static Item clock;
  inline static Item glowstone_dust;
  inline static Item fish;
  inline static Item cooked_fish;
  inline static Item dye;
  inline static Item bone;
  inline static Item sugar;
  inline static Item cake;
  inline static Item bed;
  inline static Item repeater;
  inline static Item cookie;
  inline static ItemMap filled_map;
  inline static ItemShears shears;
  inline static Item melon;
  inline static Item pumpkin_seeds;
  inline static Item melon_seeds;
  inline static Item beef;
  inline static Item cooked_beef;
  inline static Item chicken;
  inline static Item cooked_chicken;
  inline static Item mutton;
  inline static Item cooked_mutton;
  inline static Item rabbit;
  inline static Item cooked_rabbit;
  inline static Item rabbit_stew;
  inline static Item rabbit_foot;
  inline static Item rabbit_hide;
  inline static Item rotten_flesh;
  inline static Item ender_pearl;
  inline static Item blaze_rod;
  inline static Item ghast_tear;
  inline static Item gold_nugget;
  inline static Item nether_wart;
  inline static ItemPotion potionitem;
  inline static Item glass_bottle;
  inline static Item spider_eye;
  inline static Item fermented_spider_eye;
  inline static Item blaze_powder;
  inline static Item magma_cream;
  inline static Item brewing_stand;
  inline static Item cauldron;
  inline static Item ender_eye;
  inline static Item speckled_melon;
  inline static Item spawn_egg;
  inline static Item experience_bottle;
  inline static Item fire_charge;
  inline static Item writable_book;
  inline static Item written_book;
  inline static Item emerald;
  inline static Item item_frame;
  inline static Item flower_pot;
  inline static Item carrot;
  inline static Item potato;
  inline static Item baked_potato;
  inline static Item poisonous_potato;
  inline static ItemEmptyMap map;
  inline static Item golden_carrot;
  inline static Item skull;
  inline static Item carrot_on_a_stick;
  inline static Item nether_star;
  inline static Item pumpkin_pie;
  inline static Item fireworks;
  inline static Item firework_charge;
  inline static ItemEnchantedBook enchanted_book;
  inline static Item comparator;
  inline static Item netherbrick;
  inline static Item quartz;
  inline static Item tnt_minecart;
  inline static Item hopper_minecart;
  inline static ItemArmorStand armor_stand;
  inline static Item iron_horse_armor;
  inline static Item golden_horse_armor;
  inline static Item diamond_horse_armor;
  inline static Item lead;
  inline static Item name_tag;
  inline static Item command_block_minecart;
  inline static Item record_13;
  inline static Item record_cat;
  inline static Item record_blocks;
  inline static Item record_chirp;
  inline static Item record_far;
  inline static Item record_mall;
  inline static Item record_mellohi;
  inline static Item record_stal;
  inline static Item record_strad;
  inline static Item record_ward;
  inline static Item record_11;
  inline static Item record_wait;
  inline static Item prismarine_shard;
  inline static Item prismarine_crystals;
  inline static Item banner;

  // Every item in the game, in registration order (filled by the constructor)
  static const std::vector<Item> &GetAllItems() { return allItems; }

private:
  inline static std::vector<Item> allItems;

  template <typename T>
  static T GetItem(const char *name)
  {
    static CMethodID getRegisteredItemM = Sponge::Java::mapper->GetMethodID("Items", "getRegisteredItem");

    JNIEnv *env = Sponge::Java::Env();
    jstring jname = env->NewStringUTF(name);
    jobject obj = Sponge::Java::mapper->CallMethod<jobject>(getRegisteredItemM, nullptr, jname);
    env->DeleteLocalRef(jname);

    if (!obj)
    {
      LOG_WARNING("Failed to get item: %s", name);
      return T();
    }

    // Promote to a global ref so the cached item stays valid outside the current local frame/thread
    T item(env->NewGlobalRef(obj));
    env->DeleteLocalRef(obj);

    allItems.push_back(item);
    return item;
  }
};