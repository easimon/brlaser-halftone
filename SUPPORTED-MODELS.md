# Supported models

Every model that brlaser-halftone offers (289 models), with the filter of
Brother's original driver that prints it and the support status. The
brlaser-halftone filter produces the same print data as the original filter for
every model (compared on captured printer jobs; no printer was used), so the
filter name tells which original driver a model is equivalent to.

Support status:

- **Full**: the model offers every option of its original PPD.
- Otherwise the options of the original that the model does not offer are
  named; each links to a footnote at the end of this file that explains the
  feature. They are not implemented in brlaser-halftone yet.

Not supported for any model: custom page sizes and skipping blank pages. The
original filters of the 730 (53 models) and mode9 (1 model) families are not
supported, so their models are not offered.

Brother's LUT files are needed at run time for every model, see the README.
This table is generated from `supported-models.csv` by
`scripts/generate-supported-models.py`; do not edit it by hand.

| Model | Original filter | Support status |
| --- | --- | --- |
| DCP-1510 series | `rastertobrother1110` | Full |
| DCP-1600 series | `rastertobrother1210` | Full |
| DCP-1608 | `rastertobrother1210` | Full |
| DCP-1610NW series | `rastertobrother1210` | Full |
| DCP-1610W series | `rastertobrother1210` | Full |
| DCP-1618W | `rastertobrother1210` | Full |
| DCP-1619 | `rastertobrother1210` | Full |
| DCP-7010 | `rastertobrother2030` | Full |
| DCP-7020 | `rastertobrother2030` | Full |
| DCP-7025 | `rastertobrother2030` | Full |
| DCP-7030 | `rastertobrother2140` | Full |
| DCP-7040 | `rastertobrother2140` | Full |
| DCP-7045N | `rastertobrother2140` | Full |
| DCP-7055 | `rastertobrother2130` | Full |
| DCP-7055W | `rastertobrother2130` | Full |
| DCP-7057 | `rastertobrother2130` | Full |
| DCP-7057W | `rastertobrother2130` | Full |
| DCP-7060D | `rastertobrother2130` | Full |
| DCP-7065DN | `rastertobrother2130` | Full |
| DCP-7070DW | `rastertobrother2130` | Full |
| DCP-7080 | `rastertobrother2300` | Full |
| DCP-7080D | `rastertobrother2300` | Full |
| DCP-7090 | `rastertobrother2290` | Full |
| DCP-7095D | `rastertobrother2290` | Full |
| DCP-7180DN | `rastertobrother2300` | Full |
| DCP-7189DW | `rastertobrother2300` | Full |
| DCP-7190DN | `rastertobrother2290` | Full |
| DCP-7195DW | `rastertobrother2290` | Full |
| DCP-8060 | `rastertobrother5240` | Full |
| DCP-8065DN | `rastertobrother5240` | Full |
| DCP-8070D | `rastertobrother5340` | Full |
| DCP-8080DN | `rastertobrother5340` | Full |
| DCP-8085DN | `rastertobrother5340` | Full |
| DCP-8110D | `rastertobrother5450` | Full |
| DCP-8110DN | `rastertobrother5450` | Full |
| DCP-8112DN | `rastertobrother5450` | Full |
| DCP-8150DN | `rastertobrother5450` | Full |
| DCP-8152DN | `rastertobrother5450` | Full |
| DCP-8155DN | `rastertobrother5450` | Full |
| DCP-8157DN | `rastertobrother5450` | Full |
| DCP-8250DN | `rastertobrother5450` | Full |
| DCP-B7500D series | `rastertobrother2290` | Full |
| DCP-B7520DW series | `rastertobrother2290` | Full |
| DCP-B7530DN series | `rastertobrother2290` | Full |
| DCP-B7535DW series | `rastertobrother2290` | Full |
| DCP-L2500D series | `rastertobrother2300` | Full |
| DCP-L2510D series | `rastertobrother2290` | Full |
| DCP-L2520D series | `rastertobrother2300` | Full |
| DCP-L2520DW series | `rastertobrother2300` | Full |
| DCP-L2530DW series | `rastertobrother2290` | Full |
| DCP-L2535D series | `rastertobrother2290` | Full |
| DCP-L2535DW series | `rastertobrother2290` | Full |
| DCP-L2537DW | `rastertobrother2290` | Full |
| DCP-L2540DN series | `rastertobrother2300` | Full |
| DCP-L2540DW series | `rastertobrother2300` | Full |
| DCP-L2550DN series | `rastertobrother2290` | Full |
| DCP-L2550DW series | `rastertobrother2290` | Full |
| DCP-L2551DN series | `rastertobrother2290` | Full |
| DCP-L2560DW series | `rastertobrother2300` | Full |
| DCP-L5500D series | `rastertobrother5000` | Full |
| DCP-L5500DN series | `rastertobrother5000` | Full |
| DCP-L5502DN | `rastertobrother5000` | Full |
| DCP-L5600DN series | `rastertobrother5000` | Full |
| DCP-L5602DN | `rastertobrother5000` | Full |
| DCP-L5650DN series | `rastertobrother5000` | Full |
| DCP-L5652DN | `rastertobrother5000` | Full |
| DCP-L6600DW series | `rastertobrother5000` | Full |
| FAX-2810 | `rastertobrother2030` | Without Send Fax[^send-fax] |
| FAX-2810N | `rastertobrother2030` | Without Send Fax[^send-fax] |
| FAX-2820 | `rastertobrother2030` | Without Send Fax[^send-fax] |
| FAX-2840 | `rastertobrother2130` | Without Send Fax[^send-fax] |
| FAX-2845 | `rastertobrother2130` | Full |
| FAX-2890 | `rastertobrother2130` | Without Send Fax[^send-fax] |
| FAX-2920 | `rastertobrother2030` | Without Send Fax[^send-fax] |
| FAX-2930 | `rastertobrother2030` | Without Send Fax[^send-fax] |
| FAX-2940 | `rastertobrother2130` | Without Send Fax[^send-fax] |
| FAX-2950 | `rastertobrother2130` | Without Send Fax[^send-fax] |
| FAX-2990 | `rastertobrother2130` | Without Send Fax[^send-fax] |
| FAX-7860DW | `rastertobrother2130` | Without Send Fax[^send-fax] |
| FAX-L2700DN series | `rastertobrother2300` | Without Send Fax[^send-fax] |
| FAX-L2710DN | `rastertobrother2290` | Without Send Fax[^send-fax] |
| HL-1110 series | `rastertobrother1110P` | Full |
| HL-1200 series | `rastertobrother1200P` | Full |
| HL-1208 | `rastertobrother1200P` | Full |
| HL-1210W series | `rastertobrother1210` | Full |
| HL-1218W | `rastertobrother1210` | Full |
| HL-1240 series | `rastertobrother1030` | Without Sleep Time[^sleep-time] |
| HL-1250 series | `rastertobrother1030` | Without Sleep Time[^sleep-time] |
| HL-1270N series | `rastertobrother1030` | Without Sleep Time[^sleep-time] |
| HL-1430 series | `rastertobrother1030` | Without Sleep Time[^sleep-time] |
| HL-1435 series | `rastertobrother1030` | Without Sleep Time[^sleep-time] |
| HL-1440 series | `rastertobrother1030` | Without Sleep Time[^sleep-time] |
| HL-1450 series | `rastertobrother1030` | Without Sleep Time[^sleep-time] |
| HL-1470N series | `rastertobrother1030` | Without Sleep Time[^sleep-time] |
| HL-1650/1670N series | `rastertobrother1030` | Without Sleep Time[^sleep-time] |
| HL-1850/1870N series | `rastertobrother1030` | Without Sleep Time[^sleep-time] |
| HL-2030 series | `rastertobrother2030` | Without Sleep Time[^sleep-time] |
| HL-2040 series | `rastertobrother2030` | Without Sleep Time[^sleep-time] |
| HL-2045 series | `rastertobrother2030` | Without Sleep Time[^sleep-time] |
| HL-2070N series | `rastertobrother2030` | Without Sleep Time[^sleep-time] |
| HL-2075N series | `rastertobrother2030` | Without Sleep Time[^sleep-time] |
| HL-2130 series | `rastertobrother2130` | Without Sleep Time[^sleep-time] |
| HL-2140 series | `rastertobrother2140` | Without Sleep Time[^sleep-time] |
| HL-2150N series | `rastertobrother2140` | Without Sleep Time[^sleep-time] |
| HL-2170W series | `rastertobrother2140` | Without Sleep Time[^sleep-time] |
| HL-2220 series | `rastertobrother2130` | Without Sleep Time[^sleep-time] |
| HL-2230 series | `rastertobrother2130` | Without Sleep Time[^sleep-time] |
| HL-2240 series | `rastertobrother2130` | Without Sleep Time[^sleep-time] |
| HL-2240D series | `rastertobrother2130` | Without Sleep Time[^sleep-time], HQ 1200 two-sided printing[^hq-duplex] |
| HL-2250DN series | `rastertobrother2130` | Without Sleep Time[^sleep-time] |
| HL-2260 | `rastertobrother2300` | Without Sleep Time[^sleep-time] |
| HL-2260D | `rastertobrother2300` | Without Sleep Time[^sleep-time] |
| HL-2270DW series | `rastertobrother2130` | Without Sleep Time[^sleep-time] |
| HL-2280DW | `rastertobrother2130` | Full |
| HL-2290 | `rastertobrother2290` | Without Sleep Time[^sleep-time] |
| HL-2295D | `rastertobrother2290` | Without Sleep Time[^sleep-time] |
| HL-2560DN | `rastertobrother2300` | Without Sleep Time[^sleep-time] |
| HL-2569DW | `rastertobrother2300` | Without Sleep Time[^sleep-time] |
| HL-2590DN | `rastertobrother2290` | Without Sleep Time[^sleep-time] |
| HL-2595DW | `rastertobrother2290` | Without Sleep Time[^sleep-time] |
| HL-5030 series | `rastertobrother1030` | Without Sleep Time[^sleep-time] |
| HL-5040 series | `rastertobrother1030` | Without Sleep Time[^sleep-time] |
| HL-5050 series | `rastertobrother1030` | Without Sleep Time[^sleep-time] |
| HL-5070DN series | `rastertobrother1030` | Without Sleep Time[^sleep-time] |
| HL-5070N series | `rastertobrother1030` | Without Sleep Time[^sleep-time] |
| HL-5130 series | `rastertobrother1030` | Without Sleep Time[^sleep-time] |
| HL-5140 series | `rastertobrother1030` | Without Sleep Time[^sleep-time] |
| HL-5150D series | `rastertobrother1030` | Without Sleep Time[^sleep-time] |
| HL-5170DN series | `rastertobrother1030` | Without Sleep Time[^sleep-time] |
| HL-5240 series | `rastertobrother5240` | Without Sleep Time[^sleep-time] |
| HL-5250DN series | `rastertobrother5240` | Without Sleep Time[^sleep-time] |
| HL-5270DN series | `rastertobrother5240` | Without Sleep Time[^sleep-time] |
| HL-5280DW series | `rastertobrother5240` | Without Sleep Time[^sleep-time] |
| HL-5340D series | `rastertobrother5340` | Without Sleep Time[^sleep-time] |
| HL-5350DN series | `rastertobrother5340` | Without Sleep Time[^sleep-time] |
| HL-5370DW series | `rastertobrother5340` | Without Sleep Time[^sleep-time] |
| HL-5380DN series | `rastertobrother5340` | Without Sleep Time[^sleep-time] |
| HL-5440D series | `rastertobrother5450` | Without Sleep Time[^sleep-time] |
| HL-5450DN series | `rastertobrother5450` | Without Sleep Time[^sleep-time] |
| HL-5470DW series | `rastertobrother5450` | Without Sleep Time[^sleep-time] |
| HL-5580D | `rastertobrother5000` | Without Sleep Time[^sleep-time] |
| HL-5585D | `rastertobrother5000` | Without Sleep Time[^sleep-time] |
| HL-5590DN | `rastertobrother5000` | Without Sleep Time[^sleep-time] |
| HL-5595DN | `rastertobrother5000` | Without Sleep Time[^sleep-time] |
| HL-5595DNH | `rastertobrother5000` | Without Sleep Time[^sleep-time] |
| HL-6050 series | `rastertobrother5240` | Without Sleep Time[^sleep-time] |
| HL-6050D/DN series | `rastertobrother5240` | Without Sleep Time[^sleep-time] |
| HL-6050DN series | `rastertobrother5240` | Without Sleep Time[^sleep-time] |
| HL-6180DW series | `rastertobrother5450` | Without Sleep Time[^sleep-time] |
| HL-B2000D series | `rastertobrother2290` | Without Sleep Time[^sleep-time] |
| HL-B2050DN series | `rastertobrother2290` | Without Sleep Time[^sleep-time] |
| HL-B2080DW series | `rastertobrother2290` | Without Sleep Time[^sleep-time] |
| HL-L2300 series | `rastertobrother2300` | Without Sleep Time[^sleep-time] |
| HL-L2300D series | `rastertobrother2300` | Without Sleep Time[^sleep-time] |
| HL-L2305 series | `rastertobrother2300` | Without Sleep Time[^sleep-time] |
| HL-L2310D series | `rastertobrother2290` | Without Sleep Time[^sleep-time] |
| HL-L2315D series | `rastertobrother2300` | Without Sleep Time[^sleep-time] |
| HL-L2320D series | `rastertobrother2300` | Without Sleep Time[^sleep-time] |
| HL-L2325DW | `rastertobrother2290` | Without Sleep Time[^sleep-time] |
| HL-L2330D series | `rastertobrother2290` | Without Sleep Time[^sleep-time] |
| HL-L2335D series | `rastertobrother2290` | Without Sleep Time[^sleep-time] |
| HL-L2340D series | `rastertobrother2300` | Without Sleep Time[^sleep-time] |
| HL-L2350DW series | `rastertobrother2290` | Without Sleep Time[^sleep-time] |
| HL-L2357DW | `rastertobrother2290` | Without Sleep Time[^sleep-time] |
| HL-L2360D series | `rastertobrother2300` | Without Sleep Time[^sleep-time] |
| HL-L2370DN series | `rastertobrother2290` | Without Sleep Time[^sleep-time] |
| HL-L2370DW series | `rastertobrother2290` | Without Sleep Time[^sleep-time] |
| HL-L2371DN | `rastertobrother2290` | Without Sleep Time[^sleep-time] |
| HL-L2375DW series | `rastertobrother2290` | Without Sleep Time[^sleep-time] |
| HL-L2380DW series | `rastertobrother2300` | Full |
| HL-L2385DW series | `rastertobrother2290` | Without Sleep Time[^sleep-time] |
| HL-L2390DW | `rastertobrother2290` | Full |
| HL-L2395DW series | `rastertobrother2290` | Full |
| HL-L5000D series | `rastertobrother5000` | Without Sleep Time[^sleep-time] |
| HL-L5100DN series | `rastertobrother5000` | Without Sleep Time[^sleep-time] |
| HL-L5102DW | `rastertobrother5000` | Without Sleep Time[^sleep-time] |
| HL-L5200DW series | `rastertobrother5000` | Without Sleep Time[^sleep-time] |
| HL-L5202DW | `rastertobrother5000` | Without Sleep Time[^sleep-time] |
| HL-L6200DW series | `rastertobrother5000` | Without Sleep Time[^sleep-time] |
| HL-L6202DW | `rastertobrother5000` | Without Sleep Time[^sleep-time] |
| HL-L6250DN series | `rastertobrother5000` | Without Sleep Time[^sleep-time] |
| HL-L6250DW series | `rastertobrother5000` | Without Sleep Time[^sleep-time] |
| HL-L6300DW series | `rastertobrother5000` | Without Sleep Time[^sleep-time] |
| HL-L6400DW series | `rastertobrother5000` | Without Sleep Time[^sleep-time] |
| HL-L6402DW | `rastertobrother5000` | Without Sleep Time[^sleep-time] |
| HL-P2500 series | `rastertobrother1030` | Without Sleep Time[^sleep-time] |
| MFC-1810 series | `rastertobrother1110` | Without Send Fax[^send-fax] |
| MFC-1900 series | `rastertobrother1210` | Without Send Fax[^send-fax] |
| MFC-1906 | `rastertobrother1210` | Without Send Fax[^send-fax] |
| MFC-1908 | `rastertobrother1210` | Without Send Fax[^send-fax] |
| MFC-1910NW series | `rastertobrother1210` | Without Send Fax[^send-fax] |
| MFC-1910W series | `rastertobrother1210` | Without Send Fax[^send-fax] |
| MFC-1919NW | `rastertobrother1210` | Without Send Fax[^send-fax] |
| MFC-7220 | `rastertobrother2030` | Without Send Fax[^send-fax] |
| MFC-7225N | `rastertobrother2030` | Without Send Fax[^send-fax] |
| MFC-7240 | `rastertobrother2130` | Without Send Fax[^send-fax] |
| MFC-7290 | `rastertobrother2130` | Without Send Fax[^send-fax] |
| MFC-7320 | `rastertobrother2140` | Without Send Fax[^send-fax] |
| MFC-7340 | `rastertobrother2140` | Without Send Fax[^send-fax] |
| MFC-7345N | `rastertobrother2140` | Without Send Fax[^send-fax] |
| MFC-7360 | `rastertobrother2130` | Without Send Fax[^send-fax] |
| MFC-7360N | `rastertobrother2130` | Without Send Fax[^send-fax] |
| MFC-7362N | `rastertobrother2130` | Without Send Fax[^send-fax] |
| MFC-7365DN | `rastertobrother2130` | Without Send Fax[^send-fax] |
| MFC-7380 | `rastertobrother2300` | Without Send Fax[^send-fax] |
| MFC-7390 | `rastertobrother2290` | Without Send Fax[^send-fax] |
| MFC-7420 | `rastertobrother2030` | Without Send Fax[^send-fax] |
| MFC-7440N | `rastertobrother2140` | Without Send Fax[^send-fax] |
| MFC-7450 | `rastertobrother2140` | Without Send Fax[^send-fax] |
| MFC-7460DN | `rastertobrother2130` | Without Send Fax[^send-fax] |
| MFC-7470D | `rastertobrother2130` | Without Send Fax[^send-fax] |
| MFC-7480D | `rastertobrother2300` | Without Send Fax[^send-fax] |
| MFC-7490D | `rastertobrother2290` | Without Send Fax[^send-fax] |
| MFC-7820N | `rastertobrother2030` | Without Send Fax[^send-fax] |
| MFC-7840N | `rastertobrother2140` | Without Send Fax[^send-fax] |
| MFC-7840W | `rastertobrother2140` | Without Send Fax[^send-fax] |
| MFC-7860DN | `rastertobrother2130` | Without Send Fax[^send-fax] |
| MFC-7860DW | `rastertobrother2130` | Without Send Fax[^send-fax] |
| MFC-7880DN | `rastertobrother2300` | Without Send Fax[^send-fax] |
| MFC-7889DW | `rastertobrother2300` | Without Send Fax[^send-fax] |
| MFC-7890DN | `rastertobrother2290` | Without Send Fax[^send-fax] |
| MFC-7895DW | `rastertobrother2290` | Without Send Fax[^send-fax] |
| MFC-8370DN | `rastertobrother5340` | Without Send Fax[^send-fax] |
| MFC-8380DN | `rastertobrother5340` | Without Send Fax[^send-fax] |
| MFC-8460N | `rastertobrother5240` | Without Send Fax[^send-fax] |
| MFC-8480DN | `rastertobrother5340` | Without Send Fax[^send-fax] |
| MFC-8510DN | `rastertobrother5450` | Without Send Fax[^send-fax] |
| MFC-8512DN | `rastertobrother5450` | Without Send Fax[^send-fax] |
| MFC-8515DN | `rastertobrother5450` | Without Send Fax[^send-fax] |
| MFC-8520DN | `rastertobrother5450` | Without Send Fax[^send-fax] |
| MFC-8530DN | `rastertobrother5000` | Without Send Fax[^send-fax] |
| MFC-8535DN | `rastertobrother5000` | Without Send Fax[^send-fax] |
| MFC-8540DN | `rastertobrother5000` | Without Send Fax[^send-fax] |
| MFC-8660DN | `rastertobrother5240` | Without Send Fax[^send-fax] |
| MFC-8670DN | `rastertobrother5240` | Without Send Fax[^send-fax] |
| MFC-8680DN | `rastertobrother5340` | Without Send Fax[^send-fax] |
| MFC-8690DW | `rastertobrother5340` | Without Send Fax[^send-fax] |
| MFC-8710DW | `rastertobrother5450` | Without Send Fax[^send-fax] |
| MFC-8712DW | `rastertobrother5450` | Without Send Fax[^send-fax] |
| MFC-8810DW | `rastertobrother5450` | Without Send Fax[^send-fax] |
| MFC-8860DN | `rastertobrother5240` | Without Send Fax[^send-fax] |
| MFC-8870DW | `rastertobrother5240` | Without Send Fax[^send-fax] |
| MFC-8880DN | `rastertobrother5340` | Without Send Fax[^send-fax] |
| MFC-8890DW | `rastertobrother5340` | Without Send Fax[^send-fax] |
| MFC-8910DW | `rastertobrother5450` | Without Send Fax[^send-fax] |
| MFC-8912DW | `rastertobrother5450` | Without Send Fax[^send-fax] |
| MFC-8950DW | `rastertobrother5450` | Without Send Fax[^send-fax] |
| MFC-8952DW | `rastertobrother5450` | Without Send Fax[^send-fax] |
| MFC-B7700D | `rastertobrother2290` | Without Send Fax[^send-fax] |
| MFC-B7715DW series | `rastertobrother2290` | Without Send Fax[^send-fax] |
| MFC-B7720DN | `rastertobrother2290` | Without Send Fax[^send-fax] |
| MFC-L2680W | `rastertobrother2300` | Without Send Fax[^send-fax] |
| MFC-L2685DW | `rastertobrother2300` | Without Send Fax[^send-fax] |
| MFC-L2690DW | `rastertobrother2290` | Without Send Fax[^send-fax] |
| MFC-L2700D series | `rastertobrother2300` | Without Send Fax[^send-fax] |
| MFC-L2700DN series | `rastertobrother2300` | Without Send Fax[^send-fax] |
| MFC-L2700DW series | `rastertobrother2300` | Without Send Fax[^send-fax] |
| MFC-L2705DW | `rastertobrother2300` | Without Send Fax[^send-fax] |
| MFC-L2707DW | `rastertobrother2300` | Without Send Fax[^send-fax] |
| MFC-L2710DN series | `rastertobrother2290` | Without Send Fax[^send-fax] |
| MFC-L2710DW series | `rastertobrother2290` | Without Send Fax[^send-fax] |
| MFC-L2713DW | `rastertobrother2290` | Without Send Fax[^send-fax] |
| MFC-L2715D series | `rastertobrother2290` | Without Send Fax[^send-fax] |
| MFC-L2715DW series | `rastertobrother2290` | Without Send Fax[^send-fax] |
| MFC-L2717DW | `rastertobrother2290` | Without Send Fax[^send-fax] |
| MFC-L2720DN series | `rastertobrother2300` | Without Send Fax[^send-fax] |
| MFC-L2720DW series | `rastertobrother2300` | Without Send Fax[^send-fax] |
| MFC-L2730DN | `rastertobrother2290` | Without Send Fax[^send-fax] |
| MFC-L2730DW series | `rastertobrother2290` | Without Send Fax[^send-fax] |
| MFC-L2740DW series | `rastertobrother2300` | Without Send Fax[^send-fax] |
| MFC-L2750DW series | `rastertobrother2290` | Without Send Fax[^send-fax] |
| MFC-L2770DW series | `rastertobrother2290` | Without Send Fax[^send-fax] |
| MFC-L5700DN series | `rastertobrother5000` | Without Send Fax[^send-fax] |
| MFC-L5700DW series | `rastertobrother5000` | Without Send Fax[^send-fax] |
| MFC-L5702DW | `rastertobrother5000` | Without Send Fax[^send-fax] |
| MFC-L5750DW series | `rastertobrother5000` | Without Send Fax[^send-fax] |
| MFC-L5755DW series | `rastertobrother5000` | Without Send Fax[^send-fax] |
| MFC-L5800DW series | `rastertobrother5000` | Without Send Fax[^send-fax] |
| MFC-L5802DW | `rastertobrother5000` | Without Send Fax[^send-fax] |
| MFC-L5850DW series | `rastertobrother5000` | Without Send Fax[^send-fax] |
| MFC-L5900DW series | `rastertobrother5000` | Without Send Fax[^send-fax] |
| MFC-L5902DW | `rastertobrother5000` | Without Send Fax[^send-fax] |
| MFC-L6700DW series | `rastertobrother5000` | Without Send Fax[^send-fax] |
| MFC-L6702DW | `rastertobrother5000` | Without Send Fax[^send-fax] |
| MFC-L6750DW series | `rastertobrother5000` | Without Send Fax[^send-fax] |
| MFC-L6800DW series | `rastertobrother5000` | Without Send Fax[^send-fax] |
| MFC-L6900DW series | `rastertobrother5000` | Without Send Fax[^send-fax] |
| MFC-L6902DW | `rastertobrother5000` | Without Send Fax[^send-fax] |
| MFC-P2500 series | `rastertobrother1030` | Without Sleep Time[^sleep-time] |

