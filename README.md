# VNDSk 

A GTK-based VNDS interpreter made for Jailbroken Kindles. This is an early build, with a few key features (like screenshots) coming soon.

NOTE: As of right now VNDSk uses its own save format (`.ksav`). I'm looking into making a conversion tool, but I don't have any saves for the original VNDS. If anyone has any they could provide please email me at monochromewhippoorwill@gmail.com.

## What's New

- A Config window with Startup, Display, Sound and Font menus. Settings are saved in `config.ini`.
- Bluetooth headphones and speakers no longer disconnect after about 20 minutes (see Bluetooth below).
- Separate volume controls for music and sound effects.
- Cleaner sounding `.aac` sound effects.
- Options for the image size and the text box size, and an option to turn images off.
- A choice of fonts, including a novel's own `default.ttf`.

## What is VNDS?

Visual Novel Dual Screen (VNDS) was a visual novel reader for the Nintendo DS that was later ported to various other systems like the PSP or Android Phones. It also refers to the special VNDS format the novels had to be converted to in order for VNDS to play them. ~~Only a few visual novels were ever ported to the VNDS format,~~ as it basically was only one step up from a Choose-Your-Own-Adventure novel, only having basic image and sound support, no animations. You can find out more about it [here](https://github.com/BASLQC/vnds/wiki).

UPDATE: Egg on my face, apparently people are still making ports for it. Somehow in my months of working on this project I hadn't bothered to check the listings on VNDB and only looked at the ones on the original archived page.

It should be noted that, while the original VNDS project has been unmaintained for years, there does exist another modern interpreter in [VNDS-LOVE](https://github.com/ajusa/VNDS-LOVE). This project is in no way trying to step on their toes, and I highly encourage you to check them out if you are interested.

## Requirements

Since this program is a simple GTK application, all you need to get it up-and-running is:

- A Jailbroken Kindle running a kindlepw2 or kindlehf architecture. [See here](https://kindlemodding.org/) for more details on how to do that. (Note that I am not affiliated with the Kindle Modding devs.)
- A way to extract .zip files
- A way to get the files onto your Kindle
- Preferably, a VNDS novel. I can't link any here, but if you're interested in making your own [this](https://web.archive.org/web/20140409063801/http://digital-haze.net/vndswiki/index.php?title=Category:Tutorials) is the resource I used for making VNDSk and the example VN (COMING SOON).

## Installation

1) Choose the .zip file in the releases tab that matches your Kindle's architecture. If you're unsure, check the chart on [this](https://kindlemodding.org/kindle-dev/gtk-tutorial/prerequisites.html) page. For those using kindlehf architecture, see note.

2) Plug your Kindle into your computer and make sure that it is currently in file transfer mode.

3) Unzip the archive, and put the `documents/` and `extensions/` folders in your Kindle's `/mnt/us/` directory (The one with your `documents/` and `audible/` folders).

4) Eject your Kindle from your computer and then unplug it.

5) Open the scriptlet VNDSk that has appeared on your Kindle's home screen.

VNDSk currently *only* has releases for kindlepw2 and kindlehf architectures, as that is all I have to test on. If you have a Kindle running an older firmware, though, and are interested, you can try following the build instructions below. 

NOTE: From what I found when working with my Kindle Colorsoft, there seems to be a later version of the kindlehf architecture that uses gstreamer-1.0 rather than the gstreamer-0.10 that comes with the toolchain. I don't know what versions this entails, though, so if the `*_kindlehf.zip` version fails before startup, please try the `*_kindlehf-gst1.0.zip` version before filing a bug report.

## How to play a Visual Novel in VNDSk

Well, first you have to get or make one, but after you acquire it, you must put it in the `novel/` folder found in the VNDSk directory in `extensions/`. All novels must be of the following format:

```text
<name-of-the-novel>/
├── background/
│   └── (At least one background, either .jpg or .png)
├── (optional) foreground/
│   └── (.jpg or .png)
├── script/
│   └── (At least a main.scr file)
├── (optional) sound/
└── (optional) default.ttf
```
`sound/` holds music (`.mp3`) and sound effects (`.aac` or `.ogg`); see Sound below. `default.ttf` is the novel's own font; see Configuration below.

When you have a novel, select File -> Open VN. This will give you a list of the novels found in the `novel/` folder. Select the one you want and it will begin playing. To progress, tap the text box at the bottom of the screen.

