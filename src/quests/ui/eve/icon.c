// Tooltip Event for item icons
// NOTE: Quests have no slots, just direct data linked to ui
void quest_icon_label_event(iter* it) {
    byte dbg_log = 0;
    byte label_text_capacity = 8;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(TextData);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(TextData, text);
        entity data = zox_get_link(world, e, DataLink);
        // zox_get_link(world, e, DataLink);
        if (!data || !zox_has(data, Quest)) {
            if (data && dbg_log) {
                zox_loge("Data not quest [%s]",
                    zox_getn(data));
            }
            continue;
        }
        char result[label_text_capacity];
        if (zox_has(data, SlayQuest) || zox_has(data, CollectQuest)) {
            byte value = zox_getv(data, QuestValue);
            byte target = zox_getv(data, QuestTarget);
            sprintf(result, "%i/%i", value, target);
        } else {
            result[0] = '\0';
        }
        if (!is_zext(text, result)) {
            set_zext(text, result);
            zox_add(e, Refresh);
            if (dbg_log) {
                zox_log("Quest Frame Label [%s] Set to [%s]",
                    zox_getn(e),
                    result);
            }
        }
    }
}

// the tooltip's text: its name and objective, as the tracker shows them, never past the buffer
static void quest_tooltip_text(ecs* world, entity quest, const char* title, char* text, int size) {
    int index = snprintf(text, size, "%s", title);
    if (index > size - 1) {
        index = size - 1;
    }
    if (zox_has(quest, QuestHandedin)) {
        index += snprintf(text + index, size - index, "\n- Quest Handed In");
    } else if (zox_has(quest, QuestDone)) {
        index += snprintf(text + index, size - index, "\n- Hand In Quest");
    }
}

// Tooltip Event for item icons
void quest_icon_tooltip_event(iter* it) {
    byte dbg_log = 0;
    zox_sys_world();
    zox_sys_begin();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        entity data = zox_get_link(world, e, DataLink);
        entity quest = data;
        if (!zox_valid(quest) ||
            !zox_has(quest, Quest))
        {
            if (dbg_log) {
                zox_loge("Dirty Data not Quest [%s]",
                    zox_getn(quest));
            }
            continue;
        }
        entity canvas = zox_get_parent_by_id(
            world,
            e,
            zox_id(Canvas));
        if (!zox_valid(canvas)) {
            continue;
        }
        entity tooltip = zox_get_child_by_id(
            world,
            canvas,
            zox_id(Tooltip));
        if (!tooltip) {
            zox_loge("Tooltip not found in canvas");
            continue;
        }
        const char* quest_name =
            zox_has(quest, ZoxName) ?
                zox_getv(quest, ZoxName) :
                zox_getn(quest);
        char text[256];
        // its name and objective, as the tracker shows them
        char* objective = get_quest_tracker_text(world, quest);
        quest_tooltip_text(world, quest, objective && objective[0] ? objective : quest_name, text, sizeof(text));
        free(objective);
        set_tooltip_text(world, e, tooltip, text);
        if (dbg_log) {
            zox_log("Quest Tooltip %s: %s",
                zox_getn(quest),
                text);
        }
        /*byte quantity =
            zox_has(quest, Quantity) ?
                zox_getv(quest, Quantity) :
                1;
        char result[128];
        sprintf(
            result,
            "[%s] x%i\n",
            name,
            quantity);*/
    }
}

// Click
void quest_icon_click_event(iter* it) {
    byte dbg_log = 0;
    zox_sys_world();
    zox_sys_begin();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        entity data = zox_get_link(world, e, DataLink);
        entity quest = data;
        if (!zox_valid(quest) ||
            !zox_has(quest, Quest))
        {
            if (dbg_log) {
                zox_loge("Dirty Data not Quest [%s]",
                    zox_getn(quest));
            }
            continue;
        }
        if (dbg_log) {
            zox_log("Quest Clicked %s",
                zox_getn(quest));
        }
        // a handed in quest can't be tracked, it's done
        if (zox_has(quest, QuestHandedin)) {
            continue;
        }
        entity character = zox_get_parent(world, quest);
        if (!zox_valid(character)) {
            zox_loge("Quest has no Character.");
            continue;
        }
        // clicking the tracked quest untracks it
        const byte is_reset = zox_get_link(world, character, QuestTracked) == quest;
        track_quest(world, character, is_reset ? 0 : quest);
        if (!is_reset) {
            zox_link(world, quest, QuestIconLink, e);
        }
        // overlay shows we are tracking it
        entity overlay = zox_get_child_by_id(world, e, zox_id(IconOverlay));
        if (overlay) {
            set_icon_overlay_visible(world, overlay, !is_reset);
        } else {
            zox_loge("No IconOverlay on QuestIcon [%s]",
                zox_getn(e));
        }
        if (dbg_log) {
            zox_log("Quest [%s] %s", zox_getn(quest), is_reset ? "untracked" : "tracked");
        }
    }
}

// A quest log icon filled with its quest (DataUpdate): the tracked quest's icon shows it's tracked, its overlay on
//  (opening the log showed none tracked, only clicking set it)
void quest_icon_tracked_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_add(e, HoldToClick);
        const entity quest = zox_get_link(world, e, DataLink);
        const entity character = zox_valid(quest) && zox_has(quest, Quest) ? zox_get_parent(world, quest) : 0;
        const byte tracked = zox_valid(character) && zox_get_link(world, character, QuestTracked) == quest;
        if (tracked) {
            zox_link(world, quest, QuestIconLink, e);
        }
        const entity overlay = zox_get_child_by_id(world, e, zox_id(IconOverlay));
        if (overlay) {
            set_icon_overlay_visible(world, overlay, tracked);
        }
    }
}
