// #include "realm.c"
#include "voice.c"
#include "resize.c"

void zox_tsts_dialogues() {
    zox_tst_add("voice_sounds", zox_tst_voice_sounds_ready, zox_tst_voice_sounds_check, 30);
    zox_tst_set_setup("voice_sounds", NULL, 1);
    zox_tst_add("dialogue_resize", zox_tst_dialogue_resize_ready, zox_tst_ui_fixture_check, 20);
    zox_tst_set_setup("dialogue_resize", NULL, 1);
}
