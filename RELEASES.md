# IndieWave Audio plugin suite: versions and releases

Nine plugins live in this repository, and a tenth, Nazaré, is in development.
Crest sits at the root; the others each have their own folder under `plugins/`
and their own workflow.

| Plugin | What it is | Version | Folder | Workflow | Plugin code | Bundle id |
| --- | --- | --- | --- | --- | --- | --- |
| **Crest** | Converter and clipper | 0.10.0 beta | `/` | `macos.yml` | `Crst` | `audio.indiewave.crest` |
| **Breakwater** | Mastering limiter | 0.6.0 beta | `plugins/breakwater` | `breakwater.yml` | `Brkw` | `audio.indiewave.breakwater` |
| **Beacon** | Vari-mu tube compressor | 0.7.0 beta | `plugins/beacon` | `beacon.yml` | `Bcon` | `audio.indiewave.beacon` |
| **Swell** | Two channel harmonic equaliser | 0.4.0 beta | `plugins/swell` | `swell.yml` | `Swll` | `audio.indiewave.swell` |
| **Hinge** | Two channel Baxandall shelving equaliser | 0.4.0 beta | `plugins/hinge` | `hinge.yml` | `Hnge` | `audio.indiewave.hinge` |
| **Lacquer** | Dual passive inductor equaliser | 0.4.0 beta | `plugins/lacquer` | `lacquer.yml` | `Lacq` | `audio.indiewave.lacquer` |
| **Tide** | Three band mastering equaliser with mid/side | 0.3.0 beta | `plugins/tide` | `tide.yml` | `Tide` | `audio.indiewave.tide` |
| **Anchor** | VCA bus compressor | 0.3.0 beta | `plugins/anchor` | `anchor.yml` | `Ancr` | `audio.indiewave.anchor` |
| **Lantern** | Passive tube equaliser | 0.3.0 beta | `plugins/lantern` | `lantern.yml` | `Lntn` | `audio.indiewave.lantern` |
| **Nazaré** | Large format analog console | in development | `plugins/nazare` | not yet | `Nzre` | `audio.indiewave.nazare` |

All nine build against JUCE 8.0.6, as a universal (arm64 + x86_64) VST3, AU
and Standalone for macOS and a 64 bit VST3 and Standalone for Windows, and
share the manufacturer code `Idwv`. The plugin code and bundle id never change once a
plugin is public: hosts use them to find the plugin in saved sessions.

## Version numbers

Each plugin has its own version, `MAJOR.MINOR.PATCH`, set in the `project()`
line of its `CMakeLists.txt`. That is the number hosts show.

- **Below 1.0 is a public beta.** Releases are marked as pre-releases and
  titled "beta", and Crest shows BETA beside its version. Sessions saved with
  a beta open in later versions with every setting as it was (see below).
- **MINOR** goes up for anything a user would notice: a new control, a
  changed layout, different sound at the same settings.
- **PATCH** goes up for fixes that leave sound and layout as they were.
- **1.0.0** is the first release where saved sessions are guaranteed to
  sound the same in every later 1.x.

Where each plugin starts reflects how settled it is:

- **0.9** - feature complete, only polish left (Crest).
- **0.5** - feature complete, layout still moving (Breakwater, Beacon).
- **0.3** - complete and working, young and not yet used much (Swell, Hinge,
  Lacquer, Tide, Anchor, Lantern).

## Sessions keep working

An update must open every session an earlier release saved, in the same slot
and with every setting as it was. Hosts find a plugin by its manufacturer
code, plugin code, bundle id and AU type, and give it back the state it
saved; automation is stored against parameter IDs and normalised values. So,
for every plugin, from its first public release on:

- The codes and bundle id never change.
- No parameter is removed or renamed, and none changes its range, step,
  skew, default or the order of its choices. New parameters may be added;
  their default must reproduce how the plugin behaved before they existed.
- Settings kept outside the parameters (window size, which panel is folded
  out, a finish) keep their names, and a session without them falls back to
  what the release before did.

Each plugin's offline checks enforce this against `tests/compat/`:
`parameters.txt` lists every parameter a release has had, and
`state-<version>.bin` is a state saved by that release with every parameter
moved off its default. A build fails if a parameter has gone or changed, or
if a recorded state does not load back exactly. At release, run the checks
once with `INDIEWAVE_WRITE_COMPAT=1` to add new parameters to the manifest
and record the new version's state; commit both.

## Releasing

1. Raise the version in the plugin's `CMakeLists.txt` and add a line to its
   section below. Run the offline checks with `INDIEWAVE_WRITE_COMPAT=1` and
   commit `tests/compat/`.
