# LUT extraction

brlaser-halftone dithers the gray raster itself, with halftone tables (LUTs)
of Brother's original driver. This folder contains scripts that take these
tables out of Brother's driver package on your own computer, so that no LUT
has to be shipped with brlaser-halftone. The scripts are plain Bash and
standard tools.

## Getting the driver packages

Download both macOS driver packages (disk images) from Brother. Together they
contain all tables; each one alone lacks some:

- version 1.5.0: <https://www.brother.de/support/dcp7055w/downloads>
- version 1.0.0: <https://www.brother.de/support/dcp8060/downloads>

The file names are `Brother_PrinterDrivers_MonochromeLaser_1_5_0.dmg` and
`Brother_PrinterDrivers_MonochromeLaser_1_0_0.dmg`. The packages are Brother's
software: keep them to yourself and do not redistribute them.

## Extracting all tables

```sh
cd scripts/lut-extraction
./extract-luts.sh -o /tmp/lut \
    ~/Downloads/Brother_PrinterDrivers_MonochromeLaser_1_0_0.dmg \
    ~/Downloads/Brother_PrinterDrivers_MonochromeLaser_1_5_0.dmg
```

The files are written to the folder given with `-o`. The copy that the
installer puts into `/Library/Printers/brlaser-halftone/share/lut-extraction/`
writes to the LUT directory of the installed driver by default:

```sh
sudo /Library/Printers/brlaser-halftone/share/lut-extraction/extract-luts.sh \
    ~/Downloads/Brother_PrinterDrivers_MonochromeLaser_1_0_0.dmg \
    ~/Downloads/Brother_PrinterDrivers_MonochromeLaser_1_5_0.dmg
```

From a source tree, copy the files to the LUT directory of the filter and make
sure CUPS can read them:

```sh
sudo cp /tmp/lut/*.bin /Library/Printers/brlaser-halftone/lut/
sudo chmod 644 /Library/Printers/brlaser-halftone/lut/*.bin
```

## Checking that it worked

The script prints one line for each of the 12 families, and a summary:

```text
OK      09  Brother_PrinterDrivers_MonochromeLaser_1_0_0.dmg, 6 file(s) in /tmp/lut
...
12 of 12 families extracted into /tmp/lut.
```

- Every family must be `OK` and the exit status must be 0 (`echo $?`). A
  `FAILED` line says why, for example that a family is only in the other
  package.
- With both packages the folder contains 88 files (`ls /tmp/lut | wc -l`).
- The script checks what it extracts (the format of the LUT files, the checksum
  of every built-in table) and refuses a package whose contents it does not
  know, so an `OK` means the files are correct.
