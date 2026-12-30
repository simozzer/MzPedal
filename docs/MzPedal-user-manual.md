<!-- Made from docs/manual/manual.html, as the PDF is: edit that, not this. -->

# MzPedal user manual

*Guitar multi-effect pedal · software version 0.13*

![](manual/figures/the-pedal.svg)

> **About this pedal:**
>
> MzPedal is a small computer, a Raspberry Pi with a sound card, running effects written for it. Your guitar goes in on the right and the effects come out on the left. Eight knobs set the things you reach for most, and a push-knob (the **MENU** encoder) and a small screen reach everything else. Two footswitches switch the pedal and the delay while you play.
>
> Nothing on it can be harmed by turning knobs or pressing buttons. Try things.

ALG SOFTWARE® is a registered trademark of Simon Moscrop.

## 1 · Getting started

Plug in, give it half a minute to wake up, and play. This chapter takes you from the box to a first sound.

### Connecting it up

1.  **Guitar** into **INPUT**, on the right-hand side. Any guitar or bass, passive or active, works.
2.  **Amplifier** from **OUTPUT**, on the left-hand side. This also works with a line input, a mixer, an audio interface, or headphones through a small headphone amp.
3.  **Power** into the socket at the back. Use the supply that came with the pedal. Any other must be **9 to 12 V DC, centre negative**, with the usual pedal plug (2.1 mm), and give at least **1 A**. Many pedal supplies give less than that from each outlet, so check before using one.

> **Plug in the guitar and the amp first:**
>
> Turn the amplifier down while you plug and unplug things, as you would with any pedal. The pedal needs power to pass any sound at all, **even in bypass**. If its power is off, nothing reaches the amp.

### Switching on and off

**On:** connect the power. The pedal has no power switch. It takes about **20 to 30 seconds** to start, and it is ready when the screen lights with the home screen. While it starts, it is silent.

It always starts with a **simple sound**: the noise gate, the compressor and the reverb, one effect at a time (chapter 3). Your last sound is kept: to play it again, hold the encoder, turn to `PRESETS`, push, then pick `MY SOUND` at the top of the list.

**Off:** disconnect the power. You don't need to shut anything down first. The pedal saves your settings by itself **five seconds after the last change**, so if you have just changed something, wait five seconds before pulling the plug. Everything else on its memory card is kept read-only, so switching off can't damage it. The settings you set for your guitar and room, such as the gate's threshold, the level and the metronome's tempo, are back the next time it starts; the sound waits under `MY SOUND`, until you change the simple sound it starts with. Then the changed sound is the one kept. The metronome always starts off.

> **Loops are not kept:**
>
> A loop recorded in the looper lives in memory only, and is gone when the power is removed.

### A first sound

1.  Turn **LEVEL** to about **2 o'clock**. That is 0 dB: no louder or quieter than the guitar alone. Turn the other knobs to about 12 o'clock.
2.  Play. The screen's top-right corner says `ON`. If it says `BYPASS`, press the **ON** footswitch.
3.  Press **ON** to hear the guitar clean (bypass), and again to bring the effects back.
4.  You hear the reverb, which the pedal starts with. Press **DELAY** to switch on the echo instead: one effect plays at a time, so the reverb goes off. Its green LED is lit while the echo is on; press again to switch it off.
5.  Turn **TIME** for a shorter or longer echo. While you turn a knob, the screen shows its name and value.

From there, chapter 2 shows how to reach everything else, and chapter 5 has twelve complete sounds to try.

## 2 · Finding your way round

### The panel

| Control | What it does |
| --- | --- |
| 8 knobs | Each always sets the one thing printed above it. See below. |
| **MENU** encoder | A knob that clicks as it turns and can be pushed. **Turn** it for the menu; **push** to choose; **hold** it down for about half a second for the practice modes: the tuner, metronome, drums, looper, octave and presets. |
| Screen | What the pedal is doing, and what the encoder and the **DELAY** footswitch will do next. |
| **ON** footswitch | Bottom left, under the red LED. The whole pedal in or out. Out (bypass), the guitar comes through clean. |
| **DELAY** footswitch | Bottom right, under the green LED. The delay on or off; the green LED is lit while it is on. In the practice modes it does other jobs: it taps the metronome's tempo, works the looper, and switches the octave. |

### The knobs

| Knob | Sets | Range | At 12 o'clock |
| --- | --- | --- | --- |
| **GAIN** | How hard the drive pushes | 0 – 100 | 50 |
| **TONE** | The drive's tone, dark to bright | 0 – 100 | 50 |
| **MOD** | How deep the modulation sweeps | 0 – 100 | 50 |
| **LEVEL** | The pedal's output volume | −24 to +12 dB | −6 dB (0 dB at 2 o'clock) |
| **TIME** | The delay's time | 20 ms – 2 s | 200 ms |
| **REPEATS** | How many echoes | 0 – 100 | 50 |
| **DELAY** | How loud the echoes are | 0 – 100 | 50 |
| **REVERB** | How loud the reverb is | 0 – 100 | 50 |

