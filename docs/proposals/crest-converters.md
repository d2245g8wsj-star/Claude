# Crest: converterstanden

**Stand: voorstel, niet gebouwd.** Berekend met `crest-converters.py`; er is geen
converter gemeten.

## Wat bekend is

| Converter | Gepubliceerd | Niet gepubliceerd |
| --- | --- | --- |
| Lavry AD122-96 | Soft Saturation, digitaal, per sample: +3 dB tot -6 dBFS of +6 dB tot -12 dBFS, daarboven een exponentiele bandcurve ([handleiding](https://www.manualslib.com/manual/735201/Lavry-Ad122-96-Mark-Iii.html?page=20)). THD+N 0,0012 % | gedrag bij echte oversturing |
| Dangerous Convert-AD+ | THD+N < 0,005 %; transformatoren met eigen kernverzadiging; Emphasis: shelf vanaf 300 Hz, +1 tot +2 dB, met tweede harmonische ([gids](https://www.masteringworks.com/wp-content/uploads/2017/10/Convert-AD-Manual.pdf), [handleiding](https://www.manualslib.com/manual/1337071/Dangerous-Music-Convert-Ad-Plus.html)) | clipcurve, verzadiging van de trafo |
| Burl B2 Bomber | trafo-ingang, klasse A zonder tegenkoppeling; THD+N -94 dB op -1 dBFS ([handleiding](https://burlaudio.com/wp-content/uploads/2015/10/B2_ADC_DAC_Manual_Final_150511.pdf)) | gedrag boven 0 dBFS |
| Apogee Soft Limit | analoog, begint op -4 of -2 dBFS, attack en release vrijwel nul ([Apogee](https://knowledge.apogeedigital.com/symphony-i/o-using-soft-limit)) | vorm van de curve |

De formule van de Lavry-curve komt uit een
[reconstructie](https://github.com/nagualcode/sunbliss) die 0,03 dB rms van de
grafiek in de handleiding zegt te liggen. Zelf niet tegen de grafiek nagerekend.

## Hoe dicht de huidige curves bij Soft Saturation komen

Grootste afwijking tot 0 dBFS, alleen de curve (Colour, Harmonics, Adapt op 0, Ceiling 0):

| | +3 dB | +6 dB |
| --- | --- | --- |
| SILK | 0,09 dB (Knee 4,0) | 0,12 dB (Knee 10,3) |
| GLASS | 0,18 dB (Knee 7,6) | 0,52 dB (Knee 24) |

## Bouwen

- Een aparte parameter "Converter" (OFF, GOLD, DANGER, IRON, SOFT). Namen toevoegen
  aan Character verschuift de automatisering van bestaande sessies.
- Een toetsenrij op het paneel; dat vraagt een nieuwe render.
- Alleen wat gemeten is mag "gemodelleerd naar" heten; de rest is "in de geest van".
