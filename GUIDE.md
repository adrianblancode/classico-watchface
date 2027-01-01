# Classico 1.0

A digital LCD watchface by Adrian Blanco for Pebble Round 2, Time 2 and 2 Duo. All three builds share one install file. The examples below are native emulator captures.

![Round 2 display sizes from Small to XLarge](preview/sizes.png)

Round 2 defaults to [Medium](preview/medium.png). The examples below show the segment and decoration options in Small.

| Off | Faint | Strong |
|---|---|---|
| ![Off](preview/classico.png) | ![Faint](preview/segments-light.png) | ![Strong](preview/segments-dark.png) |

| Pebble logo and 12-hour time | Minimal | Time 2 | 2 Duo |
|---|---|---|---|
| ![12-hour face](preview/pebble-am.png) | ![Without decorations](preview/minimal.png) | ![Time 2](preview/emery.png) | ![Duo](preview/flint.png) |

[Inspect Medium at 3×](preview/medium-3x.png) or [see Thursday at 3×](preview/thursday-3x.png). Each watch pixel occupies a solid 3 × 3 square. The default LCD, frame and small labels use pure black and white.

## Install and configure

1. Connect the watch in the Pebble app on your phone.
2. Transfer `build/Classico.pbw` to the phone and open or share it with Pebble.
3. Start Classico, open its settings in the Pebble app, and tap **Save to watch** after choosing your options. To restore the original settings, use **Reset defaults**, then **Save to watch**.

The [settings page](preview/settings.png) includes a sample preview at 08:42. The watch supplies the actual local time, weekday, date and battery level. Settings are stored on the watch and in the Pebble app. The watchface runs without a phone after setup. Its configuration page and artwork are bundled locally and need no external server.

- On Round 2 and Time 2, **Colors** offers eight presets and a custom palette. The 2 Duo keeps its monochrome design.
- Round 2 offers [four display sizes](preview/sizes.png). [Small](preview/classico.png) uses 188 × 118 pixels, [Medium](preview/medium.png) uses 194 × 122, [Large](preview/large.png) uses 202 × 128 and [XLarge](preview/xlarge.png) uses 216 × 136. Updates preserve saved dimensions. The previous Medium is now Large, and the previous Large is now XLarge. Time 2 and Duo use layouts sized for their rectangular screens.
- When [Timeline Quick View](preview/quick-view.png) covers the LCD, the date, battery and time format label disappear temporarily. The full-size time moves up while the frame and bezel stay fixed. The emulator shows a blank test banner.
- **Logo** offers Casio, Pebble or no logo.
- Show or hide **Button labels**, **Battery bars**, **24H / AM / PM label** and **Water Resist (WR) Logo** independently. Each bar represents 20% of charge, rounded up.
- Follow the watch's time format or choose 12 or 24 hours.
- **Leading zero** is on by default for 24-hour time. Switch it off to display [8:42](preview/no-leading-zero.png) in place of [08:42](preview/classico.png). It also applies when following a watch set to 24-hour time. The 12-hour display, minutes and date are unchanged.
- On Round 2 and Time 2, **Unused digit segments** controls unused strokes in the hour and minute digits. [Off](preview/classico.png) is the default. [Faint](preview/segments-light-3x.png) and [Strong](preview/segments-dark-3x.png) use the same sparse dot pattern with different blends of the LCD and digit colors. The date has no inactive segments.

This is an unofficial design. The button legends and WR badge are decorative and do not indicate a water-resistance rating.

See Pebble's [sideloading guide](https://developer.repebble.com/guides/tools-and-resources/testing-with-the-mobile-app/#sideloading-apps) and [bundled settings page documentation](https://developer.repebble.com/guides/plugins/preview/#settings-pages).

## Color schemes

Black & white is the default. Navy blue pairs a light blue frame with a white LCD. Pale gold and Mint green use black digits on tinted LCDs.

![Black and white, Navy blue, Pale gold and Mint green](preview/colors.png)

Terminal green uses bright green digits on black with a darker green frame. Rose pink pairs a soft pink outer background and black labels with burgundy digits on a white LCD. Silver has a gray outer background and a white LCD. Black & Gold uses white digits on a black LCD with gold accents.

![Terminal green, Rose pink, Silver and Black & Gold](preview/more-colors.png)

The [lighting comparison](preview/lighting.png) shows all eight presets using the [Pebble Color Optimizer](https://czmanix.github.io/pebble-color-optimizer/) room, sunlight and backlight palettes. These are simulations for Pebble Time. Colors on a Round 2 or Time 2 may differ. Saved colors stay intact after an update. If a previous preset appears as Custom, select its name again and save to use the revised palette.

### Custom colors

Choose **Colors → Custom**, select a watch area, then tap a swatch in the [color editor](preview/color-picker.png). The preview updates immediately.

- **Bezel** fills the area outside the LCD.
- **Labels** colors the logo, button labels and entire WATER WR RESIST badge.
- **Frame** colors the LCD outline and horizontal lines.
- **LCD** fills the area behind the time.
- **Digits** colors the digits, weekday, battery bars and time format label.

The editor warns about low contrast and requires different colors for the LCD background and time. Tap **Save to watch** to keep the current palette. Choosing Black & white restores the original colors without changing your other options.

## Appstore

The [publishing folder](store/README.md) contains the listing copy, banners and native screenshots. The install file is generated as `build/Classico.pbw`.

## Build and preview

Tested with Pebble SDK 4.44 and pebble-tool 5.5.1. The rendered artwork is checked in.

```sh
pebble build
pebble install --emulator gabbro
pebble emu-app-config --emulator gabbro --uuid 14101f56-6c26-4d8a-8c6f-2677a57ccbcd
```

Use `emery` for Time 2 and `flint` for 2 Duo. The build produces `build/Classico.pbw` for sharing and keeps the SDK's directory-named bundle for the CLI. It embeds [the Medium screenshot](preview/medium.png) in the bundle's `images.screenshot` field for the Pebble app. Update that capture when the default face changes. Open `build/settings.html` in a browser to preview options without sending changes to a watch.

## Edit the design

[layouts.json](src/layouts.json) defines the display geometry. The build supplies it to the [watch code](src/c/main.c) and [settings preview](src/settings.html). [PebbleKit JS](src/pkjs/index.js) relays settings to the watch. The [SVG](resources/classico.svg) contains the logos, printed legends and the native-size segment shapes. Keep its sprite coordinates in sync with both renderers.

After editing the SVG, regenerate the PNG before rebuilding. This step uses Node and resvg. All lettering is outlined.

```sh
npm install --no-save --package-lock=false --ignore-scripts @resvg/resvg-js@2.6.2
node -e 'const fs = require("node:fs"), { Resvg } = require("@resvg/resvg-js"); fs.writeFileSync("resources/classico.png", new Resvg(fs.readFileSync("resources/classico.svg")).render().asPng())'
pebble build
```
