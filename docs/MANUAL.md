# HAKKE 1.0 for the M-VAVE FM-1

HAKKE is a 90s Rotterdam gabber machine for the FM-1. Version 1.0, the first full release, has the full gabber and hardcore kit and also acid, schranz and hard industrial techno sounds for 134–150 BPM, so one instrument can cover gabber, hardcore, techno and house. It's a straight 16-step sequencer with ten parts (KICK, SNARE, CLAP, HAT, OPEN, BREAK, HOOVER, STAB, LEAD, FX), eight song slots, twelve two-bar drops, per-sound delay, reverb, pan and kick pump, and eleven black-key performance effects.

Status: 1.0, the first full release. Saves from the 0.x test builds won't load. HAKKE keeps its songs in its own area of the FM-1's flash and can't read projects saved by other firmwares, so back up your current firmware's work before you install it. Every sound is synthesized; it carries no samples.

![Boot screen](img/screen-boot.png) ![Main page](img/screen-main.png)

## Features

- Blank slate. There are no preset patterns. Every song starts empty with the HUMANOID gabber kit loaded at 175 BPM; pressing PLAY on an empty song plays nothing until you write steps.
- Eight songs. Each song slot keeps its four sections (A–D), all the sounds and effect settings, mutes, tempo and key. SAVE stores the open song to flash and reads it back to check it. At power-on HAKKE opens the song you used last.
- Drops. DROP (the old BUILD key) is always two bars and has twelve kinds, or RANDOM, which picks a different one each time. Afterwards it goes to the next section (A to B, B to C, C to D, D to A), not always to D.
- Free section scroll. While playing, OCT-/OCT+ and ALGO move the queued section as far as you like (A straight to C, B to D). The switch still waits for the end of the bar.
- Random sequences. On the STEPS page of a tonal part (HOOVER, STAB, LEAD, FX), press SEQ again to generate a new pattern. Each press is different.
- Techno sounds on every part (see the sound table), including a rumble kick, 303-style acid and schranz hats.
- Per-sound DELAY, REVERB, PAN and kick PUMP (sidechain-style ducking), plus global delay time, feedback and reverb size.
- The boot: HAKKE in big orange block letters flickers on, then shakes and flashes to a 175 BPM kick. It takes about 2.6 s; pressing PLAY skips it.

## Quick start

1. Power on. The screen shows SONG 1 and EMPTY if nothing is saved there yet.
2. Press SEQ. The white keys are the 16 steps of the selected part (KICK first). Press white keys 1, 5, 9 and 13 for a four-on-the-floor kick.
3. Turn SELECT to pick another part and write its steps. On a tonal part, press SEQ again for a random pattern.
4. Press PLAY. Press SAVE to keep the song; the SAVE light stays on while there are unsaved changes, and the header shows SONG n *.
5. To open another song, turn PRESET to browse SONG 1–8, then press REC.

## Songs and saving

- SAVE writes the open song to its slot, then reads it back. The screen says SAVED SONG n, or SAVE FAILED if the read-back doesn't match (try again).
- Saved songs survive switching off. In the simulator a pattern was written, saved, powered off and on, and was still there; the same with two songs, a reboot and switching between them. Unsaved changes are lost at power-off.
- Loading a song while playing switches immediately and keeps time, starting from that song's saved section.
- SEL + LFO clears the selected part in the current section. SEL + ENV copies the current section to the next one, which is a quick way to build B, C and D from A.

## The keyboard

The 27 keys run from F3 to G5.

### White keys on the MAIN and SOUND pages

| Key | Does |
|---|---|
| F3 G3 A3 B3 C4 D4 E4 F4 G4 A4 (white 1–10) | Mute or unmute KICK, SNARE, CLAP, HAT, OPEN, BREAK, HOOVER, STAB, LEAD, FX |
| B4 (white 11) | Select the previous part |
| C5 (white 12) | Select the next part |
| D5 E5 F5 G5 (white 13–16) | Section A, B, C, D |

### Black keys: performance (every page)