**TIME** changes slowly at the bottom of its turn and faster near the top, so that short slap-back echoes and long ones are both easy to set. The knobs set their values even while that effect is off, ready for when you switch it on.

**LEVEL** sets the volume of everything the pedal puts out. At about 2 o'clock (0 dB), with the effects off, the pedal is as loud as the guitar in bypass: use it to match the two, or to give a solo a boost.

![](manual/screens/knob.svg)

**Turning a knob** shows its name and value for a moment, and a bar for where it is in its range.

When the pedal starts, it reads where every knob is and uses that. **The knobs always win:** what you see on the panel is what you hear.

### The home screen

![](manual/screens/home.svg)

The top line shows `ON` or `BYPASS`, and `OCT-1` (or whichever octave is chosen) if the octave is on.

Below that are the four main effects, each with its type or main setting and whether it is `ON` or `OFF`.

The gate, the octave, the wah and the crusher are not listed here. Their switches are in the menu.

### The encoder and the menu

Everything without a knob of its own is in the menu: 34 lines, one for each setting.

![](manual/screens/menu.svg)

**Turn** the encoder, from the home screen, to show the menu. It opens where you left it. The top-right corner shows which line you are on, out of 34.

Lines with `ON` / `OFF` switch an effect: **push** to switch it.

![](manual/screens/edit.svg)

On any other line, **push** to open it, **turn** to change it, and **push** again to go back to the list.

Turning quickly makes bigger steps, so you can sweep across a range fast and then fine-tune it slowly.

Left alone for ten seconds, the menu goes back to the home screen by itself.

The menu starts with `CHAIN` (one effect at a time, or the full chain: chapter 3), then follows the order of the effect chain: wah, drive, crusher, modulation, delay, reverb, then the gate, the compressor and the metronome's click. The full list is in chapter 6.

**Hold** the encoder down for about half a second, from anywhere, for the practice modes (chapter 4). Hold it again to come back.

### The footswitches

Both footswitches act the moment they are pressed, not when they are let go, so you can stamp on the beat.

| Where you are | **ON** | **DELAY** | Green LED |
| --- | --- | --- | --- |
| Home and menu | Pedal in or out, everywhere. The screen shows `PEDAL ON` or `BYPASS`. | Delay on or off | Lit while the delay is on |
| Tuner | Delay on or off | Lit while the delay is on |
| Presets | Delay on or off | Lit while the delay is on |
| Metronome | Tap the tempo | Flashes the beat |
| Drums | Start and stop the drums | Flashes the beat |
| Looper | Record, play, overdub; hold for a second to clear | Lit while recording; flashes the count-in |
| Octave | Octave on or off | Lit while the octave is on |

> **The delay rings out:**
>
> Switched off, the delay stops taking in new notes but lets the echoes it already holds die away naturally, so switching it off never chops a note. The reverb does the same.

## 3 · The effects

Nine effects, always in the same order (the gate and the compressor share the first place). Each keeps its settings while it is off.

### One at a time, or the full chain

As it comes, the pedal plays **one effect at a time**, on top of the noise gate and the compressor, which are always there unless you switch them off. Switch on the delay and you hear gate, compressor and delay; switch on the reverb after it and the delay goes off, so you hear gate, compressor and reverb. Only one thing changes at a time, and there is nothing to untangle.

When you are ready to stack effects, set `CHAIN`, the first line of the menu, to `FULL`. Then each effect is on or off on its own, and you can combine as many as you like (chapter 5). Set it back to `ONE` at any time: what is on stays on, until you next switch an effect on.

A preset always plays its whole sound, several effects and all, whichever the chain is set to.

### The effect chain

![](manual/figures/effect-chain.svg)

The order is fixed, and is the one most guitarists would choose. The gate goes first, so hiss is shut out before anything makes it louder, and the compressor straight after it, so your playing is evened out before it reaches the rest. Filters and drive come next, so they react to your playing. Modulation, echo and reverb come last, so they repeat and spread the finished sound. The looper records everything before it, effects and all, so a loop keeps its sound even if you change the effects afterwards.

How each effect is set:

| Effect | Switched on and off | Set from |
| --- | --- | --- |
| Noise gate | Menu: `GATE` | Menu |
| Compressor | Menu: `COMP` | Menu |
| Octave | Octave mode: **DELAY** footswitch | Octave mode |
| Auto-wah | Menu: `WAH` | Menu |
| Drive | Menu: `DRIVE` | **GAIN** **TONE** and the menu |
| Bit crusher | Menu: `CRUSH` | Menu |
| Modulation | Menu: `MOD` | **MOD** and the menu |
| Delay | **DELAY** footswitch, or menu | **TIME** **REPEATS** **DELAY** and the menu |
| Reverb | Menu: `REVERB` | **REVERB** and the menu |

### 1a · Noise gate

*menu · on when new*

A gate shuts the sound off between notes, so the hiss and hum a guitar picks up are not made louder by the drive and repeated by the delay. It opens instantly when you play, and closes smoothly when the guitar falls quiet. The delay and the reverb still ring out after it closes.

