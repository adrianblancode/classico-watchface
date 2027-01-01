# Classico 1.0 · Pebble Appstore

Use the [Pebble Developer Dashboard](https://developer.repebble.com/dashboard) with the files in this folder. Unzip the package first.

| Listing field | Value |
|---|---|
| App name | Classico |
| Developer | Adrian Blanco |
| Type | Watchface |
| Version | 1.0.0 |
| Build | Classico.pbw |
| Description | [description.txt](description.txt) |
| Release notes | [release-notes.txt](release-notes.txt) |

## Before submission

- Confirm that you have permission to distribute the third-party logos used in the build and artwork, including CASIO, Pebble and WR. The logo setting only changes what appears on the watch. It leaves the assets in the package. See [Pebble’s developer agreement guidance](https://developer.repebble.com/legal/).
- The banner layouts use product frames from Pebble’s [Round 2 and Time 2 page](https://repebble.com/watch) and [2 Duo page](https://repebble.com/products/pebble-2-duo). Confirm reuse permission for these images before uploading the optional banners. The native screenshots contain no product frames.
- Verify the dashboard’s public developer name. Website and source links are optional. Leave them empty unless you have a public page you want to share.
- Check that the dashboard accepts the UUID and release version. Use the existing listing for an update. Each new release needs a new version.
- Preview the build on your own watch before going live. The screenshots come from the Pebble emulators.

## Upload

1. Choose **New** for a first release and upload Classico.pbw. The three platforms share this single file.
2. Enter the app name and paste the two text files into their respective fields. Watchfaces need no category or separate icon.
3. For each platform, upload its header.png as the banner. Add its unframed screenshots in number order with 01-classic first.

| Watch | Platform folder | Banner | Screenshots |
|---|---|---|---|
| Pebble Round 2 | [gabbro](gabbro/) | 720 × 320 | 5 at 260 × 260 |
| Pebble Time 2 | [emery](emery/) | 720 × 320 | 5 at 200 × 228 |
| Pebble 2 Duo | [flint](flint/) | 720 × 320 | 3 at 144 × 168 |

4. Check the visibility before submitting. Choose Listed for a public launch or Unlisted for a link-only test. Submission can go live immediately.

[Image and listing requirements](https://developer.repebble.com/guides/appstore-publishing/preparing-a-submission/) · [Dashboard instructions](https://developer.repebble.com/guides/appstore-publishing/publishing-an-app/)