| Key | Effect | How it works |
|---|---|---|
| F#3 | KICK ROLL | Hold. 16ths, then 32nds after one beat |
| G#3 | SNARE ROLL | Hold. 16ths, 32nds, then 64ths, getting louder |
| A#3 | CLAP ROLL | Hold. 16ths, then 32nds |
| C#4 | KICK STOP | Tap to cut the kick; tap again to bring it back |
| D#4 | DROP | Tap. From the next bar, two bars of the chosen drop, then the next section with a crash |
| F#4 | TAPE STOP | Hold. The mix slows to a stop over 0.7 s |
| G#4 | STUTTER | Hold. Repeats the 16th you pressed on, then 32nds |
| A#4 | FILTER | Hold. The master low-pass closes over one bar |
| C#5 | HORN | Tap. An air horn |
| D#5 | DIVE | Hold. Hoover, stab, lead and FX bend down an octave |
| F#5 | CRUSH | Hold. 6-bit, quarter sample rate, full drive |

Hold GLO and press any key to set the song's root note. The kick, hoovers, stabs and leads follow it.

## The drops

Choose the drop with K1 on MAIN 2 (press HOME twice). RANDOM picks a different kind from the last one each time.

| Drop | Bar 1 | Bar 2 |
|---|---|---|
| SNARE ROLL | Snare 16ths and a riser | Snare 32nds, then 64ths; the kick rolls in 16ths and cuts out for the last beat |
| KICK ROLL | No pattern kick; kicks in quarters, then 8ths | 16ths, then 32nds, climbing in pitch, then silence |
| BREAKDOWN | No kick, the filter closes | The snare comes back in 8ths, then 16ths, as the filter reopens |
| FILTER DOWN | The whole mix filters down | Down to about 150 Hz, a snare on every beat, the kick out for the last beat |
| STUTTER | The pattern and a riser | The audio stutters on a beat, then half a beat, a 16th, a 32nd |
| GAP + HORN | The pattern | No kick, snare or clap; a falling snare figure, then the dry sound cuts out and only the echoes and reverb are left. The next section lands with a horn |
| CLAP ROLL | Claps in 8ths, then 16ths | 16ths, then 32nds with the snare |
| TOM FILL | The pattern | 909 toms down the kit in 16ths, 32nds on the last beat |
| TAPE STOP | The pattern | The tape stops over the last two beats |
| HALF TIME | Kick on 1, snare on 3 | The same, then a 32nd kick roll |
| RISER | The pattern and a riser | No kick; the snare in 16ths under the riser |
| UNISON ROLL | Kick and snare together in 8ths | 16ths, then 32nds |

In AUTO (ARP), the arrangement's own build sections use the chosen kind too. A DROP you press in AUTO plays over the current section, then moves to the arrangement's next section.

## Random sequences

On the STEPS page, with HOOVER, STAB, LEAD or FX selected, press SEQ again. The new pattern replaces that part in the current section and stays in natural minor from the song's root, with chord tones (root, minor third, fifth) on the strong steps.

- LEAD picks one of three: ACID (busy 16ths with accents, slides and octave jumps), ARP (chord tones up or up-and-down, moving i–VI or i–iv halfway through the bar), or RIFF (a 3-3-2 figure that answers itself and falls back to the root through the flat seventh).
- HOOVER: two to four long held notes from a falling minor motif.
- STAB: an offbeat, 3-3-2 or sparse rhythm over i–VI–VII, i–iv or i–VII.
- FX: one to three hits.

Edit the result with the white keys and K2 (note), or press SEQ again for another.

## Pages

| Button | Page | K1 | K2 | K3 | K4 |
|---|---|---|---|---|---|
| HOME | MAIN | TEMPO (100–250 BPM) | DRIVE (master) | FILTER (master low-pass) | SPACE (overall echo and reverb) |
| HOME again | MAIN 2 | DROP (RANDOM or one of 12) | DELAY TIME (1/16, 1/8T, 1/8, 3/16) | FEEDBACK (0–90) | REVERB SIZE |
| SEQ | STEPS | VELOCITY | NOTE (-12 to +24) | SOUND | LEVEL |
| SEQ again | (tonal parts) | Generates a random pattern | | | |
| EDIT | SOUND | SOUND (hold FX: TUNE) | DECAY / LENGTH | DRIVE | LEVEL |
| EDIT again | SOUND FX | DELAY send | REVERB send | PAN (L50 to R50) | PUMP (how much the kick ducks this part) |

