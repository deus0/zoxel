// tst: quest_tooltip_long, the tooltip text never writes past its buffer (a long objective did)
//  - a quest with a 400 letter title and QuestHandedin: the text ends inside 256, the bytes past it are untouched
//  - a short title: the text is its name and the handed in line
//  - run: bash bsh/tst.sh quest_tooltip_long
byte zox_tst_quest_tooltip_long_ready(ecs* world) {
    (void) world;
    return 1;
}

void zox_tst_quest_tooltip_long_check(ecs* world) {
    char title[401];
    memset(title, 'a', 400);
    title[400] = '\0';
    const entity quest = zox_new();
    zox_add(quest, Quest);
    zox_add(quest, QuestHandedin);
    // a 256 byte buffer inside a 300 byte array, set to 7
    char buf[300];
    memset(buf, 7, sizeof(buf));
    quest_tooltip_text(world, quest, title, buf, 256);
    zox_tst_check(strlen(buf) <= 255, "the text is %i letters long, past its 256 byte buffer", (int) strlen(buf));
    byte untouched = 1;
    for (int i = 256; i < 300; i++) {
        if ((byte) buf[i] != 7) {
            untouched = 0;
        }
    }
    zox_tst_check(untouched, "the tooltip wrote past its 256 byte buffer");
    // a short title: its name and the handed in line
    memset(buf, 7, sizeof(buf));
    quest_tooltip_text(world, quest, "Slimes", buf, 256);
    zox_tst_check(!strcmp(buf, "Slimes\n- Quest Handed In"), "the text is [%s]", buf);
    zox_delete(quest);
}