To Quick Save, double-tap the Quick Save button, same for the Quick Load. (Saves are put in each novel's own `save/` folder)

To "ctrl-skip" (aka fast forward), tap and hold the text box. Tap the text box again to make it stop. (It also stops on choices).

If the text seems choppy, toggle Instant Text in the Config menu.

To exit VNDSk, select File -> Quit.

## Configuration

The Config menu has quick toggles for Instant Text and Sound. Everything else is under Config -> Config Menu:

- **Startup Config:** the two Bluetooth options (see Bluetooth below).
- **Display Config:** turn images off, switch the image size between Automatic and Large, and choose whether the text box is Large or fits the width of the image.
- **Sound Config:** set the music and sound effect volumes.
- **Font Config:** pick from the reading fonts installed on your Kindle. "Default" uses the novel's `default.ttf` if it has one, and the system font if it doesn't.

Settings are saved to `config.ini` in the VNDSk directory when you quit with File -> Quit. To go back to the defaults, delete that file while VNDSk is closed.

## Bluetooth

Kindles normally drop a Bluetooth connection after about 20 minutes, even while VNDSk is playing sound. To prevent that, VNDSk raises the Kindle's Bluetooth timeout to about 24 hours when it starts and puts the original value back when you quit. This restarts Bluetooth, so expect a short delay and a brief Bluetooth dropout at startup.

There are two options in Startup Config if you want to change this. Only one can be on at a time:

- **Disable Startup Bluetooth Reset:** VNDSk leaves the timeout alone from the next startup. There is no startup delay, but Bluetooth will probably disconnect while you are reading. Pick this if you don't use Bluetooth.
- **Disable Bluetooth Timeout Kindle-Wide:** keeps the longer timeout even after VNDSk closes. There is no startup delay and no disconnect, but your Kindle may use more battery if you leave a device connected. If you plan to remove VNDSk, turn this off and quit VNDSk first, so that the original timeout is restored.

## Sound

VNDSk supports the same format of mp3 files for music and aac files for sound effects as the original VNDS, that is to say:

- MP3 files (MPEG-1/2/2.5 Layer III), mono or stereo, at any standard sample rate from 8 to 48 kHz are accepted for "Music".
- AAC-LC files in ADTS format (.aac), mono, 22,050 Hz are accepted for "Sound Effects".

It also supports .ogg files that some later "HD" versions of VNDS (like VNDS-LOVE) could use for both music and SFX. Some older versions of VNDS also allowed for `.wav` files for the sfx (as far as I can tell, there's not much documentation), but that is not supported right now.

Keep in mind that bluetooth causes a slight delay in the sound. That, combined with the fact that most classic VNDS novels put the sound call *after* the text and intentionally added some deadspace at the beginning/end to prevent clipping means that you may experience delays up to a full second after the appropriate text appears. It rarely gets that bad in my testing, but keep that in mind.

## Build instructions

(These instructions are intended for Linux systems, though I can't imagine they'll be all that different for Windows)

VNDSk uses the KindleModding wiki's koxtoolchain. To build, please first follow the prereq, toolchain, and SDK setup instructions [here](https://kindlemodding.org/kindle-dev/gtk-tutorial/prerequisites.html). Then run the following commands:

```text
git clone https://github.com/monochromewhippoorwill/VNDSk.git
cd VNDSk
meson setup --cross-file <meson_crosscompile_path> builddir_<target> -Dbuildtype=release
meson compile -C builddir_<target>
```
(Where `<target>` is your kindle architecture and `<meson_crosscompile_path>` is the path given at the end of the SDK setup).

### A note about Font libraries

The build needs `fontconfig` and `pangoft2`.

- **Kindle builds:** the SDKs include both libraries and their `.pc` files, but not fontconfig's headers. Copy the `fontconfig` header folder from your own Linux system (usually `/usr/include/fontconfig`, installed by your distribution's fontconfig development package) to `usr/include/fontconfig` in the toolchain's sysroot.
- **PC builds** (for testing): install your distribution's fontconfig development package, for example `fontconfig-dev` on Alpine or `libfontconfig-dev` on Debian and Ubuntu. `pangoft2` comes with Pango's development files, which GTK 2's already need.

### A note about Sound libraries

Sound needs GStreamer in your toolchain's sysroot, with its headers under `usr/include` and its library under `usr/lib`. AAC decoding (FAAD2) and the other decoders (miniaudio, stb_vorbis) are bundled in the repository and need nothing extra.

- **kindlepw2, and kindlehf on firmware with GStreamer 0.10:** this is the default (`gst` option `0.10`). The sysroot needs the `gstreamer-0.10` headers (plus `libxml2`'s, if missing) and `libgstreamer-0.10.so`. The kindlehf SDK already has the library. For kindlepw2, copy `libgstreamer-0.10.so.0` from a Kindle of that generation into the sysroot's `usr/lib` and add a symlink `libgstreamer-0.10.so` pointing to it. The build already links with `-Wl,--allow-shlib-undefined`, which that copy needs.
- **Newer firmware with GStreamer 1.0:** add `-Dgst=1.0` to the `meson setup` line. The sysroot needs the `gstreamer-1.0` headers, and the cross file's `[properties]` needs a `glib_new` line naming a folder that holds GLib 2.72's `usr/include/glib-2.0` and `usr/lib/arm-linux-gnueabihf/glib-2.0/include`, for example `glib_new = '/home/you/glib272'`.
- **PC builds** (for testing): install `libgstreamer1.0-dev`, plus `gstreamer1.0-plugins-base` and `gstreamer1.0-plugins-good` to hear anything.
- The cross file must define `sys_root` and a `strip` program.

The builder only makes the application and copies of `vnds.ui` and `VNDSk.sh`, to properly make a release .zip, put them in an archive of the following structure:

```text
VNDSk-<release>.zip/
├── extensions/
│   ├── VNDSk/
│   │   ├── novel/
│   │   ├── vndsk (The built application)
│   │   ├── vnds.ui (The copied .ui file)
│   │   └── LICENSE (from source)
└── documents/
    └── VNDSk.sh (The copied .sh file)
```

## Known Limitations

VNDSk is an early build, so a few things are missing or behave differently from the original VNDS:

- **No fade-ins.** Backgrounds and sprites appear instantly. While I would like to add them, it seems dubious on Kindle, as the e-ink screen may not be able to keep up.
- **Backgrounds need to all be the same size.** VNDSk takes the picture size from the first background it finds in `background/`.
- **Labels can't contain `$variables`.** Also, if a `goto` or `jump` points to a label that doesn't exist, VNDSk prints a message and carries on, where the original VNDS ends the script. I don't think there were any novels that relied on either, but that could be a potential failure point.

If something you run into isn't listed here, please let me know (see below).

## Reporting Problems

Email me at monochromewhippoorwill@gmail.com. To help me track it down, please include:

- Your Kindle model and firmware version
- Which release you used (kindlepw2, kindlehf, or kindlehf-gst1.0)
- The name of the novel you were playing
- What was on screen when the problem happened, and what you did just before it
- The `vndsk.log` file found in the `VNDSk/` directory

NOTE: The .log file erases itself on every startup, to save on storage, so please make sure to make a copy to send *as soon as you see unknown behaviour*.

## License

The VNDSk Source can be found at: https://github.com/monochromewhippoorwill/VNDSk

VNDSk is released under the GNU General Public License, version 2 or later (GPL-2.0-or-later). The full text is in the `LICENSE` file.

VNDSk uses GTK 2, which is distributed under its own license (the LGPL).

VNDSk's sound uses these libraries, which are included in the source:

- [miniaudio](https://miniaud.io/) by David Reid, public domain or MIT No Attribution.
- stb_vorbis by Sean Barrett, public domain or MIT.
- [FAAD2](https://github.com/knik0/faad2), released under GPL-2.0-or-later. Code from FAAD2 is copyright (c) Nero AG, www.nero.com. Its license (`COPYING`) is in `subprojects/faad2/`.

GStreamer is used from the Kindle's own system libraries.

Special thanks to [KinAMP](https://github.com/kbarni/KinAMP) by kbarni. No KinAMP code is used in VNDSk, but its approach to, and information about, playing audio on a Kindle (decoding on a thread, feeding a FIFO into GStreamer's `mixersink`, and building against the Kindle's GStreamer 0.10) were invaluable.

VNDSk does not include any commercial or fan-translated novels. Every novel keeps the rights of its original author, and you should only play ones you have the right to use. The example novel, when it's released, will be listed with its own license and credits.

The VNDS format and the original interpreter come from the [VNDS project](https://github.com/BASLQC/vnds/wiki). Thank you to everyone who worked on it.
