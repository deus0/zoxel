// tst: icon_tooltip, an item icon's tooltip says what its slot holds: how many of a stack, the slot a piece of gear goes in
//  - gear showed none: it has no Quantity
//  - bare entities: an icon on a canvas with a tooltip, its slot's item changed each frame (DataUpdate, Select)
//  - run: bash bsh/tst.sh icon_tooltip
typedef struct {
    const char* label;
    byte quantity;      // of its item, 0 none
    byte gear;          // its item goes in a slot (SlotType)
    byte worn;          // its slot is that kind
    byte empty;
    const char* text;
} zox_tst_icon_tip;

static const zox_tst_icon_tip zox_tst_icon_tips[] = {
    { "a stack", 3, 0, 0, 0, "[Thing] x3\n" },
    { "gear in a bag", 0, 1, 0, 0, "[Thing]\n- Slot [Hat]\n" },
    { "gear with a quantity", 1, 1, 0, 0, "[Thing]\n- Slot [Hat]\n" },
    { "gear worn", 0, 1, 1, 0, "[Thing]\n- Slot [Hat]+\n" },
    { "neither", 0, 0, 0, 0, "[Thing]\n" },
    { "an emptied slot", 0, 0, 0, 1, "" },
};
#define zox_tst_icon_tips_count (int) (sizeof(zox_tst_icon_tips) / sizeof(*zox_tst_icon_tips))

static byte zox_tst_icon_tooltip_ready(ecs* world) {
    static int at = 0;
    static byte shown = 0;
    static entity canvas, tooltip, icon, slot;
    zox_tst_progress(at * 2 + shown);
    zox_tst_waiting = "each slot's tooltip";
    if (!canvas) {
        canvas = zox_new();
        zox_add(canvas, Canvas);
        tooltip = zox_new();
        zox_add(tooltip, Tooltip);
        zox_set(tooltip, TextData, { 0 });
        zox_set_parent_non_fragment(world, tooltip, canvas);
    }
    const zox_tst_icon_tip* tip = &zox_tst_icon_tips[at];
    if (!shown) {
        // the last one stays its slot's icon, as picking an item up does
        if (!tip->empty) {
            zox_delete_safe(icon);
            zox_delete_safe(slot);
            slot = zox_new();
            icon = zox_new();
            zox_add(icon, Icon);
            zox_add(icon, SlotUser);
            zox_set_link(world, icon, SlotLink, slot);
            zox_set_parent_non_fragment(world, icon, canvas);
            const entity item = zox_new();
            zox_add(item, Item);
            set_ZoxName(world, item, "thing");
            if (tip->quantity) {
                zox_setv(item, Quantity, tip->quantity);
            }
            if (tip->gear) {
                zox_setv(item, SlotType, zox_slot_hat);
            }
            if (tip->worn) {
                zox_setv(slot, SlotType, zox_slot_hat);
            }
            zox_set_link(world, slot, DataLink, item);
            zox_add(icon, Select);
        } else {
            zox_set_link(world, slot, DataLink, 0);
            zox_add(icon, DataUpdate);
        }
        shown = 1;
        return 0;
    }
    char* text = get_zext_text(zox_get(tooltip, TextData));
    zox_tst_check(!strcmp(text ? text : "", tip->text), "%s shows [%s], not [%s]", tip->label, text ? text : "", tip->text);
    free(text);
    shown = 0;
    return ++at == zox_tst_icon_tips_count;
}

static void zox_tst_icon_tooltip_check(ecs* world) {
    (void) world;
}

void zox_tsts_icon_tooltip(ecs* world) {
    (void) world;
    zox_tst_add("icon_tooltip", zox_tst_icon_tooltip_ready, zox_tst_icon_tooltip_check, 20);
    zox_tst_set_setup("icon_tooltip", NULL, 1);
}