| Menu line | Range | What it does |
| --- | --- | --- |
| `GATE` | on / off | Switches the gate |
| `GATE THRESH` | −90 to −20 dB | How quiet the guitar must be before the gate shuts |
| `GATE RELEASE` | 20 – 1000 ms | How long it takes to close. Short: tight and choppy. Long: natural. |

![](manual/screens/gate.svg)

**Setting the threshold by eye.** Open `GATE THRESH`. The bar shows what the gate hears, live, and the line across it is the threshold.

Mute the strings with your hand and turn until the line sits **just to the right of the bar**. The bottom right corner says `SHUT` when the guitar is quiet and `OPEN` when you play.

If the ends of quiet notes get cut off, turn it lower.

### 1b · Compressor

*menu · on when new*

A compressor evens out your playing: it brings the quiet notes up and holds the loud ones down, so every note comes out at much the same level, and a held note sustains as it dies away instead of fading. Country players use it for snappy, even picking; funk players for tight, punchy rhythm; lead players for long, singing notes.

| Menu line | Range | What it does |
| --- | --- | --- |
| `COMP` | on / off | Switches the compressor |
| `COMP SUSTAIN` | 0 – 100% | How hard it squashes. Low: a gentle evening out. High: everything the same level, and long sustain. |
| `COMP ATTACK` | fast / slow | Fast clamps each note at once, for a smooth sound. Slow lets the click of the pick through first, for a snappy one. |
| `COMP LEVEL` | −12 to +12 dB | Its output. Set it so the guitar is as loud with the compressor on as off. |

> **Where to start:**
>
> As it comes it is gentle: SUSTAIN 30, ATTACK fast. For more, try SUSTAIN 50, ATTACK slow. Play, then switch it off and on: set LEVEL so it is no louder on.

> **Hiss between notes?**
>
> The compressor brings up quiet sounds, hiss too. Set the gate first (above), or lower SUSTAIN.

### 2 · Octave

*octave mode · see chapter 4*

Plays what you play one or two octaves lower or higher, chords included. An octave down, on its own, turns a guitar into a bass guitar. An octave up, with the guitar, sounds like a twelve-string. It is set up and switched in its own mode, and it stays on when you leave that mode. With `CHAIN` on `FULL` it plays together with the other effects; on `ONE`, switching it on switches them off, like any other.

| Setting | Choices | What it does |
| --- | --- | --- |
| Shift | −2, −1, +1, +2 | Octaves down or up |
| Mix | octave only / with the guitar | The octave on its own, or the octave and the guitar together |

> **Playing it well:**
>
> It tracks single notes most cleanly, so play bass lines one note at a time. The octave is a few milliseconds behind the guitar, too little to feel. Two octaves down is very deep: play it on the higher strings.

### 3 · Auto-wah

*menu · off when new*

A wah pedal that is worked by your picking instead of your foot. Each note opens the filter as you pick and closes it again as the note dies away, so each one says "wow". Pick harder for more; play softly for less.

| Menu line | Range | What it does |
| --- | --- | --- |
| `WAH` | on / off | Switches the wah |
| `WAH SENS` | 0 – 100% | How easily your playing opens it. Higher opens it with lighter playing. |
| `WAH RANGE` | 0 – 100% | How far up it sweeps |
| `WAH RES` | 0 – 100% | How sharp its peak is, and so how vocal and "quacky" it sounds |

> **Start here:**
>
> SENS 50, RANGE 60, RES 60. If it stays shut, raise SENS. If it sounds shrill, lower RANGE. For funk, play muted sixteenth notes and dig in on the accents. With the octave set to −1, it becomes a synth bass.

### 4 · Drive

*knobs + menu · off when new*

Three kinds of overdriven amplifier sound. They are smooth even turned right up, without the fizz of cheap digital distortion.

| Type | Sound |
| --- | --- |
| `OD` overdrive | A warm, mid-heavy push. The lows are kept out of the clipping and some clean guitar is mixed back in, so chords stay clear and playing softly cleans it up. For blues and classic rock. |
| `DIST` distortion | Harder and thicker, with more bass in the clipping. For rock riffs and power chords. |
| `FUZZ` fuzz | The most gain, with an uneven, buzzing clip. Huge single notes, a 60s or stoner sound. |

| Control | Range | What it does |
| --- | --- | --- |
| **GAIN** | 0 – 100 | How hard it drives |
| **TONE** | 0 – 100 | Dark to bright |
| `DRIVE` | on / off | Switches the drive |
| `DRIVE TYPE` | OD, DIST, FUZZ | Which drive |
| `DRIVE LEVEL` | −24 to +12 dB | The drive's own volume, so that switching it on doesn't jump in loudness |

### 5 · Bit crusher

*menu · off when new*

A deliberately low-quality digital sound: an old sampler, a games console, a broken radio. It lowers two things. Fewer **bits** add a gritty, grainy buzz. A lower **sample rate** folds the high notes back down as clangy, metallic tones that aren't in tune with what you play. It comes after the drive, so it can crush a driven sound.

