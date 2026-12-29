#!/usr/bin/env python3
# This file is part of the brlaser printer driver.
#
# brlaser is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation, either version 2 of the License, or
# (at your option) any later version.
#
# brlaser is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with brlaser.  If not, see <http://www.gnu.org/licenses/>.
"""Write SUPPORTED-MODELS.md from supported-models.csv.

Usage: generate-supported-models.py [--check] [--models]

supported-models.csv has one row per supported model: the model name as in the
PPD, the number of the original rastertobrother filter and the options of the
original driver that the model does not offer (ids separated by ";", see
FOOTNOTES; empty for full support). The script rewrites SUPPORTED-MODELS.md
completely.

  --check   write nothing; fail if SUPPORTED-MODELS.md is not what the CSV
            produces, if the CSV names an unknown option or lists a model
            that has no ModelName in brlaser.drv.in or brlaser-models/
  --models  with --check: also fail for a model in those files that is not
            in the CSV
"""
import csv
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CSV_FILE = ROOT / "supported-models.csv"
OUT = ROOT / "SUPPORTED-MODELS.md"
FIELDS = ("model", "filter", "missing")

LABELS = {"send-fax": "Send Fax", "sleep-time": "Sleep Time",
          "hq-duplex": "HQ 1200 two-sided printing"}

# Footnote id -> text; the table links to them, they are written after it.
FOOTNOTES = {
    "send-fax": (
        "**Send Fax** (`BROutput`): the original driver of fax and multifunction models "
        "offers *Send Fax* next to *Off* in the print dialog. With it the document is not "
        "printed but sent as a fax by the machine, and the filter then requests a 200 dpi "
        "1-bit raster, the resolution of the fax path. brlaser-screen only prints: the "
        "option is not offered, so faxing from the macOS print dialog is not possible "
        "(faxing at the machine itself is not affected). Not implemented yet."),
    "sleep-time": (
        "**Sleep Time** (`BRSleepTime`): the original driver of these models offers "
        "*Printer Default* or a number of minutes (the range depends on the filter, between "
        "0 and 210) after which the printer goes to sleep, and sends it with the job "
        "(`@PJL SET AUTOSLEEP` and `TIMEOUTSLEEP`). brlaser-screen does not offer the "
        "option, so the printer keeps its own sleep setting; printing is not affected. "
        "Not implemented yet."),
    "hq-duplex": (
        "**HQ 1200 with two-sided printing**: for the HL-2240D the original filter, which "
        "has the model name built in, sends the back side of each sheet first and adds "
        "`@PJL SET DXBACKSIDEFIRSTSENDMODE = ON` and `@PJL SET PCLCONPULSORYFFIGNOREMODE = ON` "
        "(probably because of the small printer memory). brlaser-screen does not do this, so "
        "its PPD does not allow *HQ 1200* together with *Two-Sided Printing*; every other "
        "combination prints identically to the original."),
}

HEADER = """# Supported models

Every model that brlaser-screen offers ({total} models), with the filter of
Brother's original driver that prints it and the support status. The
brlaser-screen filter produces the same print data as the original filter for
every model (compared on captured printer jobs; no printer was used), so the
filter name tells which original driver a model is equivalent to.

Support status:

- **Full**: the model offers every option of its original PPD.
- Otherwise the options of the original that the model does not offer are
  named; each links to a footnote at the end of this file that explains the
  feature. They are not implemented in brlaser-screen yet.

Not supported for any model: custom page sizes and skipping blank pages. The
original filters of the 730 (53 models) and mode9 (1 model) families are not
supported, so their models are not offered.

Brother's LUT files are needed at run time for every model, see the README.
This table is generated from `supported-models.csv` by
`scripts/generate-supported-models.py`; do not edit it by hand.

| Model | Original filter | Support status |
| --- | --- | --- |
"""


def read_rows(path=CSV_FILE):
    with path.open(newline="") as f:
        return [{"model": r["model"], "filter": r["filter"],
                 "missing": [m for m in r["missing"].split(";") if m]}
                for r in csv.DictReader(f)]


def write_rows(rows, path=CSV_FILE):
    """rows: dicts with model, filter and missing (a list of ids); sorted by model."""
    with path.open("w", newline="") as f:
        writer = csv.writer(f, lineterminator="\n")
        writer.writerow(FIELDS)
        for r in sorted(rows, key=lambda r: r["model"].lower()):
            writer.writerow((r["model"], r["filter"], ";".join(r["missing"])))


def render(rows):
    rows = sorted(rows, key=lambda r: r["model"].lower())
    used = []
    lines = []
    for r in rows:
        for m in r["missing"]:
            if m not in FOOTNOTES:
                raise SystemExit(f"{r['model']}: unknown missing option '{m}' "
                                 "(add its text to FOOTNOTES and LABELS)")
            if m not in used:
                used.append(m)
        status = "Full" if not r["missing"] else "Without " + ", ".join(
            f"{LABELS[m]}[^{m}]" for m in r["missing"])
        lines.append(f"| {r['model']} | `rastertobrother{r['filter']}` | {status} |\n")
    text = HEADER.format(total=len(rows)) + "".join(lines)
    notes = [f"[^{k}]: {FOOTNOTES[k]}" for k in FOOTNOTES if k in used]
    return text + "\n" + "\n\n".join(notes) + "\n"


def model_names():
    """The ModelName of every model block of the driver files."""
    names = []
    for path in [ROOT / "brlaser.drv.in", *sorted((ROOT / "brlaser-models").glob("*.drv.in"))]:
        names += re.findall(r'^\s*ModelName "([^"]+)"', path.read_text(), re.M)
    return names


def check(all_models):
    problems = []
    rows = read_rows()
    listed = [r["model"] for r in rows]
    if len(set(listed)) != len(listed):
        problems.append("supported-models.csv lists a model twice")
    try:
        expected = render(rows)
    except SystemExit as error:
        return [str(error)]
    if not OUT.exists() or OUT.read_text() != expected:
        problems.append("SUPPORTED-MODELS.md is not what supported-models.csv produces; "
                        "run scripts/generate-supported-models.py")
    names = set(model_names())
    problems += [f"{m}: in supported-models.csv but has no ModelName in the driver files"
                 for m in listed if m not in names]
    if all_models:
        problems += [f"{m}: ModelName in the driver files but not in supported-models.csv"
                     for m in sorted(names - set(listed))]
    return problems


def main():
    args = sys.argv[1:]
    if set(args) - {"--check", "--models"} or ("--models" in args and "--check" not in args):
        sys.exit(__doc__)
    if "--check" in args:
        problems = check("--models" in args)
        if problems:
            print("\n".join(problems), file=sys.stderr)
            return 1
        return 0
    rows = read_rows()
    OUT.write_text(render(rows))
    print(f"{len(rows)} models written to {OUT}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
