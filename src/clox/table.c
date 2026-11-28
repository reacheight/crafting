#include "table.h"
#include "memory.h"
#include "object.h"
#include "value.h"
#include <stddef.h>
#include <string.h>

#define TABLE_MAX_LOAD 0.75

void initTable(Table* table) {
  table->count = 0;
  table->capacity = 0;
  table->entries = nullptr;
}

void freeTable(Table* table) {
  FREE_ARRAY(Entry, table->entries, table->capacity);
  initTable(table);
}

static Entry* findEntry(Entry* entries, size_t capacity, ObjString* key) {
  auto idx = key->hash % capacity;
  Entry* tombstone = nullptr;

  while (true) {
    auto entry = &entries[idx];

    if (entry->key == nullptr) {
      if (isNil(entry->value))
        return tombstone != nullptr ? tombstone : entry;

      if (tombstone == nullptr)
        tombstone = entry;
    } else if (entry->key == key) {
      return entry;
    }

    idx = (idx + 1) % capacity;
  }
}

static void adjustCapacity(Table* table, size_t capacity) {
  auto entries = ALLOCATE(Entry, capacity);
  for (int i = 0; i < capacity; i++) {
    entries[i].key = nullptr;
    entries[i].value = NIL_VAL;
  }

  table->count = 0;
  for (int i = 0; i < table->capacity; i++) {
    auto entry = &table->entries[i];
    if (entry->key == nullptr)
      continue;

    auto dest = findEntry(entries, capacity, entry->key);
    dest->key = entry->key;
    dest->value = entry->value;
    table->count++;
  }

  FREE_ARRAY(Entry, table->entries, table->capacity);
  table->entries = entries;
  table->capacity = capacity;
}

bool tableGet(Table* table, ObjString* key, Value* value) {
  if (table->count == 0)
    return false;

  auto entry = findEntry(table->entries, table->capacity, key);
  if (entry->key == nullptr)
    return false;

  value = &entry->value;
  return true;
}

bool tableSet(Table* table, ObjString* key, Value value) {
  if (table->count + 1 > table->capacity * TABLE_MAX_LOAD) {
    auto capacity = grow_capacity(table->capacity);
    adjustCapacity(table, capacity);
  }

  auto entry = findEntry(table->entries, table->capacity, key);
  auto isNewKey = entry->key == nullptr;

  if (isNewKey && isNil(entry->value))
    table->count++;

  entry->key = key;
  entry->value = value;

  return isNewKey;
}

bool tableDelete(Table* table, ObjString* key) {
  if (table->count == 0)
    return false;

  auto entry = findEntry(table->entries, table->capacity, key);
  if (entry->key == nullptr)
    return false;

  entry->key = nullptr;
  entry->value = fromBool(true);
  return true;
}

void tableAddAll(Table* from, Table* to) {
  for (int i = 0; i < from->capacity; i++) {
    auto entry = &from->entries[i];
    if (entry->key != nullptr)
      tableSet(to, entry->key, entry->value);
  }
}

ObjString* tableFindString(Table* table, const char* chars, size_t length, uint32_t hash) {
  if (table->capacity == 0)
    return nullptr;

  auto idx = hash % table->capacity;

  while (true) {
    auto entry = &table->entries[idx];

    if (entry->key == nullptr) {
      if (isNil(entry->value))
        return nullptr;
    } else if (entry->key->length == length && entry->key->hash == hash &&
               memcmp(entry->key->chars, chars, length) == 0) {
      return entry->key;
    }

    idx = (idx + 1) % table->capacity;
  }
}
