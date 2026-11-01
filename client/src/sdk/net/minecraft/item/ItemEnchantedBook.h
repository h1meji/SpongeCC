#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/item/Item.h"

class ItemEnchantedBook : public Item
{
public:
  ItemEnchantedBook() : Item() {}
  ItemEnchantedBook(jobject instance) : Item(instance) {}
};