2. Merge to the default branch.
3. Release it, either way:
   - On GitHub, open **Actions**, pick the plugin's workflow, choose **Run
     workflow** on the default branch and tick **release**. The workflow
     tags the commit itself.
   - Or push a tag with the plugin's name in front:

     ```bash
     git tag beacon-v0.5.1 && git push origin beacon-v0.5.1
     ```

The workflow builds on macOS and Windows, runs the offline checks on both,
refuses a tag that disagrees with `CMakeLists.txt`, and publishes
`Beacon-0.5.1-macOS.zip` and `Beacon-0.5.1-Windows.zip` on a release named
"Beacon 0.5.1 beta". The **Suite** workflow then rebuilds the bundles from the
newest release of every plugin.

Separately, every push to the default branch replaces the rolling
`<plugin>-latest` pre-release with a fresh build. Pushes to other branches
still build and test, but do not publish, so the latest link always carries
the default branch's code.

## Download links

The repository is public, so release assets can be linked directly:

- One plugin: `https://github.com/d2245g8wsj-star/Claude/releases/download/<plugin>-v<version>/<Plugin>-<version>-<macOS|Windows>.zip`
- The whole suite, always the newest releases:
  `https://github.com/d2245g8wsj-star/Claude/releases/download/suite-latest/IndieWave-Suite-<macOS|Windows>.zip`

The suite links never change. A plugin link changes only in its version.

## Removing releases

Run the **Remove releases** workflow by hand with the tags to delete,
separated by spaces. It deletes each release together with its tag.

## Changes

### Crest
- **0.14.0** (test build, not released) - The SC LPF knob works again: since
  0.12.0 it was not connected to its parameter, so it turned without doing
  anything and showed no frequency. A click on WAVEFORM or TRANSFER in the
  display hides that view and gives the other the whole of the glass; the choice
  is kept with the session. The sound is that of 0.13.1.
- **0.13.1** (test build, not released) - The panel shows again on a Mac: made
  smaller to fit the window it had come out clear, so only the pointers and
  figures were left. The sound is that of 0.13.0.
- **0.13.0** (test build, not released) - Repairs in the audio path. Bias gives
  even harmonics on a linked pair too; Word 24, 20 and 16 are 24, 20 and 16 bit
  (each was one bit short); Shaped dither lowers the noise where the ear is
  instead of raising it; TP Safe holds true peaks and no longer folds the
  clipping back, at 143 samples of latency; switching oversampling, bypass and
  the rest no longer clicks. Same parameters. Sessions from before keep the
  sound they were made with until moved over with a click on the display.
- **0.12.0** (test build, not released) - The gold panel: a rendered faceplate
  with a wide LED meter for IN, OUT and CLIP, peak hold and a mark at the
  ceiling, large figures for the true peak and the clipping, loudness beside
  them, and the material that was clipped off shown in red in the waveform. The
  OUT figure is a true peak now, read between the samples. The sound and the
  parameters are those of 0.10.0, so sessions open as they were. (0.11.0 was a
  test build of another panel and was dropped.)
- **0.10.0** - New panel in the range's look: brushed aluminium, rack ears,
  bakelite knobs, the IndieWave mark with the name in the left margin, LED
  ladders for IN and OUT and a black display with the waveform and the
  transfer curve. Same parameters as 0.9.0, so sessions open as they were.
- **0.9.0** - First public beta. K weighting now follows the BS.1770
  coefficient table exactly.

### Breakwater
- **0.7.0** (test build, not released) - Rendered panel in the
  quality of Crest's, simple and Advanced as before. Word 24, 20 and 16 are
  24, 20 and 16 bit (each was one bit short), Shaped dither lowers the noise
  where the ear is keenest, and bypass is the untouched input. Sessions from
  before with a word length set keep their output until moved over with UPDATE
  SOUND under the panel.
- **0.6.0** - In the range's frame: rack ears either side and the IndieWave
  mark beside the name. The layout, the Advanced panel and the remembered
  size are as before. Same parameters as 0.5.0, so sessions open as they
  were.
- **0.5.0** - First public beta (was Zenith during development). Simple view
  by default with everything else behind Advanced; the editor size is
  remembered.

### Beacon
- **0.8.0** (test build, not released) - Rendered panel in the quality
  of Crest's: red enamel with a large meter. The tube tables are ready when the
  plugin loads, so nothing heavy is worked out during playback, and long
  releases are timed more exactly.
  The meters hold their reading between the host's blocks, so the
  needle no longer drops back to rest for a frame when the host processes in
  large blocks.
- **0.7.0** - Tubes and iron modelled from the physics. The gain cell is a
  push-pull pair of remote cutoff tubes, so distortion rises with reduction
  as a mixed 2nd and 3rd series, TUBE colours without moving the
  compression, and a trace of thump is left in. THD and the output tube are
  triodes whose bias shifts when driven hard; the transformers gain
  hysteresis; the release is program dependent. Same controls, and earlier
  sessions open as they were, but they sound a little different.