| Menu line | Range | What it does |
| --- | --- | --- |
| `CRUSH` | on / off | Switches the crusher |
| `CRUSH BITS` | 2 – 16 | 16 is clean; 8 is grainy; 4 is harsh; 2 is a buzzing square wave |
| `CRUSH RATE` | 0.5 – 48 kHz | 48 is clean; 8 is lo-fi; 2 and below is a metallic robot sound |
| `CRUSH MIX` | 0 – 100% | How much crushed sound against the uncrushed |

> **Start here:**
>
> Bring RATE down first, to about 6 kHz, then take BITS down to taste. Lower MIX to about 40% to add the crunch underneath an ordinary sound rather than replacing it.

### 6 · Modulation

*knob + menu · off when new*

Four effects that make the sound move by sweeping something slowly up and down.

| Type | Sound |
| --- | --- |
| `CHORUS` | Thick and shimmering, like two guitars playing together. Clean 80s chords; it widens anything. |
| `FLANGER` | A sweeping, whooshing jet-plane sound. More FDBK makes it more metallic. |
| `VIBRATO` | The pitch wobbles up and down, like a whammy bar shaken gently or an old tape. Always all-effect: MIX doesn't apply. |
| `PHASER` | A swirling, watery sweep. Slow for 70s funk and rock; fast for a rotating-speaker feel. |

| Control | Range | What it does |
| --- | --- | --- |
| **MOD** | 0 – 100 | How deep it sweeps |
| `MOD` | on / off | Switches the modulation |
| `MOD TYPE` | chorus, flanger, vibrato, phaser | Which effect |
| `MOD RATE` | 0.05 – 10 Hz | How fast it sweeps: times a second |
| `MOD FDBK` | 0 – 100% | The flanger's and the phaser's intensity |
| `MOD MIX` | 0 – 100% | How much effect against the plain sound |

### 7 · Delay

*knobs + footswitch + menu · off when new*

Echoes, up to two seconds apart, each a little darker than the last, like a tape echo. Turn **TIME** while echoes are sounding and their pitch bends as the time glides to the new setting, as on a real tape machine. That makes a good special effect.

| Control | Range | What it does |
| --- | --- | --- |
| **TIME** | 20 ms – 2 s | The time between echoes |
| **REPEATS** | 0 – 100 | How many echoes. Near 100 they build up into a roar, but they never get louder than the pedal can handle; turn it back down to calm them. |
| **DELAY** | 0 – 100 | How loud the echoes are |
| **DELAY** footswitch | on / off | Switches the delay; switched off, the echoes ring out |
| `DELAY TONE` | 0 – 100% | The echoes dark to bright |
| `DELAY WOBBLE` | 0 – 100% | A worn tape's gentle wavering in pitch |

> **Slap-back:**
>
> TIME 80–120 ms, REPEATS 10, DELAY 40. The single quick echo of rockabilly and country.

> **In time with a song:**
>
> One echo a beat: 60 000 ÷ tempo, in ms. At 120 beats a minute, 500 ms. More in chapter 6.

### 8 · Reverb and shimmer

*knob + menu · on when new*

The sound of a room, a hall or a cathedral around the guitar, from a short 0.3 seconds to a vast 10 seconds. **Shimmer** feeds the reverb's tail back into itself an octave higher, so each note rises, octave on octave, into a glowing, organ-like pad as it fades.

| Control | Range | What it does |
| --- | --- | --- |
| **REVERB** | 0 – 100 | How loud the reverb is |
| `REVERB` | on / off | Switches the reverb |
| `REVERB DECAY` | 0 – 100% | How long it rings: 0 is 0.3 s, 100 is 10 s |
| `REVERB TONE` | 0 – 100% | Dark to bright |
| `REVERB PRE` | 0 – 100 ms | A gap before the reverb starts, which keeps the notes clear in front of it |
| `SHIMMER` | 0 – 100% | How much of the tail is fed back an octave up. 0 is an ordinary reverb. |

> **Shimmer needs a long decay:**
>
> Set REVERB DECAY to 70 or more and the REVERB knob past halfway, then raise SHIMMER to 30–60%. Play a chord and let it ring. Shimmer builds up over time, so leave space between chords.

## 4 · The practice modes

**Hold** the encoder down for about half a second. Turn to pick a mode, and push to open it. Hold again, from inside any mode, to go back to the pedal.

![](manual/screens/modes.svg)

Turn to move down the list: `TUNER`, `METRONOME`, `DRUMS`, `LOOPER`, `OCTAVE` and `PRESETS`. While a mode is open, the encoder and the **DELAY** footswitch work that mode. The knobs and the **ON** footswitch still work as usual.

### Tuner

![](manual/screens/tuner.svg)

Play one string at a time. The screen shows the nearest note, large, and a needle for how far off it is, in cents (hundredths of a semitone), tuned to A = 440 Hz.

Tune until the needle is in the middle and the screen says `IN TUNE`. Otherwise the bottom line shows how many cents flat (−) or sharp (+) the string is.

The pedal is **silent** while the tuner is open. **Push** to leave.

### Metronome

![](manual/screens/metronome.svg)

