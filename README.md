# Joy-Con 2 Mission Control (stap 1: scanner)

Switch 1 homebrew (.nro) die via BLE zoekt of een Switch 2 Joy-Con zichtbaar is.

## Bouwen zonder devkitPro (GitHub Actions)

1. Maak een gratis account op github.com en maak een nieuwe repo (bijv. `joycon2-mission`).
2. Klik "Add file" > "Upload files" en sleep alle bestanden uit deze map erin
   (`source/`, `Makefile`, `.github/`). Klik "Commit changes".
   - Zie je `.github/workflows/build.yml` niet in de repo? Klik "Add file" > "Create new file",
     typ als naam `.github/workflows/build.yml` en plak de inhoud erin.
3. Ga naar het tabblad **Actions**. Het bouwen start vanzelf (ongeveer 2-4 minuten).
4. Open de afgeronde run, scroll naar **Artifacts** en download `joycon2-mission`.
5. Pak de zip uit. Zet `joycon2-mission.nro` op je SD-kaart in `/switch/`.

## Gebruiken

1. Start de app vanuit hbmenu.
2. Zet je Joy-Con 2 in koppelmodus (houd de SYNC-knop ingedrukt).
3. Kijk of er een groene regel met `*` verschijnt: dat is een Joy-Con 2.
4. Knoppen: A = lijst wissen, X = scan herstarten, Y = alles/alleen JC2, + = stoppen.

De app schrijft alles wat hij ziet naar `sdmc:/switch/joycon2-mission/log.txt`.
Stuur me dat bestand (of een foto van het scherm), dan weet ik of stap 2 kan.

## Bouwen met devkitPro op je pc

Installeer devkitPro (switch-dev) en run `make` in deze map.
