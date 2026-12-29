# brlaser-halftone

brlaser-halftone (formerly brlaser-screen) is a CUPS driver for Brother
monochrome laser printers, fax machines and multifunction devices on macOS. It
is a fork of
[brlaser](https://github.com/Owl-Maintain/brlaser.git) by Peter De Wachter, which
provides the `rastertobrlaser` filter: it converts CUPS raster data into
Brother's page description language and sends it to the printer.

What brlaser-halftone adds:

- **Proper Gray-scale/Halftoning in the filter.** The PPDs request an 8-bit grayscale raster and
  the filter converts it to 1 bit itself, with the halftone tables (LUTs) of
  Brother's original macOS drivers, instead of relying on the dithering of the
  macOS `cgpdftoraster` filter, which produces very poor, and way too dark results.
  Graphics and Text halftones, resolutions up to HQ 1200 and the 300x600 dpi
  mode of the newer models follow the original drivers.
- **Many models.** [SUPPORTED-MODELS.md](SUPPORTED-MODELS.md) lists all
  supported models. The PPDs, options and print data were checked against
  Brother's original macOS filters (see [Status](#status-and-limits)).
- A macOS installer package, and scripts that take Brother's LUT files out of
  Brother's own driver packages on your computer.
- 100% vibe-coded, using a test harness that compared 10000s of print jobs created by the original (macOS/Intel) Brother drivers, adjusting code until the drivers provided here have feature parity and create identical output.

## Platform

brlaser-halftone is built for macOS (Apple Silicon, macOS 12 or later) and
tested only there. The build scripts, the installer, the LUT extraction and
parts of the test suite use macOS tools and paths. Whether it builds or works
on other operating systems is unknown and unsupported.

## Status and limits

The evidence for every model is a comparison of the print data that Brother's
original driver and brlaser-halftone produce for the same input. **None of the
printers except the DCP-7055W has been tested physically with this driver yet.**

Not supported for any model (features of the original driver):

- Skipping blank pages
- Custom page sizes

Not supported at all: the printers of Brother's `rastertobrother730` and
`mode9` filters.

Some models also lack individual options of their original driver, such as
Send Fax or Sleep Time. [SUPPORTED-MODELS.md](SUPPORTED-MODELS.md) lists the
limits per model.

## Halftone tables (LUTs)

The filter needs Brother's LUT files. They are not part of this repository.
[scripts/lut-extraction/](scripts/lut-extraction/README.md) contains a script
that extracts all of them (88 files) from the two Brother driver packages
(`Brother_PrinterDrivers_MonochromeLaser_1_0_0.dmg` and `..._1_5_0.dmg`) on
your own computer; see its README for the download links. A job for which a
LUT file is missing fails with an error that names the file.

The package installs the filter's LUT directory as
`/Library/Printers/brlaser-halftone/lut`. For a source build the directory is
set with `-DBRLASER_LUT_DIR=/absolute/path` at configure time. The files must be
readable by the CUPS filter. To look at a LUT, run
`python3 tools/lut-to-png.py /path/to/lut.bin thresholds.png`.

## Building and testing

Requirements on macOS:

- Xcode Command Line Tools (`xcode-select --install`): the C++11 compiler, the
  CUPS headers and tools (`cups-config`, `ppdc`, `cupstestppd`, the
  `cgpdftoraster` filter used by the tests) and the packaging tools
  (`codesign`, `pkgbuild`, `productbuild`, `productsign`, `lipo`, `xcrun`).
- [CMake](https://cmake.org) 3.10 or later, for example `brew install cmake`.
- Python 3, for the model list check and the LUT image test. The Command Line
  Tools include it; the tests that need it are skipped if it is missing.
- For the LUT extraction: Bash and the standard tools (`find`, `dd`, `tr`,
  `cmp`, `cp`, `head`, `cut`, `grep`, `shasum`) and `hdiutil` and `pkgutil`
  (both part of macOS), or `7z` (for example from Homebrew) instead.

```sh
cmake -S . -B build
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

The tests cover the BR encoder, the dithering, the PPDs (compiled with `ppdc`
and run through `cgpdftoraster` and the filter) and the list of supported
models.

`cmake --install build` installs the filter under the CUPS directories. The
filter name, the driver template name and the default LUT directory are those
of brlaser, so a source install can replace an existing brlaser installation;
review your installation and printer queues first. The installer package below
installs separately.

## Building the installer package

```sh
./scripts/build-pkg.sh [--output /path/to/name.pkg] [--unsigned]
```

[build-brlaser.sh](scripts/build-brlaser.sh) builds the filter for arm64 from
the local source tree (no download) and stages the payload;
[test-brlaser.sh](scripts/test-brlaser.sh) runs the tests and checks the staged
PPDs. The result is `dist/brlaser-halftone-<version>.pkg` (replacing an existing
file), and the uncompressed PPDs are left in `build/ppd/`. The package installs
the filter, an empty `lut` directory, the LUT extraction script
(`share/lut-extraction/`), `SUPPORTED-MODELS.md`, `COPYING` and `COPYRIGHT.md`
under `/Library/Printers/brlaser-halftone`, the PPDs under
`/Library/Printers/PPDs/Contents/Resources`, and the corresponding source
archive. Existing queues and other drivers are not changed.

**LUTs in the package.** The standard package does not contain Brother's
tables. After installing it, extract them with the installed script:

```sh
sudo /Library/Printers/brlaser-halftone/share/lut-extraction/extract-luts.sh \
    ~/Downloads/Brother_PrinterDrivers_MonochromeLaser_1_0_0.dmg \
    ~/Downloads/Brother_PrinterDrivers_MonochromeLaser_1_5_0.dmg
```

To build a package for your own use that already contains the tables, give
`--with-luts` and the two Brother driver packages:

```sh
./scripts/build-pkg.sh --with-luts \
    ~/Downloads/Brother_PrinterDrivers_MonochromeLaser_1_0_0.dmg \
    ~/Downloads/Brother_PrinterDrivers_MonochromeLaser_1_5_0.dmg
```

The build stops if a family cannot be extracted. Such a package contains
Brother's tables: do not distribute it.

After the installation, add the printer in Printers & Scanners and choose the
brlaser-halftone driver (Use: Select Software). Existing queues keep their own
copy of the PPD and have to be re-added to use a newer one.

## Signing and notarization

The build looks for valid signing identities in your Keychain:
**Developer ID Application** for the filter and **Developer ID Installer** for
the package. If there is more than one of either type, set
`CODESIGN_IDENTITY` and `INSTALLER_SIGN_IDENTITY` to the intended identities.
Without an Application identity the filter is ad-hoc signed; without an
Installer identity the package is unsigned. No Apple Developer account is
needed for local builds. `--unsigned` skips the Keychain discovery, ignores
both variables and does not contact Apple.

For a notarized release, install both Developer ID identities and store the
credentials of an Apple Developer account in a Keychain profile named
`notary`:

```sh
xcrun notarytool store-credentials notary
```

When the profile exists, the build submits the signed package to Apple, waits
for acceptance, staples the ticket and verifies the result with Gatekeeper
before publishing the package; a rejection stops the build. If the profile is
not available, the build warns and produces a signed but not notarized
package.

## Copyright and license

brlaser-halftone is a fork of brlaser by Peter De Wachter and the brlaser
contributors, extended by Markus Dobel with the assistance of GitHub Copilot.
It is free software under the GNU General Public License, version 2 or later
(see [COPYING](COPYING)). See [COPYRIGHT.md](COPYRIGHT.md) for the authors, the
third-party code and the notice about Brother.