- **0.6.0** - New panel after the range's look: black, knurled knobs in LED
  rings, a moving coil meter between IN and OUT ladders, the IndieWave mark
  in the centre. Folds to one panel for stereo and out to two for dual mono
  and mid/side. Dual mono can now be split, so the right channel has its own
  settings (off in every earlier session, which sound as they did).
- **0.5.0** - First public beta (was Kiln during development). One set of
  controls for both channels, with separate mid and side controls in
  mid/side mode.

### Swell
- **0.5.0** (test build, not released) - Rendered panel in the quality
  of Crest's. STEREO is one strip; DUAL and M/S fold out the second. The band
  filters calculate in double precision. Same parameters and sound.
- **0.4.0** - A modern panel: satin graphite, aluminium knobs in coloured
  value arcs (coral, amber and cyan for the three bands), pill switches and
  LED bar meters, with the IndieWave mark. STEREO folds the unit to one row;
  DUAL and M/S fold out the second strip. Same parameters as 0.3.0, so
  sessions open as they were.
- **0.3.0** - First public beta (was Ember during development; hosts list it
  as a new plugin).

### Hinge
- **0.5.0** (test build, not released) - Rendered panel in the quality
  of Crest's. STEREO is one row; DUAL and M/S fold out the second. Same
  parameters and sound.
- **0.4.0** - New panel in the range's look, with the IndieWave mark: sand
  enamel, bakelite knobs with red, blue and olive scales. STEREO folds the
  unit to one row; DUAL and M/S fold out the second. Same switches as before
  underneath, so sessions open in the mode they were saved in.
- **0.3.0** - First public beta. Bit exact on Apple silicon.

### Lacquer
- **0.5.0** (test build, not released) - Rendered panels in the
  quality of Crest's, in Classic White and Lacquer Black. The filters and the
  output transformer calculate in double precision. Same parameters and sound.
- **0.4.0** - The panel folds: STEREO is one channel over the centre bar,
  DUAL and M/S fold the second out below. New mid/side mode (off in every
  earlier session, which sound as they did). The IndieWave mark in the bar;
  the band and switch symbols and both finishes stay.
- **0.3.0** - First public beta, with the Classic White and Lacquer Black
  finishes.

### Tide
- **0.4.0** (test build, not released) - Rendered panel in the quality
  of Crest's. Same parameters and sound.
- **0.3.0** - First public beta.

### Anchor
- **0.4.0** (test build, not released) - Rendered panel in the quality
  of Crest's. THD and the RED output share Beacon's tube and transformer models:
  grid current that shifts the bias when driven hard, and hysteresis in the
  iron. Sessions from before keep the sound they were made with until moved
  over with UPDATE SOUND under the panel.
  The gain reduction meter holds its reading between the host's
  blocks, so it no longer jumps back to rest for a frame when the host
  processes in large blocks. Switching IRON leaves the make up knob where
  it is: the stage switched to takes the value the knob showed.
- **0.3.0** - First public beta. A VCA bus compressor beside Beacon, in the
  same black panel, after the hardware's manual: stepped ratio, eight attack
  and eight release positions with AUTO, sidechain high passes and tilts, an
  external key, THD on the wet path, mix, mute, and the RED/GREEN output
  with a make up for each.

### Lantern
- **0.4.0** (test build, not released) - Rendered panel in the quality
  of Crest's. THD and the RED output share Beacon's tube and transformer models:
  grid current that shifts the bias when driven hard, and hysteresis in the
  iron. Sessions from before keep the sound they were made with until moved
  over with UPDATE SOUND under the panel. The high and low pass fade in and out
  instead of clicking.
  The meters hold their reading between the host's blocks.
  Switching IRON leaves the output knob where it is: the stage switched to
  takes the value the knob showed.
- **0.3.0** - First public beta. A four band passive tube equaliser beside
  Beacon, after the hardware's manual: twelve positions a band with Q and
  bell or shelf on every band, proportional or constant Q, 5 or 15 dB gain
  modes, band focus listen, active high and low pass after the passive
  section, THD ahead of it, mute, and the RED/GREEN output with a level for
  each, with the response drawn in the centre.

### Nazaré
- **In development** - A large format analog console: six console models
  fitted to reference measurements (`plugins/nazare/dsp`), its rendered
  panel (`plugins/nazare/art`) and the concept page (`plugins/nazare/docs`).
  There is no plugin build yet; plugin code `Nzre` and bundle id
  `audio.indiewave.nazare` are reserved for it.
