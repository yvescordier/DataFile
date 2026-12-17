# DataFile (v2.2)

Bibliothèque Arduino permettant de lire des valeurs numériques (entiers non signés, entiers signés et nombres flottants, y compris en notation scientifique et avec séparateur virgule ou point) depuis des fichiers texte stockés sur carte SD, tout en gérant les commentaires de ligne, les sauts de ligne, les délimiteurs et le positionnement dans le flux.

## Fonction de la bibliothèque

Depuis la version **2.2**, `DataFile` repose sur l'encapsulation d'un membre `File` (`_file`) par composition plutôt que sur l'héritage direct des classes `SD`/`SDFile`, afin d'offrir une meilleure stabilité (notamment sur Arduino Due) lors des ouvertures, fermetures et repositionnements :

- **Extraction numérique :** `readpos()` / `readposln()` (`unsigned long`), `readlong()` / `readlongln()` (`long`), `readfloat(decimalSeparateur = '.')` / `readfloatln()` (`float`) et `readfloatln(valeur, ok)` (acceptant `.` et `,` ainsi que les décimaux sans zéro initial comme `.25`) pour distinguer explicitement une valeur valide `0.0f` d'une ligne sans donnée numérique.
- **Commentaires et sauts de ligne :** `setComment(c)` (ex. `'#'`) ignore tout texte jusqu'à la fin de ligne (`CR`/`LF`), `peekComment()` et `readComment()` gèrent la lecture filtrée, et `skipeoln()` consomme la fin de la ligne courante.
- **Navigation et positionnement :** `skipUntil(delim)`, `skipAfter(delim)`, `skipNonNumeric(minus)`, `seek(pos)`, `rewind()`, `available()`, `eof()`, `isOpen()`, `close()` et `rawFile()`.
- **Ouverture flexible (`open`) :** prend en charge l'ouverture sans pointeur via un tableau/littéral `const char (&filename)[N]` ou une référence `const String &filename`, en plus de la surcharge classique `const char *filename`.

## Installation dans l'IDE Arduino

1. Téléchargez l'archive ZIP de la bibliothèque `DataFile` et extrayez-la afin d'obtenir le dossier **`DataFile`** contenant :
   - `library.properties`
   - `LICENSE`
   - `keywords.txt`
   - `README.md`
   - `src/DataFile.h` et `src/DataFile.cpp`
   - `examples/ExempleDataFile/ExempleDataFile.ino`
2. Copiez le dossier **`DataFile`** dans le répertoire `libraries/` de votre carnet de croquis Arduino :
   - **Windows :** `Documents\Arduino\libraries\DataFile`
   - **macOS :** `~/Documents/Arduino/libraries/DataFile`
   - **Linux :** `~/Arduino/libraries/DataFile`
3. Redémarrez l'IDE Arduino si celui-ci était déjà ouvert.
4. Dans l'IDE Arduino, ouvrez l'exemple via **Fichier → Exemples → DataFile → ExempleDataFile**, puis incluez la bibliothèque dans vos propres croquis :

    #include <SD.h>
    #include <DataFile.h>

## Broche Chip Select (`CS`) selon la carte ou le shield

Le choix de la broche `CS` (passée à `SD.begin(SD_CS_PIN)`) dépend du câblage de votre module/shield SD et de l'architecture de la carte :

| Carte / Shield / Module                                  | Broche `CS` usuelle / par défaut | Remarques importantes                                                                                                        |
| :------------------------------------------------------- | :------------------------------- | :--------------------------------------------------------------------------------------------------------------------------- |
| **Arduino MKR Zero** (lecteur microSD intégré)           | `SDCARD_SS_PIN` (broche `28`)    | Lecteur microSD intégré ; `SDCARD_SS_PIN` est défini par le cœur SAMD.                                                       |
| **Arduino Ethernet Shield / Ethernet Shield 2**          | `4` (pour la carte SD)           | La broche `10` sélectionne le contrôleur Ethernet ; maintenez `10` en `OUTPUT` (et `HIGH` si Ethernet n'est pas utilisé). |
| **Arduino Uno / Nano / Leonardo** + module SD externe    | `4` ou `10` (`SS`)               | Vérifiez le marquage `CS` sur votre module ; sur AVR, gardez la broche `SS` matérielle (`10`) en `OUTPUT` en mode maître SPI. |
| **Arduino Mega 2560** + module SD externe                | `4` ou `53` (`SS`)               | Sur Mega, la broche `SS` matérielle est `53` (SPI matériel sur `50` MISO, `51` MOSI, `52` SCK).                              |
| **Arduino Due** + module/shield SD                       | `4` (ou broche dédiée du shield) | Logique **3,3 V** : n'appliquez pas de `5 V` directement sur les broches de la carte Due.                                      |
## Auteur et ressources

* **Auteur** : Cordier Yves (2020–2026)
* **Site web** : [https://altituduino.com](https://altituduino.com)
* **Dépôt Git** : `https://github.com/yvescordier/DataFile.git`
* **Licence** : GNU General Public License (GPL v3)
## Licence

Distribué sous licence **GNU General Public License (GPLv3)** (conception initiale par Cordier Yves, 24/04/2016 ; version 2.2, 11/12/2026).
