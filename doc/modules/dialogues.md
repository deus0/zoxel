# Dialogues

Conversations: a DialogueProcess entity is linked to the current node of a node tree, and a DialogueUI window shows
the line being said. The speech system wraps and types each line into the window, the speaker babbles a syllable as
each letter appears, and a line's choices show as buttons that move the process on.

## Components

From src/dialogues/com:

| Component | What it holds |
|---|---|
| Dialogue | tag |
| GenerateDialogues | tag, a realm's dialogues to make: its work |
| SpeechNode | tag |
| DialogueOptionNode | tag |
| DialogueProcess | tag |
| DialogueUI | link |
| DialogueLabel | tag |
| DialogueButton | tag |
| Greetings | tag, a dialogue type |
| QuestDialogue | tag, a dialogue type |
| DialogueText | a fixed string of 512 |
| SpeakerLinks | links a dialogue process to its speakers |
| SpeakerLink | the dialogue text to who's saying it (their voice) |
| VoiceIndex | int, the dialogue text's next letter to say |

## Systems and events

| Name | File | What it does |
|---|---|---|
| dialogue_speech_system | sys/ui.c | each update, takes a DialogueProcess's current node: when it's a SpeechNode it wraps the text, sets it on the text UI and starts it typing, hides the next button |
| animate_text_end_event | sys/animate_end.c | an observer on AnimateTextEnded: spawns the line's choice buttons, or pops in the next button |
| dialogue_sound_event | sys/sound.c | an observer on GlyphSpawnedDirty: babble the speaker's voice a syllable at a time as the text types out |
| dialogue_option_event | eve/_.c | an observer on NodeRun: a choice taken, its option node delays its end by 0.05s to move on to its reply |
| on_removed_dialogue_process | eve/look.c | an observer on the DialogueProcess removal: its speakers look ahead again |
| dialogue_ui_layout_event | eve/layout.c | an observer on a dialogue window's body sized: the speech's box fits it again inside its margins and the line is wrapped to it |

## Functions others use

| Function | Where it's used outside the module |
|---|---|
| get_speaker_a | src/quests/eve/action.c, src/quests/eve/has.c |
| get_speaker_b | src/controllers/controllers3/fun/dialogue3.c, src/controllers/controllers3/sys/dialogue_end.c, src/quests/eve/action.c |
| link_dialogue_run_to_ui | src/controllers/controllers3/sys/dialogue_begin.c, src/npcs/tst/quest_dialogue.c |
| dialogue_choose | src/quests/tst/collect.c |
| on_closed_dialogue_ui | src/npcs/tst/quest_dialogue.c |

## Tests

| Name | What it checks |
|---|---|
| voice_letters | the letters a voice reads: which characters count as letters, which positions are vowels |
| voice_sounds | npcs babble dialogue in their own voices: syllables, voices from seeds, pitch by autocorrelation; writes tst/voices.wav to listen to |
| dialogue_resize | a resized dialogue window keeps its speech inside it: the text's box fits its body and the line wraps again |
| dialogue_choices | manual: a gamepad on Next moves to a line's first choice as they show, and back to Next after |