A click, with a higher click on the first beat of the bar. **Turn** for the tempo, 30 to 300 beats a minute (turn fast for big steps). **Push** to start and stop.

Or **tap** the tempo on the **DELAY** footswitch: two taps or more set the tempo and start the click on your taps. The green LED flashes each beat, and the boxes show which beat of the bar it is.

The beats in a bar and the click's loudness are in the menu: `CLICK BEATS` (1–12; 1 for no accent) and `CLICK LEVEL`. The click stops when you leave; the tempo is kept.

### Drums

![](manual/screens/drums.svg)

A drum machine to play along with, like the rhythm buttons on an 80s keyboard. **DELAY** starts and stops it, so your hands stay on the guitar.

**Push** to move between `STYLE`, `TEMPO` and `LEVEL`, and **turn** to change the one that is lit. Each style sets its own beats in a bar; the boxes show which beat it is on.

The drums **keep playing when you leave**, so you can go to the looper and loop over them. To stop them, come back and press **DELAY**. Opening the metronome stops them too, as it has the click instead. The tempo is the metronome's, and so is the level, `CLICK LEVEL` in the menu.

| Style | Beats | What it plays |
| --- | --- | --- |
| `ROCK` | 4 | A straight eight-beat: kick on 1 and 3, snare on 2 and 4 |
| `DISCO` | 4 | Kick on every beat, open hi-hat in between |
| `FUNK` | 4 | Busy sixteenth hi-hats, soft extra snare notes |
| `SHUFFLE` | 4 | The loping blues feel |
| `SWING` | 4 | Jazz: ride cymbal, hi-hat on 2 and 4 |
| `REGGAE` | 4 | The one drop: kick and rim together on 3 |
| `BOSSA` | 4 | Bossa nova: a gentle two-bar pattern on the rim |
| `RHUMBA` | 4 | Clave, congas and shaker |
| `SAMBA` | 4 | Fast and driving, with a busy shaker; try it quick |
| `WALTZ` | 3 | Boom, chick, chick |
| `SLOW-ROCK` | 4 | 12/8: each beat in three, for slow 50s ballads and blues |
| `COUNTRY` | 4 | The train beat: snare on every sixteenth |

The drums come out alongside the guitar but don't go through the effects, and they are never recorded into a loop. `drums bossa` or `drums off` works from a computer too (chapter 8).

### Octave mode

![](manual/screens/octave.svg)

**Turn** to choose the octave: −2, −1, +1 or +2. **Push** to switch between the octave on its own and the octave with the guitar.

**DELAY** switches the octave on and off, so in this mode you can bring it in mid-song with your foot. The green LED is lit while it is on.

The octave **stays as it is when you leave** the mode. The home screen shows `OCT-1` at the top while it is on, and the **DELAY** footswitch goes back to the delay.

### Looper

Record a few bars, let them play round, and play over them, or add more layers. The looper holds up to **two minutes**. It records what the pedal plays, effects and all.

| Do this | And the looper |
| --- | --- |
| Press **DELAY** | Starts recording (after the count-in, if one is set) |
| Press **DELAY** again | Stops recording and plays the loop round and round |
| Press **DELAY** again | Overdubs: records a new layer on top while it plays |
| Press **DELAY** again | Stops overdubbing; keeps playing. Press again to add another layer. |
| **Push** the encoder | Stops; push again to play from the top |
| **Hold** **DELAY** for a second | Clears the loop, to start again |
| **Turn** the encoder | The loop's volume against your live playing, −24 to +6 dB |

Leaving the looper stops the loop, but keeps it until it is cleared or the power goes off.

**Looping over the drums.** Start the drums first, then open the looper. With the drums playing, the count-in waits for the drums' next bar and counts in with them, without a click of its own; pressed just after a bar starts, it counts from that bar. A loop of so many bars is exactly that long, so it stays in time with the drums however long they play. The drums are not recorded, so the loop keeps going if you stop them.

#### Starting and ending in time: count-in and length

The hard part of looping is pressing the footswitch exactly on the beat. While the looper is **empty**, its screen is a short setup list that can take care of that for you. **Push** the encoder to move down the list, and **turn** it to change the line you are on.

![](manual/screens/looper-setup.svg)

`COUNT IN`: `OFF`, or 1 to 4 bars of clicks after you press **DELAY**. Recording starts exactly on the downbeat after the last click.

`LENGTH`: `FREE` (you end it with **DELAY**) or 1 to 16 bars. Recording stops by itself at the end of the last bar, exactly on time, and the loop plays round.

`TEMPO` and `BEATS`: the bars' tempo, and their beats. These are the metronome's, so a tempo tapped in the metronome carries over.

`CLICK`: `COUNT ONLY` for clicks during the count-in only, or `ALWAYS` to keep clicking through the loop, in time with it. The click is never recorded into the loop.

![](manual/screens/looper-count.svg)

Counting in: the beats to go. The green LED flashes each one. **DELAY** or a push calls it off.

![](manual/screens/looper-recording.svg)

