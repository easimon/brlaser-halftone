# brlaser-lut

This is a local fork of the open-source brlaser CUPS driver, focused on the
Brother DCP-7055W monochrome laser printer. It currently generates a PPD only
for that model. The ppdc driver template and shared filter architecture remain
in place so other models can be added later. See
[modelfamilies.md](modelfamilies.md) for the original brlaser model and LUT
mappings.

The internal filter name, driver template name and default LUT directory remain
those of brlaser. Installing this fork can therefore replace an existing brlaser
installation; review your installation and printer queue before installing.

## Grayscale halftoning

The DCP-7055W PPD requests 8-bit grayscale and offers **Halftoning: Graphics**
(default) and **Text**, corresponding to CUPS job options
`brlaserDither=graphics` and `brlaserDither=text`. The filter also accepts
existing 1-bit raster input.

The original LUT files are not included. Supply these files separately:

| Resolution | Graphics | Text |
|---|---|---|
| 300 dpi | `0300-G09.bin` | `0300-T09.bin` |
| 600 dpi | `0600-G09.bin` | `0600-T09.bin` |
| HQ1200 | `HQ1200-G09.bin` | `HQ1200-T09.bin` |

Place the files in `/Library/Printers/Gutenprint/share/brlaser/lut` on macOS, or
`<CUPS data directory>/brlaser/lut` on other systems. The directory can be
changed at build time with `-DBRLASER_LUT_DIR=/absolute/path`. Files must be
readable by the CUPS filter. Missing or malformed files cause a print error;
the filter cannot fall back to 1-bit input after CUPS has produced an 8-bit
raster.

The PPD passes the Graphics and Text LUT basenames in `cupsString0` and
`cupsString1`, respectively. To visualize a LUT, run
`python3 tools/lut-to-png.py /path/to/lut.bin thresholds.png`. The PNG contains
one grayscale pixel per threshold, with dimensions read from the LUT. The
output file must not already exist. Interpretation of non-square LUT dimensions
has not been verified against an original LUT.

The DCP-7055W 600-dpi modes have been compared against the original filter for
all gray levels; its HQ Graphics mode has been compared on one test page.
Update existing printer queues to the new PPD when upgrading from an earlier
LUT-enabled PPD, and remove old blue-noise settings.

## Building and testing

Install CMake, a C++11 compiler and the CUPS development headers. On macOS,
Xcode Command Line Tools provide the compiler and CUPS tools.

```sh
cmake -S . -B build
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Install with `cmake --install build` using appropriate privileges. You may need
to restart CUPS and refresh the printer queue afterward.

## macOS installer package

On Apple Silicon macOS, with Xcode Command Line Tools and CMake installed:

```sh
./scripts/build-pkg.sh
# Or include the separately obtained LUTs:
./scripts/build-pkg.sh --lut-dir /path/to/luts
```

The package builder calls [build-brlaser.sh](scripts/build-brlaser.sh) to build the
current source and stage the driver payload, then calls
[test-brlaser.sh](scripts/test-brlaser.sh) to run CTest and check the staged PPDs before creating
`dist/brlaser-lut-<version>.pkg`. Use `--output /path/to/name.pkg` to choose
another output; an existing file is never overwritten. The package targets
Apple Silicon and macOS 12 or later. It includes the corresponding source and
license, but includes LUTs only when explicitly supplied with `--lut-dir`.
That directory must contain all LUTs referenced by the generated PPDs.
The [installer resources](installer/) provide the welcome and conclusion pages.

The package installs its filter and LUTs under `/Library/Printers/brlaser-lut`
and its PPDs under `/Library/Printers/PPDs/Contents/Resources`. This is separate
from the ordinary brlaser installation and does not change existing queues or
remove other drivers. After installation, add a printer in Printers & Scanners
and select the brlaser-lut PPD; update existing queues manually if desired.
Without `--lut-dir`, place the six LUT files listed above in
`/Library/Printers/brlaser-lut/lut` with permissions readable by CUPS before
printing.

The build automatically looks for valid signing identities in your Keychain:
**Developer ID Application** for the filter and **Developer ID Installer** for
the package. If more than one of either type is available, set
`CODESIGN_IDENTITY` and `INSTALLER_SIGN_IDENTITY` to select the intended identities.
Without an Application identity the filter is ad-hoc signed; without an Installer
identity the package is unsigned. No Apple Developer account is needed for local
builds. Use `--unsigned` to skip Keychain discovery and ignore both overrides.

For a notarized release, install both Developer ID identities and configure an
`xcrun notarytool` Keychain profile named `notary`. When that profile is
available, the build submits the signed package to Apple, waits for acceptance,
staples the ticket, and verifies the result with Gatekeeper before publishing
the package. If the profile is unavailable, the build warns and produces a
signed but unnotarized package. `--unsigned` does not contact Apple's notary
service.

## Copyright and license

Copyright 2013 Peter De Wachter.

brlaser is free software: you can redistribute it and/or modify it under the
terms of the GNU General Public License, version 2 or later. See [COPYING](COPYING)
for the license.
