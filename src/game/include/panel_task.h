/*
 * Payload-less panel tasks that keep a record in slot 0 and, for the world map's HUD
 * panels, an array of sprite groups in slot 1: the altitude panel altitude_panel_node
 * (altitude_panel_create_task), the camera-angle panel camera_angle_panel_node (camera_angle_panel_create_task), the sailing panel
 * sailing_panel_node (sailing_panel_create_task) and the choice grid ship_choice_grid (ship_grid_panel_create_task). Each is
 * created by task_set_task with the host task header (task.h), so where retail keeps
 * slot 0 at +0x24 and slot 1 at +0x28 the host has 8-byte pointers at +0x28 and +0x30,
 * where the units that declare the task (`u8 pad[0x24]; Record *record; Item **items`:
 * sailing_panel_slide_step, altitude_panel_draw, camera_angle_panel_step, camera_angle_panel_display, sailing_panel_step, sailing_panel_draw,
 * ship_grid_panel_create_task) already read them; the raw-offset units read eight bytes at +0x24.
 * A record is private to its panel's units (floats, words and bytes), so it keeps its
 * retail size. The sprite groups are retail data (SpriteGroup, sprite.h; the sky HUD
 * data is curated as words in config/data_layouts.json), and the array holds host
 * pointers to them, allocated at the host size.
 */

#ifndef SKIES_OVERRIDE_PANEL_TASK_H
#define SKIES_OVERRIDE_PANEL_TASK_H

#include "task.h"

/* The task's record (slot 0, retail +0x24). */
#define PANEL_RECORD(task) ((unsigned char *)((SkiesTask *)(task))->slots[0])
/* The task's sprite groups (slot 1, retail +0x28). */
#define PANEL_GROUPS(task) ((void **)((SkiesTask *)(task))->slots[1])

#endif