Recording 4 bars: which bar it is in. Press **DELAY** during this and it goes straight on to overdub at the end, instead of just playing.

![](manual/screens/looper-playing.svg)

Playing: the bar along the bottom shows where it is in the loop.

> **A practice loop in four steps:**
>
> 1\. In the metronome, tap in your tempo. 2. In the looper, set COUNT IN to 1 bar, LENGTH to 4 bars and CLICK to ALWAYS. 3. Press **DELAY**, listen to the four clicks, and play your chords on the next downbeat. 4. The loop closes by itself after four bars: now solo over it.

### Presets

![](manual/screens/presets.svg)

The twelve sounds of chapter 5, built in. **Turn** to pick one and **push** to load it: every effect is set at once, and `ON` marks the one playing.

`MY SOUND`, at the top, puts back the sound you had before you loaded a preset, so you can try them all and still get home. Just after switching on, it is the sound you were playing when the pedal was last switched off.

`DEFAULT`, just below it, turns every effect off but the gate and the compressor, as they came: the plain guitar, kept quiet between notes and evened out. Use it to start a sound from scratch, or before recording a loop. The list opens on it, so getting back to basics is: hold the encoder, turn to `PRESETS`, push, push.

A preset is a starting point. Change anything from the knobs and the menu and it is kept like any other change; the preset's `ON` mark goes, since the sound is now yours.

A preset sets the effects only. Your **noise gate**, **LEVEL**, the metronome's tempo and the looper are left as they are, because they belong to your guitar, amp and room rather than to the sound. The knobs may not point at what a preset set: each takes over again from where it points the next time it is turned.

## 5 · Combining effects

Most great guitar sounds are two or three effects working together. A few ideas make it easier to get there. To combine effects, first set `CHAIN` to `FULL` (chapter 3); the presets combine them whichever it is set to.

### Why the order matters

-   **Octave and wah come before the drive**, so the drive distorts the octave and the wah's sweep, as a real wah into an overdriven amp would. An octave up into `FUZZ` gives the ringing, Hendrix-style octave fuzz. An octave down into the wah gives a synth bass.
-   **Drive comes before modulation, delay and reverb**, so the echoes repeat the distorted note cleanly, rather than everything being distorted into a mush.
-   **The crusher comes after the drive**, so it can wreck a driven sound, and lowering its MIX blends the wreckage in underneath.
-   **Delay comes before reverb**, so the echoes sit in the same room as the guitar.

### Getting the levels right

-   **Build a sound one effect at a time.** Start with everything off, add one effect, set it, then add the next.
-   **Match the drive's volume** with `DRIVE LEVEL`, so switching it on or off changes the sound, not just the volume. Match the whole pedal to bypass with **LEVEL**.
-   **Less is more with delay and reverb together.** Each sounds fine alone at 40, but together they wash out the guitar. Turn both down: try **DELAY** 25 and **REVERB** 25.
-   **High gain makes noise.** With a lot of drive, check the gate: raise `GATE THRESH` until it is quiet between notes.
-   **Long tails build up.** High REPEATS, a long DECAY and SHIMMER all feed on themselves. Use one big one at a time, and leave space in your playing.
-   **Darken the echoes** with `DELAY TONE` so they sit behind the guitar instead of competing with it.

> **Reading the recipes:**
>
> **All twelve are built in**: load any of them from PRESETS (chapter 4), and change it from there. On the next pages, knobs are given as the number the screen shows when you turn them. Menu lines are given as they appear in the menu. Anything not mentioned is off, but for the gate and the compressor, which stay as they come. Drive LEVEL is the menu's DRIVE LEVEL, in dB, which keeps each sound about as loud as the guitar alone. These are starting points: adjust them to your guitar and amp.

### Twelve sounds to start from

#### 1 · Bass guitar

*No bass guitar needed. Play bass lines on the lower strings, one note at a time.*

|   |   |
| --- | --- |
| Octave | −1, octave only, on |
| Drive, mod | off |
| Delay, reverb | off |
| Also | the gate on, THRESH just above the noise |

#### 2 · Synth bass

*A squelchy, funky analogue-synth bass.*

|   |   |
| --- | --- |
| Octave | −1, octave only, on |
| Wah | on · SENS 65 · RANGE 50 · RES 70 |
| Drive | OD · GAIN 20 · TONE 40 · LEVEL +3 |
| Delay, reverb | off |

#### 3 · Twelve-string jangle

*Bright, ringing open chords.*

|   |   |
| --- | --- |
| Octave | +1, with the guitar, on |
| Drive | OD · GAIN 5 · TONE 65 · LEVEL +5 |
| Mod | chorus · MOD 30 · RATE 0.6 · MIX 35 |
| Reverb | REVERB 30 · DECAY 40 |

#### 4 · Classic rock lead

*Singing, sustaining solos.*

|   |   |
| --- | --- |
| Drive | OD · GAIN 65 · TONE 55 · LEVEL −6 |
| Delay | TIME 380 · REPEATS 30 · DELAY 25 · TONE 50 |
| Reverb | REVERB 20 · DECAY 40 |

#### 5 · Rockabilly slap-back

