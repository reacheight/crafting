#include "object.h"
#include "memory.h"
#include "table.h"
#include "value.h"
#include "vm.h"
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define ALLOCATE_OBJ(type, objType) (type*)allocateObject(sizeof(type), objType)

static ObjType getObjType(Value value) {
  return asObj(value)->type;
}

static bool isObjType(Value value, ObjType type) {
  return isObj(value) && getObjType(value) == type;
}

bool isString(Value value) {
  return isObjType(value, OBJ_STRING);
}

ObjString* asString(Value value) {
  return (ObjString*)asObj(value);
}

static const char* asCString(Value value) {
  return asString(value)->chars;
}

static Obj* allocateObject(size_t size, ObjType objType) {
  Obj* obj = reallocate(nullptr, 0, size);
  obj->type = objType;

  obj->next = vm.objects;
  vm.objects = obj;

  return obj;
}

static ObjString* allocateString(const char* chars, size_t length, uint32_t hash) {
  ObjString* string = ALLOCATE_OBJ(ObjString, OBJ_STRING);
  string->chars = chars;
  string->length = length;
  string->hash = hash;

  tableSet(&vm.strings, string, NIL_VAL);

  return string;
}

static uint32_t hashString(const char* key, size_t length) {
  uint32_t hash = 2166136261u;
  for (int i = 0; i < length; i++) {
    hash ^= (uint8_t)key[i];
    hash *= 16777619;
  }
  return hash;
}

ObjString* copyString(const char* chars, size_t length) {
  auto hash = hashString(chars, length);
  auto interned = tableFindString(&vm.strings, chars, length, hash);
  if (interned != nullptr)
    return interned;

  auto heapChars = ALLOCATE(char, length + 1);
  memcpy(heapChars, chars, length);
  heapChars[length] = '\0';

  return allocateString(heapChars, length, hash);
}

ObjString* takeString(const char* chars, size_t length) {
  auto hash = hashString(chars, length);
  auto interned = tableFindString(&vm.strings, chars, length, hash);
  if (interned != nullptr) {
    FREE_ARRAY(char, chars, length + 1);
    return interned;
  }

  return allocateString(chars, length, hash);
}

void printObject(Value value) {
  switch (getObjType(value)) {
    case OBJ_STRING:
      printf("%s", asCString(value));
      break;
  }
}
