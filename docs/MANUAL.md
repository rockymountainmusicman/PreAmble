# PreAmble manual

PreAmble puts a recorded track through one of twelve microphone preamps. Each model has its own gain range, response, headroom
and way of distorting. All of them are original designs in the spirit of a kind of studio preamp.

## Quick start

1. Put PreAmble first on the track.
2. Pick a model from the tabs. With its controls where they start, a track goes through at the level it came in.
3. Turn **Gain** up. **Auto level** turns the output down by the same amount, so you hear the tone change, not the volume.
4. If you want more of the same tone without more gain, turn up **Colour**.

The rings in the window fill as the circuit nears its limit and turn red when it clips.

## The shared strip

| Control | What it does |
|---|---|
| Input | Level into the preamp. A quiet recording may need some to wake a model up |
| Right | Drives the right channel up to 12 dB harder or softer than the left, for a pair that isn't matched |
| Colour | How much the circuit distorts. 100% is the model as designed, 0% is clean until it clips, 500% is five times as much |
| Auto level | Makes up for the gain, so loudness stays about the same until the sound starts to clip |
| Polarity | Flips the signal |
| Hiss | Adds the noise a real unit would have at this gain. You will mostly hear it at high gain |
| Output | Level after the preamp |

Point at a knob to read its value. Double-click it to reset it. The In and Out meters read peaks in dBFS; click one to clear it.

## The models

**Alderhaus** is the valve family. They are soft, bend early, and thicken the lows.

- **Alderhaus Single.** One fixed-gain stage, so its knob is *Drive*, the level into it. Low cut at 40, 80 or 160 Hz.
- **Alderhaus Measure.** The cleanest of them: no filters, a wide response, 1 dB steps.
- **Alderhaus Lathe.** Two stages with steep cuts for disc cutting: low cut 30, 60, 120 Hz; high cut 15, 12, 10, 8 kHz.
- **Alderhaus Broadcast.** Two stages with speech filters at 120 and 300 Hz (*Both* uses the two together). *Soft top* rolls
  the highs off gently from 3 kHz. *Band limit* is the broadcast range, 40 Hz to 15 kHz: switch it off for the full range.
- **Alderhaus Summit.** Up to 80 dB of gain, and the most colour at the top of it.

**Cumberland 57** is a valve broadcast desk, the preamp that goes with the desk of the same name in Modular DAW. It is open on top,
with a little presence, and lets go of everything below 20 Hz. Its valves add a round second harmonic. *Push* works them 6 dB
harder for the same output level. For the desk's tone without the grit, turn Colour down.

**The solid state models**

- **Foxglove Desk.** A forward transistor desk with a rising top and odd harmonics. *Gain* steps by 5 dB, *Fine* fills in between,
  and *Fader* is the desk's output: 6.5 is unity. Turn the gain up and the fader down for more bite.
- **Clearwater.** No transformers and next to no colour. For when the recording is already right.
- **Thornbeck Three.** Class A weight with a three-band EQ, a low cut and a high cut.
- **Thornbeck Four.** Tighter, with four bands. The middle two have *Hi-Q* for a narrower band; the outer two change from a shelf to a
  *Bell*.
- **Ridgeline Modern.** Fast, punchy and hard to clip.
- **Ridgeline Classic.** Older and a little darker. *Low tap* works the amplifier 9.5 dB harder for the same output level.

**Low Z** loads the microphone more heavily, which softens the top slightly. **Pad 20** takes 20 dB off before the preamp. The EQ's
bands get narrower as you push them. *EQ* takes the bands out and leaves the cuts in.

## Good to know

- 0 dBFS stands for +22 dBu, so a track around -18 dBFS sits at the usual studio level.
- There is no latency for your DAW to make up. The sound does come out one to two samples late, so if you blend it with an
  untouched copy of the same track, expect the very top of the highs to dull a little.
- At 44.1 and 48 kHz, driving the solid state models far into clipping with very bright material leaves some aliasing. Working at
  96 kHz reduces it.
- Presets: 27 come with the plugin. **Save** keeps your own in Documents / Umberfield Presets / PreAmble. A factory preset leaves Input and
  Right where they are.
- Every model remembers its own settings while you try the others.