*One quick echo, a little grit.*

|   |   |
| --- | --- |
| Comp | on · SUSTAIN 55 · ATTACK slow · LEVEL −6 |
| Drive | OD · GAIN 20 · TONE 60 |
| Delay | TIME 110 · REPEATS 10 · DELAY 40 · WOBBLE 30 |
| Reverb | REVERB 15 · DECAY 20 |

#### 6 · Ambient shimmer pad

*Let chords ring and bloom into an organ-like wash.*

|   |   |
| --- | --- |
| Drive | off |
| Mod | chorus · MOD 40 · RATE 0.3 · MIX 40 |
| Delay | TIME 450 · REPEATS 45 · DELAY 25 · TONE 35 |
| Reverb | REVERB 35 · DECAY 85 · PRE 30 · SHIMMER 50 |

#### 7 · Octave fuzz

*The ringing, upper-octave fuzz of 60s psychedelia. Best on the neck pickup, high up the neck.*

|   |   |
| --- | --- |
| Octave | +1, with the guitar, on |
| Drive | FUZZ · GAIN 70 · TONE 45 · LEVEL −11 |
| Reverb | REVERB 20 |

#### 8 · Funk wah

*Muted sixteenth-note scratching that quacks on every stroke.*

|   |   |
| --- | --- |
| Comp | on · SUSTAIN 45 · ATTACK fast |
| Wah | on · SENS 55 · RANGE 70 · RES 60 |
| Drive | OD · GAIN 10 · TONE 60 · LEVEL +6 |
| Mod | phaser · MOD 30 · RATE 0.4 · FDBK 20 · MIX 30 |
| Reverb | REVERB 10 |

#### 9 · Eight-bit

*A games console's chiptune buzz.*

|   |   |
| --- | --- |
| Drive | FUZZ · GAIN 60 · TONE 60 · LEVEL −11 |
| Crusher | on · BITS 4 · RATE 8 · MIX 100 |
| Delay | TIME 150 · REPEATS 25 · DELAY 25 |

#### 10 · Broken radio

*Thin, lo-fi, metallic. Good for an intro before the band comes in.*

|   |   |
| --- | --- |
| Crusher | on · BITS 6 · RATE 3 · MIX 70 |
| Drive | OD · GAIN 30 · TONE 80 |
| Mod | vibrato · MOD 25 · RATE 5 |

#### 11 · Jet flanger

*The slow, whooshing sweep of 70s and 80s rock riffs.*

|   |   |
| --- | --- |
| Drive | DIST · GAIN 55 · TONE 50 · LEVEL −5 |
| Mod | flanger · MOD 80 · RATE 0.15 · FDBK 70 · MIX 50 |
| Reverb | REVERB 15 |

#### 12 · Runaway echo

*Hold a note, turn REPEATS up and twist TIME for sci-fi swoops. Turn REPEATS down to tame it.*

|   |   |
| --- | --- |
| Delay | TIME 300 · REPEATS 90 · DELAY 25 · TONE 40 · WOBBLE 40 |
| Reverb | REVERB 30 · DECAY 60 |
| Then | turn TIME slowly while it rings |

## 6 · Quick reference

### The encoder

| Where | Turn | Push |
| --- | --- | --- |
| Home | Menu | Menu |
| Menu | Move | Switch, or open |
| A line opened | Change | Back |
| Tuner | – | Leave |
| Metronome | Tempo | Start, stop |
| Drums | Change the line | Next line |
| Looper, empty | Change the line | Next line |
| Looper | Loop level | Stop, play |
| Octave | Which octave | Alone, with guitar |
| Presets | Pick one | Load it |

Held for about half a second: the modes, or back from them.

### The footswitches

| Where | DELAY does |
| --- | --- |
| Home, menu, tuner, presets | Delay on, off |
| Metronome | Tap tempo |
| Drums | Start, stop |
| Looper | Record, play, dub; held, clear |
| Octave | Octave on, off |

**ON** is always the pedal in or out.

### Delay times for a tempo

| Tempo | 1 beat | ¾ beat (dotted) | ½ beat |
| --- | --- | --- | --- |
| 80 | 750 | 563 | 375 |
| 90 | 667 | 500 | 333 |
| 100 | 600 | 450 | 300 |
| 110 | 545 | 409 | 273 |
| 120 | 500 | 375 | 250 |
| 130 | 462 | 346 | 231 |
| 140 | 429 | 321 | 214 |

In milliseconds, for **TIME**. The three-quarter beat gives the galloping, rhythmic echo heard in a lot of U2-style playing.

### Every menu line

