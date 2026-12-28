# brlaser-screen

This is a local fork of the open-source brlaser CUPS driver, focused on Brother
monochrome laser printers that use Brother's `rastertobrother2130` filter, the
smaller family of the `rastertobrother1110`, `1110P`, `1200P` and `1210`
filters (DCP-1510, HL-1110, HL-1200, DCP-1600 and later models; see
[Family 12 models](#family-12-models)), and the four filters
`rastertobrother2290`, `2300`, `5000` and `5450` (see
[The 2290, 2300, 5000 and 5450 filters](#the-2290-2300-5000-and-5450-filters)).
It currently generates PPDs for these models:

| Model | Evidence |
| --- | --- |
| DCP-7055W | Original and brlaser-screen jobs compared, all pages pixel-identical (24 jobs) |
| DCP-7070DW | Same, 8 jobs (A4, Letter, Legal, all duplex modes, 300 dpi, HQ1200) |
| HL-2280DW | Same PPD as the DCP-7070DW apart from names; no jobs of its own |
| DCP-7057 | Original and brlaser-screen jobs compared, all pages pixel-identical (20 jobs) |
| DCP-7057W | Same PPD as the DCP-7057 apart from names; identical output; no jobs of its own |
| DCP-7055 | Same PPD as the DCP-7055W apart from names; identical output; no jobs of its own |
| DCP-7065DN | Original and brlaser-screen jobs compared, all pages pixel-identical (30 jobs) |
| DCP-7060D | Original and brlaser-screen jobs compared, all pages pixel-identical (30 jobs) |
| FAX-2845 | Original and brlaser-screen jobs compared, all pages pixel-identical (20 jobs) |
| MFC-7240 | Original and brlaser-screen jobs compared, all pages pixel-identical (20 jobs); without Send Fax |
| MFC-7290 | Same PPD as the MFC-7240 apart from names; identical output; no jobs of its own; without Send Fax |
| FAX-2890 | Original and brlaser-screen jobs compared, all pages pixel-identical (20 jobs); without Send Fax |
| FAX-2990 | Same PPD as the FAX-2890 apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-7860DN | Original and brlaser-screen jobs compared, all pages pixel-identical (30 jobs); without Send Fax |
| MFC-7860DW | Same PPD as the MFC-7860DN apart from names; identical output; no jobs of its own; without Send Fax |
| FAX-2950 | Original and brlaser-screen jobs compared, all pages pixel-identical (20 jobs); without Send Fax |
| MFC-7470D | Original and brlaser-screen jobs compared, all pages pixel-identical (30 jobs); without Send Fax |
| FAX-2840 | Original and brlaser-screen jobs compared, all pages pixel-identical (20 jobs); without Send Fax |
| FAX-7860DW | Original and brlaser-screen jobs compared, all pages pixel-identical (30 jobs); without Send Fax |
| MFC-7362N | Original and brlaser-screen jobs compared, all pages pixel-identical (20 jobs); without Send Fax |
| FAX-2940 | Original and brlaser-screen jobs compared, all pages pixel-identical (20 jobs); without Send Fax |
| MFC-7360 | Original and brlaser-screen jobs compared, all pages pixel-identical (20 jobs); without Send Fax |
| MFC-7365DN | Original and brlaser-screen jobs compared, all pages pixel-identical (30 jobs); without Send Fax |
| MFC-7460DN | Original and brlaser-screen jobs compared, all pages pixel-identical (30 jobs); without Send Fax |
| MFC-7360N | Original and brlaser-screen jobs compared, all pages pixel-identical (20 jobs); without Send Fax |
| HL-2130 series | Original and brlaser-screen jobs compared, all pages pixel-identical (20 jobs); without Sleep Time |
| HL-2250DN series | Original and brlaser-screen jobs compared, all pages pixel-identical (30 jobs); without Sleep Time |
| HL-2230 series | Original and brlaser-screen jobs compared, all pages pixel-identical (20 jobs); without Sleep Time |
| HL-2270DW series | Original and brlaser-screen jobs compared, all pages pixel-identical (30 jobs); without Sleep Time |
| HL-2240 series | Original and brlaser-screen jobs compared, all pages pixel-identical (20 jobs); without Sleep Time |
| HL-2220 series | Original and brlaser-screen jobs compared, all pages pixel-identical (20 jobs); without Sleep Time |
| HL-2240D series | Original and brlaser-screen jobs compared, all pages pixel-identical (29 jobs); without Sleep Time, HQ 1200 two-sided printing |
| DCP-1510 series | Original and brlaser-screen jobs compared, all pages pixel-identical (16 jobs) |
| MFC-1810 series | Original and brlaser-screen jobs compared, all pages pixel-identical (16 jobs); without Send Fax |
| HL-1110 series | Original and brlaser-screen jobs compared, all pages pixel-identical (16 jobs) |
| HL-1200 series | Original and brlaser-screen jobs compared, all pages pixel-identical (25 jobs) |
| DCP-1600 series | Original and brlaser-screen jobs compared, all pages pixel-identical (25 jobs) |
| MFC-1900 series | Original and brlaser-screen jobs compared, all pages pixel-identical (25 jobs); without Send Fax |
| DCP-1610W series | Original and brlaser-screen jobs compared, all pages pixel-identical (25 jobs) |
| MFC-1910NW series | Original and brlaser-screen jobs compared, all pages pixel-identical (25 jobs); without Send Fax |
| HL-1208 | Same PPD as the HL-1200 series apart from names; identical output; no jobs of its own |
| DCP-1608 | Same PPD as the DCP-1600 series apart from names; identical output; no jobs of its own |
| DCP-1619 | Same PPD as the DCP-1600 series apart from names; identical output; no jobs of its own |
| MFC-1906 | Same PPD as the MFC-1900 series apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-1908 | Same PPD as the MFC-1900 series apart from names; identical output; no jobs of its own; without Send Fax |
| DCP-1610NW series | Same PPD as the DCP-1610W series apart from names; identical output; no jobs of its own |
| DCP-1618W | Same PPD as the DCP-1610W series apart from names; identical output; no jobs of its own |
| HL-1210W series | Same PPD as the DCP-1610W series apart from names; identical output; no jobs of its own |
| HL-1218W | Same PPD as the DCP-1610W series apart from names; identical output; no jobs of its own |
| MFC-1910W series | Same PPD as the MFC-1910NW series apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-1919NW | Same PPD as the MFC-1910NW series apart from names; identical output; no jobs of its own; without Send Fax |
| HL-2590DN | Original and brlaser-screen jobs compared, all pages pixel-identical (61 jobs); without Sleep Time |
| FAX-L2710DN | Original and brlaser-screen jobs compared, all pages pixel-identical (61 jobs); without Send Fax |
| HL-L2370DN series | Same PPD as the HL-2590DN apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-L2370DW series | Same PPD as the HL-2590DN apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-L2371DN | Same PPD as the HL-2590DN apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-L2375DW series | Same PPD as the HL-2590DN apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-2295D | Same PPD as the HL-2590DN apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-L2310D series | Same PPD as the HL-2590DN apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-L2330D series | Same PPD as the HL-2590DN apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-L2335D series | Same PPD as the HL-2590DN apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-L2325DW | Same PPD as the HL-2590DN apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-L2350DW series | Same PPD as the HL-2590DN apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-L2357DW | Same PPD as the HL-2590DN apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-B2050DN series | Same PPD as the HL-2590DN apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-B2080DW series | Same PPD as the HL-2590DN apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-B2000D series | Same PPD as the HL-2590DN apart from names; identical output; no jobs of its own; without Sleep Time |
| MFC-7490D | Same PPD as the FAX-L2710DN apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-L2690DW | Same PPD as the FAX-L2710DN apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-L2710DN series | Same PPD as the FAX-L2710DN apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-L2710DW series | Same PPD as the FAX-L2710DN apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-L2713DW | Same PPD as the FAX-L2710DN apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-L2715D series | Same PPD as the FAX-L2710DN apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-L2715DW series | Same PPD as the FAX-L2710DN apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-L2717DW | Same PPD as the FAX-L2710DN apart from names; identical output; no jobs of its own; without Send Fax |
| DCP-7095D | Same PPD as the FAX-L2710DN apart from names; identical output; no jobs of its own |
| DCP-L2510D series | Same PPD as the FAX-L2710DN apart from names; identical output; no jobs of its own |
| DCP-L2530DW series | Same PPD as the FAX-L2710DN apart from names; identical output; no jobs of its own |
| DCP-L2535D series | Same PPD as the FAX-L2710DN apart from names; identical output; no jobs of its own |
| DCP-L2535DW series | Same PPD as the FAX-L2710DN apart from names; identical output; no jobs of its own |
| DCP-L2537DW | Same PPD as the FAX-L2710DN apart from names; identical output; no jobs of its own |
| HL-L2390DW | Same PPD as the FAX-L2710DN apart from names; identical output; no jobs of its own |
| DCP-7190DN | Same PPD as the FAX-L2710DN apart from names; identical output; no jobs of its own |
| DCP-L2550DN series | Same PPD as the FAX-L2710DN apart from names; identical output; no jobs of its own |
| DCP-L2551DN series | Same PPD as the FAX-L2710DN apart from names; identical output; no jobs of its own |
| MFC-B7700D | Same PPD as the FAX-L2710DN apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-B7715DW series | Same PPD as the FAX-L2710DN apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-B7720DN | Same PPD as the FAX-L2710DN apart from names; identical output; no jobs of its own; without Send Fax |
| DCP-B7500D series | Same PPD as the FAX-L2710DN apart from names; identical output; no jobs of its own |
| DCP-B7520DW series | Same PPD as the FAX-L2710DN apart from names; identical output; no jobs of its own |
| MFC-L2730DN | Same PPD as the FAX-L2710DN apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-L2730DW series | Same PPD as the FAX-L2710DN apart from names; identical output; no jobs of its own; without Send Fax |
| DCP-B7530DN series | Same PPD as the FAX-L2710DN apart from names; identical output; no jobs of its own |
| DCP-B7535DW series | Same PPD as the FAX-L2710DN apart from names; identical output; no jobs of its own |
| MFC-7890DN | Same PPD as the FAX-L2710DN apart from names; identical output; no jobs of its own; without Send Fax |
| HL-L2395DW series | Same PPD as the FAX-L2710DN apart from names; identical output; no jobs of its own |
| DCP-L2550DW series | Same PPD as the FAX-L2710DN apart from names; identical output; no jobs of its own |
| MFC-L2750DW series | Same PPD as the FAX-L2710DN apart from names; identical output; no jobs of its own; without Send Fax |
| HL-2595DW | Original and brlaser-screen jobs compared, all pages pixel-identical (61 jobs); without Sleep Time |
| HL-L2385DW series | Same PPD as the HL-2595DW apart from names; identical output; no jobs of its own; without Sleep Time |
| MFC-7390 | Original and brlaser-screen jobs compared, all pages pixel-identical (50 jobs); without Send Fax |
| DCP-7090 | Same PPD as the MFC-7390 apart from names; identical output; no jobs of its own |
| HL-2290 | Original and brlaser-screen jobs compared, all pages pixel-identical (50 jobs); without Sleep Time |
| MFC-7895DW | Original and brlaser-screen jobs compared, all pages pixel-identical (61 jobs); without Send Fax |
| MFC-L2770DW series | Same PPD as the MFC-7895DW apart from names; identical output; no jobs of its own; without Send Fax |
| DCP-7195DW | Same PPD as the MFC-7895DW apart from names; identical output; no jobs of its own |
| MFC-7380 | Original and brlaser-screen jobs compared, all pages pixel-identical (46 jobs); without Send Fax |
| MFC-L2680W | Same PPD as the MFC-7380 apart from names; identical output; no jobs of its own; without Send Fax |
| DCP-7080 | Same PPD as the MFC-7380 apart from names; identical output; no jobs of its own |
| FAX-L2700DN series | Original and brlaser-screen jobs compared, all pages pixel-identical (56 jobs); without Send Fax |
| MFC-7480D | Same PPD as the FAX-L2700DN series apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-7889DW | Same PPD as the FAX-L2700DN series apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-L2685DW | Same PPD as the FAX-L2700DN series apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-L2700D series | Same PPD as the FAX-L2700DN series apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-L2700DN series | Same PPD as the FAX-L2700DN series apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-L2700DW series | Same PPD as the FAX-L2700DN series apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-L2705DW | Same PPD as the FAX-L2700DN series apart from names; identical output; no jobs of its own; without Send Fax |
| DCP-7080D | Same PPD as the FAX-L2700DN series apart from names; identical output; no jobs of its own |
| DCP-L2500D series | Same PPD as the FAX-L2700DN series apart from names; identical output; no jobs of its own |
| DCP-L2520D series | Same PPD as the FAX-L2700DN series apart from names; identical output; no jobs of its own |
| DCP-7180DN | Same PPD as the FAX-L2700DN series apart from names; identical output; no jobs of its own |
| DCP-7189DW | Same PPD as the FAX-L2700DN series apart from names; identical output; no jobs of its own |
| DCP-L2540DW series | Same PPD as the FAX-L2700DN series apart from names; identical output; no jobs of its own |
| MFC-L2720DN series | Same PPD as the FAX-L2700DN series apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-L2720DW series | Same PPD as the FAX-L2700DN series apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-7880DN | Same PPD as the FAX-L2700DN series apart from names; identical output; no jobs of its own; without Send Fax |
| DCP-L2560DW series | Same PPD as the FAX-L2700DN series apart from names; identical output; no jobs of its own |
| HL-L2380DW series | Same PPD as the FAX-L2700DN series apart from names; identical output; no jobs of its own |
| DCP-L2540DN series | Same PPD as the FAX-L2700DN series apart from names; identical output; no jobs of its own |
| DCP-L2520DW series | Same PPD as the FAX-L2700DN series apart from names; identical output; no jobs of its own |
| MFC-L2740DW series | Same PPD as the FAX-L2700DN series apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-L2707DW | Same PPD as the FAX-L2700DN series apart from names; identical output; no jobs of its own; without Send Fax |
| HL-2260 | Original and brlaser-screen jobs compared, all pages pixel-identical (46 jobs); without Sleep Time |
| HL-L2305 series | Same PPD as the HL-2260 apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-L2300 series | Same PPD as the HL-2260 apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-2560DN | Original and brlaser-screen jobs compared, all pages pixel-identical (56 jobs); without Sleep Time |
| HL-2569DW | Same PPD as the HL-2560DN apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-L2360D series | Same PPD as the HL-2560DN apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-L2300D series | Same PPD as the HL-2560DN apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-L2315D series | Same PPD as the HL-2560DN apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-L2320D series | Same PPD as the HL-2560DN apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-L2340D series | Same PPD as the HL-2560DN apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-2260D | Same PPD as the HL-2560DN apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-L6300DW series | Original and brlaser-screen jobs compared, all pages pixel-identical (77 jobs); without Sleep Time |
| HL-L6400DW series | Same PPD as the HL-L6300DW series apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-L6402DW | Same PPD as the HL-L6300DW series apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-5595DN | Original and brlaser-screen jobs compared, all pages pixel-identical (68 jobs); without Sleep Time |
| HL-5595DNH | Same PPD as the HL-5595DN apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-L6200DW series | Same PPD as the HL-5595DN apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-L6250DN series | Same PPD as the HL-5595DN apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-L6202DW | Same PPD as the HL-5595DN apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-L6250DW series | Same PPD as the HL-5595DN apart from names; identical output; no jobs of its own; without Sleep Time |
| MFC-8530DN | Original and brlaser-screen jobs compared, all pages pixel-identical (67 jobs); without Send Fax |
| MFC-L5800DW series | Same PPD as the MFC-8530DN apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-L5850DW series | Same PPD as the MFC-8530DN apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-L5755DW series | Same PPD as the MFC-8530DN apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-L6702DW | Same PPD as the MFC-8530DN apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-L5802DW | Same PPD as the MFC-8530DN apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-L5902DW | Same PPD as the MFC-8530DN apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-8540DN | Same PPD as the MFC-8530DN apart from names; identical output; no jobs of its own; without Send Fax |
| DCP-L5502DN | Same PPD as the MFC-8530DN apart from names; identical output; no jobs of its own |
| MFC-L5700DN series | Same PPD as the MFC-8530DN apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-8535DN | Same PPD as the MFC-8530DN apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-L5702DW | Same PPD as the MFC-8530DN apart from names; identical output; no jobs of its own; without Send Fax |
| DCP-L5500DN series | Same PPD as the MFC-8530DN apart from names; identical output; no jobs of its own |
| MFC-L5900DW series | Same PPD as the MFC-8530DN apart from names; identical output; no jobs of its own; without Send Fax |
| DCP-L5652DN | Same PPD as the MFC-8530DN apart from names; identical output; no jobs of its own |
| MFC-L6750DW series | Same PPD as the MFC-8530DN apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-L6700DW series | Same PPD as the MFC-8530DN apart from names; identical output; no jobs of its own; without Send Fax |
| DCP-L5500D series | Same PPD as the MFC-8530DN apart from names; identical output; no jobs of its own |
| DCP-L5600DN series | Same PPD as the MFC-8530DN apart from names; identical output; no jobs of its own |
| DCP-L5650DN series | Same PPD as the MFC-8530DN apart from names; identical output; no jobs of its own |
| DCP-L5602DN | Same PPD as the MFC-8530DN apart from names; identical output; no jobs of its own |
| MFC-L5750DW series | Same PPD as the MFC-8530DN apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-L5700DW series | Same PPD as the MFC-8530DN apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-L6902DW | Original and brlaser-screen jobs compared, all pages pixel-identical (69 jobs); without Send Fax |
| MFC-L6800DW series | Same PPD as the MFC-L6902DW apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-L6900DW series | Same PPD as the MFC-L6902DW apart from names; identical output; no jobs of its own; without Send Fax |
| DCP-L6600DW series | Same PPD as the MFC-L6902DW apart from names; identical output; no jobs of its own |
| HL-L5202DW | Original and brlaser-screen jobs compared, all pages pixel-identical (67 jobs); without Sleep Time |
| HL-L5102DW | Same PPD as the HL-L5202DW apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-L5000D series | Same PPD as the HL-L5202DW apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-5590DN | Same PPD as the HL-L5202DW apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-5580D | Same PPD as the HL-L5202DW apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-L5200DW series | Same PPD as the HL-L5202DW apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-L5100DN series | Same PPD as the HL-L5202DW apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-5585D | Same PPD as the HL-L5202DW apart from names; identical output; no jobs of its own; without Sleep Time |
| MFC-8510DN | Original and brlaser-screen jobs compared, all pages pixel-identical (59 jobs); without Send Fax |
| MFC-8710DW | Same PPD as the MFC-8510DN apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-8712DW | Same PPD as the MFC-8510DN apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-8810DW | Same PPD as the MFC-8510DN apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-8910DW | Same PPD as the MFC-8510DN apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-8912DW | Same PPD as the MFC-8510DN apart from names; identical output; no jobs of its own; without Send Fax |
| DCP-8150DN | Same PPD as the MFC-8510DN apart from names; identical output; no jobs of its own |
| DCP-8152DN | Same PPD as the MFC-8510DN apart from names; identical output; no jobs of its own |
| DCP-8155DN | Same PPD as the MFC-8510DN apart from names; identical output; no jobs of its own |
| DCP-8157DN | Same PPD as the MFC-8510DN apart from names; identical output; no jobs of its own |
| MFC-8512DN | Same PPD as the MFC-8510DN apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-8515DN | Same PPD as the MFC-8510DN apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-8520DN | Same PPD as the MFC-8510DN apart from names; identical output; no jobs of its own; without Send Fax |
| DCP-8110D | Same PPD as the MFC-8510DN apart from names; identical output; no jobs of its own |
| DCP-8110DN | Same PPD as the MFC-8510DN apart from names; identical output; no jobs of its own |
| DCP-8112DN | Same PPD as the MFC-8510DN apart from names; identical output; no jobs of its own |
| MFC-8950DW | Same PPD as the MFC-8510DN apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-8952DW | Same PPD as the MFC-8510DN apart from names; identical output; no jobs of its own; without Send Fax |
| HL-5440D series | Same PPD as the MFC-8510DN apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-5450DN series | Same PPD as the MFC-8510DN apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-5470DW series | Same PPD as the MFC-8510DN apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-6180DW series | Same PPD as the MFC-8510DN apart from names; identical output; no jobs of its own; without Sleep Time |
| DCP-8250DN | Same PPD as the MFC-8510DN apart from names; identical output; no jobs of its own |
| DCP-7030 | Original and brlaser-screen jobs compared, all pages pixel-identical (50 jobs) |
| HL-2150N series | Same PPD as the DCP-7030 apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-2170W series | Same PPD as the DCP-7030 apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-2140 series | Same PPD as the DCP-7030 apart from names; identical output; no jobs of its own; without Sleep Time |
| MFC-7320 | Same PPD as the DCP-7030 apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-7340 | Same PPD as the DCP-7030 apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-7345N | Same PPD as the DCP-7030 apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-7440N | Same PPD as the DCP-7030 apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-7450 | Same PPD as the DCP-7030 apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-7840N | Same PPD as the DCP-7030 apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-7840W | Same PPD as the DCP-7030 apart from names; identical output; no jobs of its own; without Send Fax |
| DCP-7040 | Same PPD as the DCP-7030 apart from names; identical output; no jobs of its own |
| DCP-7045N | Same PPD as the DCP-7030 apart from names; identical output; no jobs of its own |
| DCP-7010 | Original and brlaser-screen jobs compared, all pages pixel-identical (79 jobs) |
| HL-5270DN series | Original and brlaser-screen jobs compared, all pages pixel-identical (115 jobs); without Sleep Time |
| HL-5340D series | Original and brlaser-screen jobs compared, all pages pixel-identical (121 jobs); without Sleep Time |
| FAX-2810 | Original and brlaser-screen jobs compared, all pages pixel-identical (79 jobs); without Send Fax |
| HL-6050DN series | Original and brlaser-screen jobs compared, all pages pixel-identical (82 jobs); without Sleep Time |
| HL-5070DN series | Original and brlaser-screen jobs compared, all pages pixel-identical (85 jobs); without Sleep Time |
| HL-1250 series | Original and brlaser-screen jobs compared, all pages pixel-identical (76 jobs); without Sleep Time |
| HL-P2500 series | Original and brlaser-screen jobs compared, all pages pixel-identical (53 jobs); without Sleep Time |
| HL-5030 series | Original and brlaser-screen jobs compared, all pages pixel-identical (55 jobs); without Sleep Time |
| FAX-2810N | Original and brlaser-screen jobs compared, all pages pixel-identical (28 jobs); without Send Fax |
| FAX-2820 | Same PPD as the FAX-2810 apart from names; identical output; no jobs of its own; without Send Fax |
| FAX-2920 | Same PPD as the FAX-2810 apart from names; identical output; no jobs of its own; without Send Fax |
| FAX-2930 | Same PPD as the FAX-2810 apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-7220 | Same PPD as the FAX-2810 apart from names; identical output; no jobs of its own; without Send Fax |
| DCP-7020 | Same PPD as the DCP-7010 apart from names; identical output; no jobs of its own |
| DCP-7025 | Same PPD as the DCP-7010 apart from names; identical output; no jobs of its own |
| MFC-7420 | Same PPD as the DCP-7010 apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-7820N | Same PPD as the DCP-7010 apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-7225N | Same PPD as the DCP-7010 apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-8660DN | Same PPD as the HL-5270DN series apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-8670DN | Same PPD as the HL-5270DN series apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-8860DN | Same PPD as the HL-5270DN series apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-8870DW | Same PPD as the HL-5270DN series apart from names; identical output; no jobs of its own; without Send Fax |
| DCP-8065DN | Same PPD as the HL-5270DN series apart from names; identical output; no jobs of its own |
| MFC-8460N | Same PPD as the HL-5270DN series apart from names; identical output; no jobs of its own; without Send Fax |
| DCP-8060 | Same PPD as the HL-5270DN series apart from names; identical output; no jobs of its own |
| MFC-8680DN | Same PPD as the HL-5340D series apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-8690DW | Same PPD as the HL-5340D series apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-8880DN | Same PPD as the HL-5340D series apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-8890DW | Same PPD as the HL-5340D series apart from names; identical output; no jobs of its own; without Send Fax |
| DCP-8080DN | Same PPD as the HL-5340D series apart from names; identical output; no jobs of its own |
| DCP-8085DN | Same PPD as the HL-5340D series apart from names; identical output; no jobs of its own |
| HL-5130 series | Same PPD as the HL-5070DN series apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-2030 series | Same PPD as the DCP-7010 apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-2040 series | Same PPD as the DCP-7010 apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-2045 series | Same PPD as the DCP-7010 apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-2070N series | Same PPD as the DCP-7010 apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-2075N series | Same PPD as the DCP-7010 apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-6050D_DN series | Same PPD as the HL-6050DN series apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-5280DW series | Same PPD as the HL-5270DN series apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-5240 series | Same PPD as the HL-5270DN series apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-6050 series | Same PPD as the HL-6050DN series apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-5250DN series | Same PPD as the HL-5270DN series apart from names; identical output; no jobs of its own; without Sleep Time |
| DCP-8085DN | Same PPD as the HL-5340D series apart from names; identical output; no jobs of its own |
| MFC-8370DN | Same PPD as the HL-5340D series apart from names; identical output; no jobs of its own; without Send Fax |
| MFC-8480DN | Same PPD as the HL-5340D series apart from names; identical output; no jobs of its own; without Send Fax |
| HL-5370DW series | Same PPD as the HL-5340D series apart from names; identical output; no jobs of its own; without Sleep Time |
| DCP-8070D | Same PPD as the HL-5340D series apart from names; identical output; no jobs of its own |
| HL-5380DN series | Same PPD as the HL-5340D series apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-5350DN series | Same PPD as the HL-5340D series apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-1270N series | Same PPD as the HL-1250 series apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-1450 series | Same PPD as the HL-1250 series apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-1470N series | Same PPD as the HL-1250 series apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-5150D series | Same PPD as the HL-5070DN series apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-5170DN series | Same PPD as the HL-5070DN series apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-5040 series | Same PPD as the HL-5070DN series apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-5140 series | Same PPD as the HL-5070DN series apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-1435 series | Same PPD as the HL-1250 series apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-1440 series | Same PPD as the HL-1250 series apart from names; identical output; no jobs of its own; without Sleep Time |
| MFC-P2500 series | Same PPD as the HL-P2500 series apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-1240 series | Same PPD as the HL-P2500 series apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-1430 series | Same PPD as the HL-P2500 series apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-5050 series | Same PPD as the HL-5070DN series apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-5070N series | Same PPD as the HL-5070DN series apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-1850_1870N series | Same PPD as the HL-5070DN series apart from names; identical output; no jobs of its own; without Sleep Time |
| HL-1650_1670N series | Same PPD as the HL-5070DN series apart from names; identical output; no jobs of its own; without Sleep Time |

"Same PPD apart from names" means the original PPDs differ only in names,
IDs and, for the family 12 models, in the printer icon, dialog extension and the
labels of the resolution option.

The evidence is a comparison of the print data the original Brother driver and
brlaser-screen produce for the same input. **None of these printers has been
tested physically with this driver.** The ppdc driver template and shared
filter architecture are set up so that further models can be added. See
[modelfamilies.md](modelfamilies.md) for the original brlaser model and LUT
mappings.

The internal filter name, driver template name and default LUT directory remain
those of brlaser. Installing this fork can therefore replace an existing brlaser
installation; review your installation and printer queue before installing.

## Grayscale halftoning

The DCP-7055W PPD requests 8-bit grayscale and offers **Graphics Quality: Graphics**
(default) and **Text**, set through the `BRHalfTonePattern` option
(`Brother` and `Brother4`). The filter also accepts
existing 1-bit raster input.

The PPD also offers the original driver's **Improvement Settings** (Reduce
Paper Curl, Improve Toner Fixing) and **Reduce Ghosting** (`BRImproveOutput`,
`BRReduceGhost`). They send `@PJL SET LESSPAPERCURL`, `FIXINTENSITYUP` and
`TRANSFERLEVELUP`. Media types use the original labels; their PPD keywords are the
`MEDIATYPE` values sent to the printer (for example `REGULAR`, `THICK2`).
`TRANSPARENCY` is kept from upstream brlaser; the original PPD does not offer it.

The filter looks for the original LUT files first. They are not included;
supply these files separately to use them. The scripts in
[scripts/lut-extraction/](scripts/lut-extraction/README.md) take them out of
Brother's driver package on your own computer (the LUT files of every family
and the built-in tables of the older filters):

| Resolution | Graphics | Text |
| --- | --- | --- |
| 300 dpi | `0300-G09.bin` | `0300-T09.bin` |
| 600 dpi | `0600-G09.bin` | `0600-T09.bin` |
| HQ1200 | `HQ1200-G09.bin` | `HQ1200-T09.bin` |

Place the files in `/Library/Printers/Gutenprint/share/brlaser/lut` on macOS, or
`<CUPS data directory>/brlaser/lut` on other systems. The directory can be
changed at build time with `-DBRLASER_LUT_DIR=/absolute/path`. Files must be
readable by the CUPS filter. If a file does not exist, the filter logs an
`INFO` line and generates the table of the same name in memory instead, so no
LUT files are required. A file that exists but is unreadable or malformed
causes a print error; the filter cannot fall back to 1-bit input after CUPS
has produced an 8-bit raster.

The generated screens are experimental and are not identical to Brother's
tables. The HQ1200 approximations use staggered ramps rather than rounded
clusters; Graphics uses uniform 2×2 threshold blocks. Their printed appearance
has not been tested. Unknown table names without a file are errors.

For the supplied DCP-7055W reference tables, comparing all 1,024 positions
at all 256 input densities gives these average black/white pixel differences:

| Resolution | Graphics | Text |
| --- | ---: | ---: |
| 300 dpi | 16.30% | 7.49% |
| 600 dpi | 7.00% | 15.10% |
| HQ1200 | 6.28% | 7.58% |

These are aligned digital comparisons of uniformly filled tiles, not
measurements of perceived quality or physical print output. The HQ1200
approximations also have a mean signed threshold difference (generated minus
original) of -9.6 for Graphics and +8.0 for Text on a 0–255 scale; tone
coverage therefore still differs.

The local build also provides a standalone converter-compatible generator,
for example `build/brlaser-screen-generate 0600-G09.bin > /tmp/generated.bin`.
It writes a complete BRML file to standard output; do not overwrite an
original LUT. The printing path generates tables directly in memory.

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

## Family 12 models

The DCP-1510, MFC-1810, HL-1110, HL-1200, HL-1208, DCP-1600, DCP-1608,
DCP-1610W, DCP-1610NW, DCP-1618W, DCP-1619, HL-1210W, HL-1218W, MFC-1900,
MFC-1906, MFC-1908, MFC-1910NW, MFC-1910W and MFC-1919NW models (rastertobrother1110,
1110P, 1200P, 1210) differ from the first family:

- They have no paper trays and no two-sided printing, only Plain and Recycled
  paper, and a **Density Adjustment** option (Default, or -6 to +6; the
  original's Custom value).
- The default resolution is **300x600dpi**. The raster is 300 dpi and the
  filter doubles it to 600 dpi, including the original's smoothing of vertical
  edges, then halftones at 600 dpi. 300 dpi and HQ 1200 (the HL-1110 has a true
  600 dpi mode instead) are also offered. The resolution option is titled
  "Print Quality" (Draft, Normal, Fine) or "Resolution" (300 dpi, 600 dpi,
  HQ 1200) as in the original PPD of the model.
- The page sizes are those of the original PPD of the filter (4 for the DCP-1510,
  MFC-1810 and HL-1110, 13 for the others, with margins of 12 pt).
- **The original LUT files are required** (`0300-G12.bin`, `0300-T12.bin`,
  `0600-G12.bin`, `0600-T12.bin`, `0300x0600-G12.bin`, `0300x0600-T12.bin`,
  `HQ1200-G12.bin` and `HQ1200-T12.bin`, whichever the model uses). Unlike the
  first family, no tables are generated for this family (unsupported for
  now); without the files the filter reports an error. They are
  looked up in the same directory as the others.
- Not supported, as for the first family: Send Fax (`BROutput`, on the MFC-1810
  and all MFC-19xx models), skipping blank pages and custom page sizes.

## The 2290, 2300, 5000 and 5450 filters

159 models (for example HL-2290, HL-L2370DW, MFC-L2750DW, DCP-L2550DN,
HL-2260, HL-L6300DW, MFC-8530DN, DCP-L5500DN, HL-5440D) belong to the filters
`rastertobrother2290`, `2300`, `5000` and `5450`. Their PPDs are generated into
[brlaser-models/](brlaser-models/) from the original PPDs of the models: page
sizes (23 to 26) with the original margins, the media types, up to five trays
plus the MP tray and manual feed, Two-Sided Printing and every constraint of the
original (page size against Duplex and against the trays, media type against
Duplex), Quiet Mode (2290 and 5000 only), Density
Adjustment, Reduce Ghosting (5450), and, on the HL-L6300DW series, the output
bins and the mailbox option. The 1200 dpi modes of these filters use Brother's
stream format 1032, which the filter writes and `brdecode` reads.

- Resolutions: 300 dpi, 600 dpi, HQ 1200, and true 1200 dpi where the original
  offers it (`1200x1200dpi` in the PPD). The 300x600 mode of family 12 does not
  exist here.
- Envelope sizes are printed rotated by 180 degrees on the 2290 and 5000
  filters, as the original filters do.
- **The original LUT files are required** (family 17 for the 2290, 13 for the
  2300, 15 for the 5000 and 11 for the 5450: `0300-`, `0600-`, `HQ1200-` and,
  where offered, `1200-` followed by `G` or `T` and the family number); no
  tables are generated for these filters (unsupported for now).
- Not supported, as for the other families: Send Fax (`BROutput`, 64 models),
  Sleep Time (`BRSleepTime`, 50 models), skipping blank pages and custom page
  sizes.
- Each group of models with the same generated PPD block was compared against
  the original filter with one model (955 jobs for 16 groups); the other models
  of a group have a generated PPD identical to theirs apart from names.

## The 2140, 2030, 1030, 5240 and 5340 filters

The models of `rastertobrother2140` (13), `2030` (17), `1030` (21), `5240` (14)
and `5340` (14) are in [brlaser-models/](brlaser-models/), generated from their
original PPDs: the page sizes of the original with its margins, the media
types, the trays, the resolutions (300 and 600 dpi and the 1200 dpi mode, on
the 5240 and 5340 HQ 1200 and 1200 dpi), the halftone patterns with the
original's names (Photo, Graphics, Chart/Graph, Text; "Generic" is the 1-bit
raster macOS dithers), Toner Save Mode, Reduce Paper Curl and Improve Toner
Fixing (2140, 5340) and Two-Sided Printing where the original has it (the
filters send no duplex command: a job with an odd number of pages gets an
empty last page, as the originals do).

- **Verification.** Every generated PPD equals its original PPD. Models whose
  options and behavior class are the same were compared with the original
  filter through one representative per class (11 in all, about 800 jobs: all
  page sizes at every resolution, media types, trays, halftone patterns at
  every resolution, improve options, Generic, Duplex): all pixel for pixel
  with the same PJL and PCL setup, except 8 pixels of the test page on one
  envelope size of the 1030 (a known deviation, see below). The other models
  offer a subset of their representative's options, and their PPDs reproduce
  its saved jobs. The 48 probe jobs of the table measurement are reproduced
  identically as well.
- **Behavior classes.** The original filters treat the models of a filter
  differently in ways the PPD shows (tray commands, the "1200 x 600 dpi" mode
  of the older models, whose 1030 variant prints every other line, the paper
  list of the FAX-2810N). The generated PPDs carry the class as flags and table
  variants (the suffix `-old` marks the tables of the older models).
- **Halftone tables.** These filters have no LUT files in Brother's package;
  their tables are in the filter programs, and
  [scripts/lut-extraction/](scripts/lut-extraction/README.md) cuts them out
  (they equal the tables measured from print jobs of the original filters,
  byte for byte). The files are named `<resolution>-<letter><filter>.bin`, where
  the letter is P, G, C or T for the halftone choice Photo, Graphics,
  Chart/Graph or Text, like the G and T of the other families' LUT files (for
  example `0600-G2140.bin`, and `0600-P1030-old.bin` for the older 1030
  models) and go into the LUT directory like the other tables;
  without them the filter refuses to print for these models and says so. The
  730 and mode9 filters are not offered.
- **Known deviation.** On the envelope Choukei 3 the original 1030 filter
  leaves out 8 black pixels at the last two columns of the test page; it is
  not understood and not reproduced.
- Not supported, as for the other families: Send Fax (`BROutput`), Sleep Time
  (`BRSleepTime`) and custom page sizes.
- Page sizes of these filters that the 2130 family lacks (2.75 x 5, 3.75 x
  6.75, Statement, A4 Long) and their PJL names come from the original jobs;
  narrow sizes are printed centered on the wider paper the original names.

## Page sizes

The PPDs offer the 20 page sizes of the original `rastertobrother2130` PPDs
(Letter, Legal, Executive, A4, A5, A5 Long Edge, A6, ISO B5, ISO B6, Com-10,
DL, C5, Monarch, 3 x 5, Folio, DL Long Edge, JIS B5, Hagaki, Envelope You4,
Envelope Choukei 3), all with the original's margins. The filter sends the PJL
`PAPER` name the original sends for each (for example `FOLIO`, `JISB5`, `B5`
for ISO B5, `DLL`); the names come from captures of the original filter. All
sizes of DCP-7055W and DCP-7070DW were compared against the original: same
`PAPER` name and decoded pages. The original's **custom page size** is not
implemented. The labels come from CUPS and differ slightly from the original's.

## Not supported

Original driver features that brlaser-screen does not offer (yet):

### All models

- Skipping blank pages
- Custom page sizes

### Model specific options

- **Send Fax** (the `BROutput` option of fax and MFC models, which
  requests a 200 dpi 1-bit raster for sending a fax; unsupported for now)
- the HL-* and MFC-P2500 models' Sleep Time (`BRSleepTime`) option
- **HQ 1200 together with two-sided printing on the HL-2240D**: for this model
  the original filter sends the back side of each sheet first and adds two
  extra PJL commands in that mode. The PPD does not allow the combination of
  the HQ1200 resolution and Duplex (unsupported for now).

A model whose original PPD has such an option is listed above without it.

## Two-sided printing

The DCP-7070DW and HL-2280DW PPDs offer the original driver's **Two-Sided
Printing** option (`Duplex`: Off, Long-Edge Binding, Short-Edge Binding) with
its constraints against small sizes and envelopes. The filter sends PCL
`ESC&l1S` for long-edge and `ESC&l2S` for short-edge binding, as the original
does.

## Paper source

Input trays are defined per model in `brlaser-models/`; these models offer
Printer Auto-Select, Tray 1 and Manual. The number of each `InputSlot` is the
`MediaPosition` value, which the filter (`src/main.cc`) turns into both a PJL
`SOURCETRAY` name and the PCL tray command the original Brother filters send:
Auto `ESC&l7H`,
Manual `ESC&l2H`, and `ESC&l<n>h1001H` for the trays (Tray 1 `n=1`, MP tray 4,
Tray 2 5, Tray 3 8, Tray 4 9, Tray 5 10). The positions are 0 Auto, 1-5
Tray 1-5, 6 MP tray and 7 Manual; changing them requires re-adding existing
print queues, which keep their own copy of the PPD. The T4 and T5 PJL names are
unverified guesses; the PCL codes come from captures of the original filters.
Printer Auto-Select uses position 0 and is sent as `SOURCETRAY = AUTO` and
`ESC&l7H`, so the printer picks the tray. macOS lists its own
"Auto Select" entry as well, which means "no tray chosen" and resolves to the
PPD default, currently Printer Auto-Select. macOS does not merge the two, so
the PPD choice has a different label.

macOS enables "First Page From" and "Remaining From" in the Paper Feed pane for
non-PostScript printers only after a hidden setting is turned on, which a PPD
cannot do. Enable it once per user, then reopen the Print dialog:

```sh
defaults write com.apple.print RasterPrinterFirstFromRemainingFrom YES
```

The filter then receives the first page with the first-page tray and the other
pages with the remaining-pages tray, and writes new job settings whenever the
tray changes between pages. To undo it, run
`defaults delete com.apple.print RasterPrinterFirstFromRemainingFrom`.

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
```

The package builder calls [build-brlaser.sh](scripts/build-brlaser.sh) to build
from the local source tree (no download) and stage the driver payload, then calls
[test-brlaser.sh](scripts/test-brlaser.sh) to run CTest and check the staged PPDs
before creating `dist/brlaser-screen-<version>.pkg`. The final PPDs are also left
uncompressed in `build/ppd/` for inspection. Use `--output /path/to/name.pkg`
to choose another output. A successful build replaces any existing package
at that path. The package targets
Apple Silicon and macOS 12 or later. It includes the corresponding source and
license, never any of Brother's LUT files.
The [installer resources](installer/) provide the welcome and conclusion pages.

The package installs its filter, an empty `lut` directory and the LUT
extraction script (`share/lut-extraction/`) under
`/Library/Printers/brlaser-screen` and its PPDs under
`/Library/Printers/PPDs/Contents/Resources`. This is separate
from the ordinary brlaser installation and does not change existing queues or
remove other drivers. After installation, add a printer in Printers & Scanners
and select the brlaser-screen PPD; update existing queues manually if desired.
Brother's LUT files are not installed. Without them the DCP-7055W family uses
the generated approximations and the other models cannot print. Run
`sudo /Library/Printers/brlaser-screen/share/lut-extraction/extract-luts.sh`
with the two Brother driver packages (see the README in that folder): it
writes the tables to `/Library/Printers/brlaser-screen/lut` with the right
permissions.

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
