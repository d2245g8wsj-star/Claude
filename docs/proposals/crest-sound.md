# Crest: voorstel voor code en klank

**Stand: deel 1 is uitgevoerd in 0.13.0 (testbuild).** Deel 2 en 3 zijn nog een
voorstel.

Gemeten aan Crest 0.12.0 (de audiocode is die van 0.10.0), 48 kHz, tenzij anders
vermeld. "Prototype" is een offline berekening met
ideale filters; de plugin zelf zal daar iets onder blijven.

## 1. Fouten

| Wat | Gemeten | Oorzaak |
| --- | --- | --- |
| **Bias doet geen even harmonischen als Link aan staat** (de standaard) | 2e harmonische -242 dBc met Link, -51 dBc zonder | het gelinkte pad geeft de shaper alleen de grootte van de piek, nooit het teken |
| **Word is een bit te grof** | 24, 20 en 16 leveren 23, 19 en 15 bit | stapgrootte is 2 / 2^(bits-1), moet 2 / 2^bits zijn |
| **SHAPED dither maakt meer hoorbare ruis dan TPDF** | 20 Hz - 4 kHz: SHAPED -92 dBFS, TPDF -98 dBFS | het teken van de foutterugkoppeling is omgedraaid |
| **TP Safe brengt aliasing terug** (standaard aan) | 5 kHz, +6 dB: 4x gaat van -55 naar -33 dBc, 16x van -79 naar -37 dBc | klemt na de oversampling, op de gewone samplerate |
| **TP Safe is geen true peak** | tot 1,8 dB boven de ceiling bij 4x | klemt samples, niet wat ertussen ligt |
| **Klik bij wisselen van oversampling en sprong bij Colour** | sprong van -4 en -26 dB, tegen -77 dB in rust | instellingen springen per blok, zonder overgang |

De tests misten Word omdat ze dezelfde formule gebruiken als de code. Breakwater
heeft dezelfde regels in zijn `Quantizer.h`; daar is het nog niet nagemeten.

## 2. Schonere clipper

Aliasing van een 5 kHz-toon op +6 dB, en true peak boven de ceiling op drums:

| | Aliasing | True peak |
| --- | --- | --- |
| Nu: 4x met TP Safe (prototype van de huidige keten) | -37 dBc | +1,6 dB |
| 4x met ADAA | -106 dBc | +2,1 dB |
| 8x met ADAA en bandbegrensde piekcorrectie | -72 dBc | +0,2 dB |

- **ADAA** (antiderivative anti-aliasing), alleen op het deel dat wordt
  weggehaald: onder de ceiling blijft het signaal onaangeroerd.
- **TP Safe opnieuw**: de overschrijding wordt in het oversampled domein
  bandbegrensd teruggenomen in plaats van afgekapt.
- **64 bit** intern en vloeiende overgangen voor elke regelaar.

## 3. Klank

Nog niet geprototypeerd; hier beslissen je oren.

- **CONVERTER als vijfde karakter**: de ingangstrap van een AD-converter die net
  te hard wordt aangestuurd, met een herstel van enkele microseconden na elke clip.
- **Colour met geheugen**: een koppelcondensator die bij lang clippen verschuift,
  zodat de even harmonischen opkomen en wegsterven met de muziek. Nu is het een
  vaste curve met een vaste demping van het hoog.
- **Colour in dB** en gelijk in niveau bij elke ceiling. Nu hangt de kleuring af
  van de afstand tot de ceiling.

## 4. Aanpak

1. Fouten uit deel 1, met tests die ze echt vangen.
2. Deel 2. Dit verandert de klank: oude sessies houden de oude motor tot je omzet.
3. Deel 3 als aparte testbuild naast deel 2, om blind te vergelijken.

Metingen: `crest-measure.cpp` (linkt tegen de plugin, zoals `tools/Snapshot.cpp`),
prototype: `crest-prototype.py` (numpy).