| Line | Range |
| --- | --- |
| CHAIN | one / full |
| WAH | on / off |
| WAH SENS · RANGE · RES | 0 – 100% |
| DRIVE | on / off |
| DRIVE TYPE | OD, DIST, FUZZ |
| DRIVE LEVEL | −24 to +12 dB |
| CRUSH | on / off |
| CRUSH BITS | 2 – 16 |
| CRUSH RATE | 0.5 – 48 kHz |
| CRUSH MIX | 0 – 100% |
| MOD | on / off |
| MOD TYPE | chorus, flanger, vibrato, phaser |
| MOD RATE | 0.05 – 10 Hz |
| MOD FDBK · MIX | 0 – 100% |
| DELAY | on / off |
| DELAY TONE · WOBBLE | 0 – 100% |
| REVERB | on / off |
| REVERB DECAY · TONE | 0 – 100% |
| REVERB PRE | 0 – 100 ms |
| SHIMMER | 0 – 100% |
| GATE | on / off |
| GATE THRESH | −90 to −20 dB |
| GATE RELEASE | 20 – 1000 ms |
| COMP | on / off |
| COMP SUSTAIN | 0 – 100% |
| COMP ATTACK | fast / slow |
| COMP LEVEL | −12 to +12 dB |
| CLICK BEATS | 1 – 12 |
| CLICK LEVEL | −40 to 0 dB |

### The knobs

|   |   |
| --- | --- |
| GAIN · TONE | the drive |
| MOD | modulation depth |
| LEVEL | output, −24 to +12 dB |
| TIME | delay time, 20 ms – 2 s |
| REPEATS · DELAY | echoes: how many, how loud |
| REVERB | how much reverb |

## 7 · If something is not right

| What happens | Try this |
| --- | --- |
| **No sound at all** | Is the pedal powered and the screen lit? It needs power even in bypass, and about half a minute to start. Is the tuner open? The pedal is silent while it is: push the encoder. Is **LEVEL** turned right down? Check the cables, and the amp's input. |
| **The screen is blank** | It may still be starting: wait half a minute. If it stays blank, disconnect the power for ten seconds and connect it again. Check the supply is the one that came with it, or 9 to 12 V DC, centre negative, giving at least 1 A. |
| **Quiet or thin sound** | Check **LEVEL** and `DRIVE LEVEL`. A low `CRUSH RATE`, or the octave set to "octave only", changes the sound a lot: check what is on in the menu. |
| **Hiss or hum between notes** | Switch on the `GATE` and set `GATE THRESH` just above the bar with the strings muted (chapter 3). Lower **GAIN** a little. Keep the guitar away from the amp, mains adaptors and screens. |
| **Notes are cut short** | The gate's threshold is too high: turn `GATE THRESH` down, or `GATE RELEASE` up. |
| **The echoes keep building up** | **REPEATS** is near the top: turn it down. Switching the delay off lets the existing echoes die away. |
| **The sound swells and gets muddy** | A long reverb with SHIMMER, high REPEATS, or both. Lower `SHIMMER`, `REVERB DECAY` or **REPEATS**. |
| **A value changed when I turned a knob** | That is expected: the knobs always set their value. Loading a preset sets values the knobs are not pointing at; the next time you turn one of those knobs, it takes over from where it points. The pedal also reads all the knobs when it starts. |
| **A setting was not kept** | Settings save five seconds after the last change. Wait that long before switching off. |
| **My loop has gone** | Loops are kept in memory only, and are lost when the power goes off. Holding **DELAY** for a second in the looper also clears it. |
| **The looper doesn't record when I press DELAY** | If a count-in is set, it records after the clicks. Check that you are in the looper mode, since elsewhere **DELAY** switches the delay. |
| **The octave sounds wobbly or doubled** | It follows single notes best. Play cleanly, one note at a time, and try it before the drive gets heavy: lower **GAIN**. |
| **The tuner doesn't settle** | Play one string, let it ring, and mute the others. Use the neck pickup and turn the guitar's tone up. |

## 8 · Setting it from a computer

Everything on the panel can also be set by typing, over Wi-Fi. This is optional, and handy for setting a sound precisely or for seeing every setting at once.

The pedal joins its Wi-Fi network when it starts. From a computer on the same network, log in to it with `ssh` and send commands like this:

`echo "delay-time 400" | sudo tee /run/mzpedal/control`

Every menu line has a command: the effect's name followed by the setting, such as `drive-type fuzz`, `reverb-shimmer 40`, `wah on`, `octave-shift -1`, or `loop-bars 4`. A few useful ones:

| Command | What it does |
| --- | --- |
| `show` | Lists every effect and setting |
| `status` | The sound card, how hard the pedal is working, and any dropouts |
| `help` | Lists every command |
| `delay` | An effect's name on its own shows all its settings |
| `drums rock` | Starts the drums in a style; `drums off` stops them, `drums on` starts them again |
| `preset 3` | Loads a preset: `preset` alone lists them, `preset default` turns every effect off but the gate and the compressor, `preset back` returns to your sound |
| `bypass` | Pedal in or out, like the **ON** footswitch |

The pedal's answers appear in its log, which `journalctl -u mzpedal -f` shows. The full list of commands and their ranges is in the project's README.

> **Looking after the pedal:**
>
> Use the supply that came with the pedal, or another of 9 to 12 V DC, centre negative and 1 A or more: never more than 12 V. Keep it dry, and away from drinks on stage. The knobs and footswitches are held by nuts on the panel: if one works loose, tighten it gently, as overtightening can twist parts inside.
