# brlaser model LUT mappings

Snapshot of all 102 model definitions in the source brlaser driver before
the DCP-7055W-only reduction, including its two generic test drivers.
Only DCP-7055W, DCP-7070DW and HL-2280DW are currently exposed by this fork.
The mappings below are PPD settings, not proof of printer compatibility or LUT
availability.

Each pair is Graphics then Text. `-` means the resolution was not offered;
`1-bit (no LUT mapped)` means brlaser requested 1-bit raster data and had
no LUT mapping, not that no Brother LUT exists. The test drivers additionally
offered 1200 dpi and 2400x600 dpi in 1-bit mode. LUT files are not included.
Except for DCP-7055W 600-dpi modes and one HQ Graphics page, assignments were
inferred from original filter references and have not been verified.

| Model | 300 dpi | 600 dpi | HQ1200 |
| --- | --- | --- | --- |
| Test Driver | 1-bit (no LUT mapped) | 1-bit (no LUT mapped) | 1-bit (no LUT mapped) |
| Test Driver Duplex | 1-bit (no LUT mapped) | 1-bit (no LUT mapped) | 1-bit (no LUT mapped) |
| DCP-1510 series | `0300-G12.bin`, `0300-T12.bin` | `0600-G12.bin`, `0600-T12.bin` | `HQ1200-G12.bin`, `HQ1200-T12.bin` |
| DCP-1600 series | - | `0600-G12.bin`, `0600-T12.bin` | `HQ1200-G12.bin`, `HQ1200-T12.bin` |
| DCP-1610W series | - | `0600-G12.bin`, `0600-T12.bin` | `HQ1200-G12.bin`, `HQ1200-T12.bin` |
| DCP-7010 | - | 1-bit (no LUT mapped) | 1-bit (no LUT mapped) |
| DCP-7020 | 1-bit (no LUT mapped) | 1-bit (no LUT mapped) | 1-bit (no LUT mapped) |
| DCP-7030 | 1-bit (no LUT mapped) | 1-bit (no LUT mapped) | 1-bit (no LUT mapped) |
| DCP-7040 | 1-bit (no LUT mapped) | 1-bit (no LUT mapped) | 1-bit (no LUT mapped) |
| DCP-7055 | `0300-G09.bin`, `0300-T09.bin` | `0600-G09.bin`, `0600-T09.bin` | `HQ1200-G09.bin`, `HQ1200-T09.bin` |
| DCP-7055W | `0300-G09.bin`, `0300-T09.bin` | `0600-G09.bin`, `0600-T09.bin` | `HQ1200-G09.bin`, `HQ1200-T09.bin` |
| DCP-7060D | - | `0600-G09.bin`, `0600-T09.bin` | `HQ1200-G09.bin`, `HQ1200-T09.bin` |
| DCP-7065DN | - | `0600-G09.bin`, `0600-T09.bin` | `HQ1200-G09.bin`, `HQ1200-T09.bin` |
| DCP-7070DW | - | `0600-G09.bin`, `0600-T09.bin` | `HQ1200-G09.bin`, `HQ1200-T09.bin` |
| DCP-7080 | - | `0600-G13.bin`, `0600-T13.bin` | `HQ1200-G13.bin`, `HQ1200-T13.bin` |
| DCP-7080D | - | `0600-G13.bin`, `0600-T13.bin` | `HQ1200-G13.bin`, `HQ1200-T13.bin` |
| DCP-8065DN | - | 1-bit (no LUT mapped) | 1-bit (no LUT mapped) |
| DCP-B7500D series | - | `0600-G17.bin`, `0600-T17.bin` | `HQ1200-G17.bin`, `HQ1200-T17.bin` |
| DCP-L2500D series | - | `0600-G13.bin`, `0600-T13.bin` | `HQ1200-G13.bin`, `HQ1200-T13.bin` |
| DCP-L2510D series | - | `0600-G17.bin`, `0600-T17.bin` | `HQ1200-G17.bin`, `HQ1200-T17.bin` |
| DCP-L2520D series | - | `0600-G13.bin`, `0600-T13.bin` | `HQ1200-G13.bin`, `HQ1200-T13.bin` |
| DCP-L2520DW series | - | `0600-G13.bin`, `0600-T13.bin` | `HQ1200-G13.bin`, `HQ1200-T13.bin` |
| DCP-L2537DW | - | `0600-G17.bin`, `0600-T17.bin` | `HQ1200-G17.bin`, `HQ1200-T17.bin` |
| DCP-L2540DW series | - | `0600-G13.bin`, `0600-T13.bin` | `HQ1200-G13.bin`, `HQ1200-T13.bin` |
| DCP-L2550DW series | - | `0600-G17.bin`, `0600-T17.bin` | `HQ1200-G17.bin`, `HQ1200-T17.bin` |
| DCP-L2560DW series | - | `0600-G13.bin`, `0600-T13.bin` | `HQ1200-G13.bin`, `HQ1200-T13.bin` |
| FAX-2820 | 1-bit (no LUT mapped) | 1-bit (no LUT mapped) | 1-bit (no LUT mapped) |
| FAX-2840 | - | `0600-G09.bin`, `0600-T09.bin` | `HQ1200-G09.bin`, `HQ1200-T09.bin` |
| HL-1110 series | `0300-G12.bin`, `0300-T12.bin` | `0600-G12.bin`, `0600-T12.bin` | `HQ1200-G12.bin`, `HQ1200-T12.bin` |
| HL-1200 series | - | `0600-G12.bin`, `0600-T12.bin` | `HQ1200-G12.bin`, `HQ1200-T12.bin` |
| HL-1210W series | - | `0600-G12.bin`, `0600-T12.bin` | `HQ1200-G12.bin`, `HQ1200-T12.bin` |
| HL-1430 series | - | 1-bit (no LUT mapped) | 1-bit (no LUT mapped) |
| HL-2030 series | - | 1-bit (no LUT mapped) | 1-bit (no LUT mapped) |
| HL-2130 series | - | `0600-G09.bin`, `0600-T09.bin` | `HQ1200-G09.bin`, `HQ1200-T09.bin` |
| HL-2140 series | - | 1-bit (no LUT mapped) | 1-bit (no LUT mapped) |
| HL-2150N | - | 1-bit (no LUT mapped) | 1-bit (no LUT mapped) |
| HL-2220 series | - | `0600-G09.bin`, `0600-T09.bin` | `HQ1200-G09.bin`, `HQ1200-T09.bin` |
| HL-2230 series | - | `0600-G09.bin`, `0600-T09.bin` | `HQ1200-G09.bin`, `HQ1200-T09.bin` |
| HL-2240 series | - | `0600-G09.bin`, `0600-T09.bin` | `HQ1200-G09.bin`, `HQ1200-T09.bin` |
| HL-2240D series | - | `0600-G09.bin`, `0600-T09.bin` | `HQ1200-G09.bin`, `HQ1200-T09.bin` |
| HL-2250DN series | - | `0600-G09.bin`, `0600-T09.bin` | `HQ1200-G09.bin`, `HQ1200-T09.bin` |
| HL-2260 | - | `0600-G13.bin`, `0600-T13.bin` | `HQ1200-G13.bin`, `HQ1200-T13.bin` |
| HL-2260D | - | `0600-G13.bin`, `0600-T13.bin` | `HQ1200-G13.bin`, `HQ1200-T13.bin` |
| HL-2270DW series | `0300-G09.bin`, `0300-T09.bin` | `0600-G09.bin`, `0600-T09.bin` | `HQ1200-G09.bin`, `HQ1200-T09.bin` |
| HL-2280DW | - | `0600-G09.bin`, `0600-T09.bin` | `HQ1200-G09.bin`, `HQ1200-T09.bin` |
| HL-5030 series | - | 1-bit (no LUT mapped) | 1-bit (no LUT mapped) |
| HL-5040 series | - | 1-bit (no LUT mapped) | 1-bit (no LUT mapped) |
| HL-5140 series | - | 1-bit (no LUT mapped) | 1-bit (no LUT mapped) |
| HL-5250DN series | - | 1-bit (no LUT mapped) | 1-bit (no LUT mapped) |
| HL-5350DN series | - | 1-bit (no LUT mapped) | 1-bit (no LUT mapped) |
| HL-5370DW series | 1-bit (no LUT mapped) | 1-bit (no LUT mapped) | 1-bit (no LUT mapped) |
| HL-5450DN series | - | `0600-G11.bin`, `0600-T11.bin` | `HQ1200-G11.bin`, `HQ1200-T11.bin` |
| HL-L1232W | - | 1-bit (no LUT mapped) | 1-bit (no LUT mapped) |
| HL-L2300D series | - | `0600-G13.bin`, `0600-T13.bin` | `HQ1200-G13.bin`, `HQ1200-T13.bin` |
| HL-L2305 series | - | `0600-G13.bin`, `0600-T13.bin` | `HQ1200-G13.bin`, `HQ1200-T13.bin` |
| HL-L2310D series | - | `0600-G17.bin`, `0600-T17.bin` | `HQ1200-G17.bin`, `HQ1200-T17.bin` |
| HL-L2320D series | - | `0600-G13.bin`, `0600-T13.bin` | `HQ1200-G13.bin`, `HQ1200-T13.bin` |
| HL-L2325DW | `0300-G17.bin`, `0300-T17.bin` | `0600-G17.bin`, `0600-T17.bin` | `HQ1200-G17.bin`, `HQ1200-T17.bin` |
| HL-L2335D series | - | `0600-G17.bin`, `0600-T17.bin` | `HQ1200-G17.bin`, `HQ1200-T17.bin` |
| HL-L2340D series | - | `0600-G13.bin`, `0600-T13.bin` | `HQ1200-G13.bin`, `HQ1200-T13.bin` |
| HL-L2350DW series | - | `0600-G17.bin`, `0600-T17.bin` | `HQ1200-G17.bin`, `HQ1200-T17.bin` |
| HL-L2360D series | - | `0600-G13.bin`, `0600-T13.bin` | `HQ1200-G13.bin`, `HQ1200-T13.bin` |
| HL-L2370DN series | - | `0600-G17.bin`, `0600-T17.bin` | `HQ1200-G17.bin`, `HQ1200-T17.bin` |
| HL-L2375DW series | - | `0600-G17.bin`, `0600-T17.bin` | `HQ1200-G17.bin`, `HQ1200-T17.bin` |
| HL-L2380DW series | - | `0600-G13.bin`, `0600-T13.bin` | `HQ1200-G13.bin`, `HQ1200-T13.bin` |
| HL-L2390DW | - | `0600-G17.bin`, `0600-T17.bin` | `HQ1200-G17.bin`, `HQ1200-T17.bin` |
| HL-L2400D | - | 1-bit (no LUT mapped) | 1-bit (no LUT mapped) |
| HL-L2400DW | - | 1-bit (no LUT mapped) | 1-bit (no LUT mapped) |
| HL-L2400DWE | - | 1-bit (no LUT mapped) | 1-bit (no LUT mapped) |
| HL-L2402D | - | 1-bit (no LUT mapped) | 1-bit (no LUT mapped) |
| HL-L2405W | 1-bit (no LUT mapped) | 1-bit (no LUT mapped) | 1-bit (no LUT mapped) |
| HL-L2440DW | - | 1-bit (no LUT mapped) | 1-bit (no LUT mapped) |
| HL-L2460DW | - | 1-bit (no LUT mapped) | 1-bit (no LUT mapped) |
| HL-L2480DW | - | 1-bit (no LUT mapped) | 1-bit (no LUT mapped) |
| HL-L5000D series | - | `0600-G15.bin`, `0600-T15.bin` | `HQ1200-G15.bin`, `HQ1200-T15.bin` |
| MFC-1810 series | - | `0600-G12.bin`, `0600-T12.bin` | `HQ1200-G12.bin`, `HQ1200-T12.bin` |
| MFC-1910W series | - | `0600-G12.bin`, `0600-T12.bin` | `HQ1200-G12.bin`, `HQ1200-T12.bin` |
| MFC-7240 | - | `0600-G09.bin`, `0600-T09.bin` | `HQ1200-G09.bin`, `HQ1200-T09.bin` |
| MFC-7320 | - | 1-bit (no LUT mapped) | 1-bit (no LUT mapped) |
| MFC-7340 | - | 1-bit (no LUT mapped) | 1-bit (no LUT mapped) |
| MFC-7360N | - | `0600-G09.bin`, `0600-T09.bin` | `HQ1200-G09.bin`, `HQ1200-T09.bin` |
| MFC-7365DN | `0300-G09.bin`, `0300-T09.bin` | `0600-G09.bin`, `0600-T09.bin` | `HQ1200-G09.bin`, `HQ1200-T09.bin` |
| MFC-7420 | - | 1-bit (no LUT mapped) | 1-bit (no LUT mapped) |
| MFC-7440N | - | 1-bit (no LUT mapped) | 1-bit (no LUT mapped) |
| MFC-7460DN | - | `0600-G09.bin`, `0600-T09.bin` | `HQ1200-G09.bin`, `HQ1200-T09.bin` |
| MFC-7860DW | - | `0600-G09.bin`, `0600-T09.bin` | `HQ1200-G09.bin`, `HQ1200-T09.bin` |
| MFC-8440 | - | 1-bit (no LUT mapped) | 1-bit (no LUT mapped) |
| MFC-8710DW | - | `0600-G11.bin`, `0600-T11.bin` | `HQ1200-G11.bin`, `HQ1200-T11.bin` |
| MFC-8860DN | - | 1-bit (no LUT mapped) | 1-bit (no LUT mapped) |
| MFC-9160 | - | 1-bit (no LUT mapped) | 1-bit (no LUT mapped) |
| MFC-L2685DW | - | `0600-G13.bin`, `0600-T13.bin` | `HQ1200-G13.bin`, `HQ1200-T13.bin` |
| MFC-L2690DW | - | `0600-G17.bin`, `0600-T17.bin` | `HQ1200-G17.bin`, `HQ1200-T17.bin` |
| MFC-L2700DN series | - | `0600-G13.bin`, `0600-T13.bin` | `HQ1200-G13.bin`, `HQ1200-T13.bin` |
| MFC-L2700DW series | - | `0600-G13.bin`, `0600-T13.bin` | `HQ1200-G13.bin`, `HQ1200-T13.bin` |
| MFC-L2740DW series | - | `0600-G13.bin`, `0600-T13.bin` | `HQ1200-G13.bin`, `HQ1200-T13.bin` |
| MFC-L2710DN series | - | `0600-G17.bin`, `0600-T17.bin` | `HQ1200-G17.bin`, `HQ1200-T17.bin` |
| MFC-L2710DW series | - | `0600-G17.bin`, `0600-T17.bin` | `HQ1200-G17.bin`, `HQ1200-T17.bin` |
| MFC-L2750DW series | - | `0600-G17.bin`, `0600-T17.bin` | `HQ1200-G17.bin`, `HQ1200-T17.bin` |
| MFC-L2800DW | - | 1-bit (no LUT mapped) | 1-bit (no LUT mapped) |
| MFC-L5800DW series | - | `0600-G15.bin`, `0600-T15.bin` | `HQ1200-G15.bin`, `HQ1200-T15.bin` |
| DocuPrint P265 dw | - | 1-bit (no LUT mapped) | 1-bit (no LUT mapped) |
| LJ2650DN | - | 1-bit (no LUT mapped) | 1-bit (no LUT mapped) |