[^send-fax]: **Send Fax** (`BROutput`): the original driver of fax and multifunction models offers *Send Fax* next to *Off* in the print dialog. With it the document is not printed but sent as a fax by the machine, and the filter then requests a 200 dpi 1-bit raster, the resolution of the fax path. brlaser-halftone only prints: the option is not offered, so faxing from the macOS print dialog is not possible (faxing at the machine itself is not affected). Not implemented yet.

[^sleep-time]: **Sleep Time** (`BRSleepTime`): the original driver of these models offers *Printer Default* or a number of minutes (the range depends on the filter, between 0 and 210) after which the printer goes to sleep, and sends it with the job (`@PJL SET AUTOSLEEP` and `TIMEOUTSLEEP`). brlaser-halftone does not offer the option, so the printer keeps its own sleep setting; printing is not affected. Not implemented yet.

[^hq-duplex]: **HQ 1200 with two-sided printing**: for the HL-2240D the original filter, which has the model name built in, sends the back side of each sheet first and adds `@PJL SET DXBACKSIDEFIRSTSENDMODE = ON` and `@PJL SET PCLCONPULSORYFFIGNOREMODE = ON` (probably because of the small printer memory). brlaser-halftone does not do this, so its PPD does not allow *HQ 1200* together with *Two-Sided Printing*; every other combination prints identically to the original.