STEPS, SOUND and SOUND FX apply to the selected part (SELECT encoder). The page name shows top right; MAIN 2 and SOUND FX show in amber.

![MAIN 2](img/screen-main2.png) ![SOUND FX](img/screen-soundfx.png)

### Effects

- Delay and reverb are sends: each part has its own amount, and the delay time, feedback and reverb size are shared by the whole song. SPACE scales both overall.
- PUMP ducks a part on every kick and lets it swell back over about a beat at 140 BPM, the sidechain sound of techno and house. It has no effect on the kick itself. Try it on the stab, lead and hoover.
- PAN uses a constant-loudness balance, so a sound panned hard doesn't jump in level.
- A stereo chorus stays on the hoover and stab.

## The sounds

Every part has several models (K3 on STEPS, K1 on SOUND). The techno models are in the right-hand column.

| Part | Gabber and hardcore | Techno |
|---|---|---|
| KICK | RUFF 95, HUMANOID, BOUNCY, POWER, 909 DRIVE, ROTTERDAM | TECHNO 909, RUMBLE, INDUSTRIAL, SCHRANZ, ACID THUMP, 808 BOOM |
| SNARE | BREAK SNR, RUFF SNARE, HIPHOP, 909 SNARE, AMIGA, RIMSHOT | TECHNO SNR, NOISE SNR, 808 SNARE, METAL SNR |
| CLAP | 909 CLAP, DIST CLAP, BIG CLAP, TIGHT | TECHNO CLAP, WAREHOUSE, 808 CLAP |
| HAT | 909 CLOSED, DIST HAT, TICK, SHAKER | 808 CLOSED, SCHRANZ HAT, NOISE TICK |
| OPEN | 909 OPEN, RIDE, DIST OPEN, CRASH | TECHNO RIDE, 808 OPEN, SIZZLE |
| BREAK | AMEN KIT, THINK KIT, FUNKY KIT, 909 TOM, ZAP, METAL | CLANK, IND HIT, BONGO, COWBELL |
| HOOVER | WHAT THE, DOMINATOR, MENTASM, PIERCER, TEARING, DIVE | DARK HOOV, SCREECH |
| STAB | RAVE MINOR, HAPPY MAJOR, FIFTHS, ORGAN, ORCH HIT, JUNO, JUNO TEAR, INDUSTRIAL | DUB CHORD, SCHRANZ, METAL STAB |
| LEAD | SCREAM SAW, FILTER ARP, ACID, AMIGA CHIP, HAUNT BELL, RAVE PIANO | 303 SQUARE, ACID DIST, RUMBLE BASS, BLIP SEQ |
| FX | POING, AIR HORN, SIREN, LASER, ALARM, RISER, ROBOT | NOISE UP, DOWNLIFT, IMPACT |

On the three break kits, each step's note picks the hit: 0 is the kick, 1 the snare, 2 the hat.

Techno starting points:

- Acid: TECHNO 909 or ACID THUMP kick, 808 CLOSED hats on the off-beats, LEAD on ACID DIST or 303 SQUARE with a random ACID pattern, DELAY 1/8T.
- Hard and industrial: RUMBLE or INDUSTRIAL kick at 140–150, SCHRANZ HAT in 16ths, METAL SNR or WAREHOUSE clap on 2 and 4, METAL STAB or SCHRANZ stab with PUMP 60–70.
- Schranz: SCHRANZ kick, SCHRANZ HAT, CLANK or IND HIT percussion, DRIVE up.

### How they're made, and why

