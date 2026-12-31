# Mon arrosage
## Utiliser
1. Décompressez le zip.
2. Double-cliquez sur index.html (ouvrir avec Chrome ou Edge).
3. Suivez les étapes à l'écran.
Si la carte n'apparaît pas : câble USB de données, et pilote CH340 pour les cartes compatibles.

## Mettre sur GitHub
1. github.com > New repository > nom : arrosage > Public > Create.
2. "uploading an existing file" : glissez index.html, LISEZMOI.md et le dossier arrosage > Commit changes.
3. Settings > Pages > Branch : main, / (root) > Save. L'adresse de l'application s'affiche après quelques minutes.

## Câblage
Sondes A0 à A7, relais D3 D4 D6 D7 D8 D10 D11 D12, flotteur D2-GND, voyant D5, servo D9.
100 kOhm entre chaque sonde et GND. Une diode 1N4007 par vanne. Module relais actif à l'état bas.
Attention : ce câblage diffère de celui du plan PDF et du guide.
