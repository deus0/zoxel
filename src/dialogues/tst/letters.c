// tst: voice_letters, the letters a voice reads (fun/voice.c): which characters count as letters, which positions are vowels
//  - dialogue_is_letter takes a and z, A and Z; not 1, a space or !
//  - dialogue_is_vowel_at: the a of "apple" is a vowel, its p is not; an E counts; the y of "sky" is inside a word,
//    the y of "yes" starts one, the y of "a y" after a space is not
//  - run: bash bsh/tst.sh voice_letters
static void zox_tst_voice_letters_check(ecs* world) {
    (void) world;
    const int letters = dialogue_is_letter('a') + dialogue_is_letter('z')
        + dialogue_is_letter('A') + dialogue_is_letter('Z');
    zox_tst_check(letters == 4, "a, z, A and Z are letters, [%i] of 4 are", letters);
    const int not_letters = !dialogue_is_letter('1') + !dialogue_is_letter(' ') + !dialogue_is_letter('!');
    zox_tst_check(not_letters == 3, "1, a space and ! are not letters, [%i] of 3 are", not_letters);
    const byte apple_a = dialogue_is_vowel_at("apple", 0), apple_p = dialogue_is_vowel_at("apple", 1);
    zox_tst_check(apple_a && !apple_p, "apple's a is a vowel and its p is not, [%i] [%i]", apple_a, apple_p);
    const byte capital_e = dialogue_is_vowel_at("E", 0);
    zox_tst_check(capital_e, "an E is a vowel, [%i]", capital_e);
    const byte sky_y = dialogue_is_vowel_at("sky", 2), yes_y = dialogue_is_vowel_at("yes", 0);
    zox_tst_check(sky_y && !yes_y, "sky's y is a vowel and yes's is not, [%i] [%i]", sky_y, yes_y);
    const byte spaced_y = dialogue_is_vowel_at("a y", 2);
    zox_tst_check(!spaced_y, "a y after a space is not a vowel, [%i]", spaced_y);
}

static byte zox_tst_voice_letters_ready(ecs* world) {
    (void) world;
    return 1;
}