- The Ruffneck sound. Ruffneck Records mixed breakbeats, tearing Juno synths and heavily distorted kicks ([Discogs: Ruffneck Records](https://www.discogs.com/label/1384-Ruffneck-Records)). In artcore, breakbeats run under the kick alongside acid lines, alarms, robotic vocals and warped, filtered leads ([Rate Your Music: artcore reviews](https://rateyourmusic.com/list/kaijusoup/artcore-reviews/)). That same list describes "Get On Down" as having "filtered out arping leads which pair perfectly with the bouncy kickdrum and breakbeat", and "Humanoid" as leaning toward acidcore, with robotic vocals, alarms and knob-twisted filtered leads ([Rate Your Music](https://rateyourmusic.com/list/kaijusoup/artcore-reviews/)). HUMANOID gets the ACID line and ROBOT voice, GET ON DOWN the BOUNCY kick and FILTER ARP, and every style has a break kit.
- Predator. DJ Predator started on the Amiga in 1991 and is known for syncopated percussion, hip-hop cadences and dark atmospheres ([Technobeatscloud](https://technobeatscloud.com/en/scene/deejays/predator)). He also has drum and bass leanings ([Partyflock](https://partyflock.nl/artist/2860:Predator)), which is why the GET ON DOWN and FILLED POWER snares sit on break positions rather than a plain backbeat.
- Kicks. Each kick is a sine with a fast pitch drop, pushed into one distortion and then gain-stacked into a hard clip, the "oversturen" approach of overloading a 909 through a mixer channel ([r/gabber production thread](https://www.reddit.com/r/gabber/comments/1p3pbto/production_101_the_audio_science_behind_hardcore/)). A post envelope ends the body after about three 16ths, as measured on the records.
- Break kits. These imitate a 90s sampler playing a breakbeat: a short tuned thud, a ringing snare with noise wires, and a short hat, reduced to 26 kHz and 12 bits. The thud is tuned well above the gabber kick, so the two don't fight.
- FILTER ARP. A saw and a square through a resonant low-pass whose cutoff rises and falls over four bars, plus a short pluck on every note.
- ROBOT. A buzz through two formant filters, changing vowel every 8th note and reduced to 4-bit samples, for the robotic vocal feel.
- Hoovers and the Juno. The hoovers are modeled on the Roland Alpha Juno "What The" patch: a pulse-width-modulated saw, a square sub-oscillator, a pitch swoop into the note, and chorus ([Gearspace](https://gearspace.com/threads/details-of-the-original-hoover-sound.1363539/), [Music Production Wiki](https://musicproductionwiki.com/articles/how-to-recreate-the-hoover-sound)). DOMINATOR adds a big upward swoop and a release dive ([MusicRadar](https://www.musicradar.com/how-to/how-to-design-a-dominator-style-hoover-sound-with-audiorealisms-redominator)). JUNO TEAR is a detuned saw chord with a short downward pitch drop and the Juno-style chorus.
- Mix. Everything goes through the same master distortion. The bus levels were set by measuring each part on its own and comparing the full mix to the records band by band.

## AUTO arrangement

Press ARP. The arrangement runs INTRO A (8 bars), MAIN B (16), BREAK C (8), a 2-bar drop, DROP D (16), MAIN B (8), BREAK C (8), a drop, DROP D (16), then back to MAIN, with crashes on the section starts and a kick roll into each break.

## MIDI clock

HAKKE follows MIDI clock on USB or TRS. Start (FA) starts it from the top and stop (FC) stops it. The screen shows the incoming tempo with EXT.

## Installing

1. Back up first. HAKKE can't read what another firmware saved.
2. Open [The Firmware Hub](https://thefirmwarehub.com/) in Chrome or Edge, connect the FM-1 over USB with a data cable, press Connect FM-1 and then Install on the HAKKE card. It takes about a minute; keep the cable in until the FM-1 restarts.
3. To leave HAKKE, install any other firmware from the hub, or press Back to official V15.
4. If anything goes wrong, the [Firmware Hub rescue tools](https://thefirmwarehub.com/tools/rescue/) can bring the FM-1 back.

## Credits

Built on [fm1-base](https://github.com/charlesvestal/fm1-base) (MPL-2.0). HAKKE is MPL-2.0. Copyright 2026 Daniel Zeug.
