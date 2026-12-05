/* THE ASHEN KNIGHT — inventory (host + PS2 shared logic). */
#include <string.h>
#include "game.h"

InvSlot inventory[INV_MAX];
int inv_count = 0;
int player_gold = 0;

void inv_clear(void)
{
  memset(inventory, 0, sizeof(inventory));
  inv_count = 0;
  player_gold = 0;
}

static int find_slot(int item_id)
{
  int i;
  for (i = 0; i < inv_count; i++)
    if (inventory[i].id == item_id) return i;
  return -1;
}

int inv_add(int item_id, int count)
{
  int idx;
  if (item_id == ITEM_NONE || count <= 0) return 0;
  idx = find_slot(item_id);
  if (idx >= 0) {
    inventory[idx].count += count;
    return 1;
  }
  if (inv_count >= INV_MAX) return 0;
  inventory[inv_count].id = item_id;
  inventory[inv_count].count = count;
  inv_count++;
  return 1;
}

int inv_remove(int item_id, int count)
{
  int idx = find_slot(item_id);
  if (idx < 0 || count <= 0) return 0;
  if (inventory[idx].count < count) return 0;
  inventory[idx].count -= count;
  if (inventory[idx].count <= 0) {
    if (idx < inv_count - 1)
      memmove(&inventory[idx], &inventory[idx + 1],
              (size_t)(inv_count - idx - 1) * sizeof(inventory[0]));
    inventory[inv_count - 1].id = ITEM_NONE;
    inventory[inv_count - 1].count = 0;
    inv_count--;
  }
  return 1;
}

int inv_count_item(int item_id)
{
  int idx = find_slot(item_id);
  if (idx < 0) return 0;
  return inventory[idx].count;
}
