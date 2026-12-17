/**
 * @file ExempleDataFile.ino
 * @brief Exemple complet d'utilisation de la librairie `DataFile` (v1.1) sur carte SD
 * illustrant les 3 modes d'ouverture (`const char (&)[N]`, `const String &` et `const char *`).
 * @note Licence : GNU General Public License (GPL).
 */

#include <SD.h>
#include <DataFile.h>

const uint8_t SD_CS_PIN = 4;

// 1) Tableau de caractères (sans pointeur, déduction automatique de taille N)
char cheminTableau[] = "/MESURES.TXT";

// 2) Objet String Arduino (passé par référence constante sans pointeur)
String cheminString = "/MESURES.TXT";

// 3) Pointeur C classique vers une chaîne constante
const char *cheminPointeur = "/MESURES.TXT";

template <size_t N>
bool preparerFichierExemple(const char (&path)[N])
{
  if (SD.exists(path))
  {
    SD.remove(path);
  }

  File f = SD.open(path, FILE_WRITE);
  if (!f)
  {
    Serial.println(F("Erreur : impossible de creer le fichier d'exemple sur la carte SD."));
    return false;
  }

  f.println(F("# Fichier d'exemple DataFile v1.1"));
  f.println(F("12 # nombre d'echantillons"));
  f.println(F("-45 # offset relatif"));
  f.println(F("21.75 # temperature (point)"));
  f.println(F("1,013 # pression (virgule)"));
  f.println(F("0.0 # valeur nulle"));
  f.println(F("   # commentaire seul"));
  f.println(F("CAPTEUR_A; -12.5 ; 3.40e+2"));

  f.close();
  return true;
}

void lireAvecInstanceOuverte(DataFile &df, const __FlashStringHelper *libelleMode)
{
  Serial.println();
  Serial.print(F("--- Lecture via mode : "));
  Serial.print(libelleMode);
  Serial.println(F(" ---"));

  df.setComment('#');

  unsigned long nbEchantillons = df.readposln();
  long offset = df.readlongln();
  float temperature = df.readfloatln();
  float pression = df.readfloat(',');
  df.skipeoln();

  float val = 0.0f;
  bool ok = false;
  df.readfloatln(val, ok);
  Serial.print(F("Ligne '0.0' -> ok="));
  Serial.print(ok ? F("true") : F("false"));
  Serial.print(F(", val="));
  Serial.println(val, 3);

  df.readfloatln(val, ok);
  Serial.print(F("Ligne commentaire seul -> ok="));
  Serial.print(ok ? F("true") : F("false"));
  Serial.print(F(", val="));
  Serial.println(val, 3);

  if (df.skipAfter(';'))
  {
    float mesure1 = df.readfloat('.');
    Serial.print(F("Mesure 1 : "));
    Serial.println(mesure1, 2);
  }

  if (df.skipAfter(';'))
  {
    float mesure2 = df.readfloatln();
    Serial.print(F("Mesure 2 : "));
    Serial.println(mesure2, 2);
  }

  Serial.print(F("Echantillons="));
  Serial.print(nbEchantillons);
  Serial.print(F(", Offset="));
  Serial.print(offset);
  Serial.print(F(", Temp="));
  Serial.print(temperature, 2);
  Serial.print(F(", Pression="));
  Serial.println(pression, 3);

  df.close();
}

void testerLesTroisModesOuverture()
{
  DataFile df;

  if (df.open(cheminTableau, FILE_READ))
  {
    lireAvecInstanceOuverte(df, F("1. Tableau char[] sans pointeur"));
  }

  if (df.open(cheminString, FILE_READ))
  {
    lireAvecInstanceOuverte(df, F("2. Objet String sans pointeur"));
  }

  if (df.open(cheminPointeur, FILE_READ))
  {
    lireAvecInstanceOuverte(df, F("3. Pointeur const char *"));
  }
}

void setup()
{
  Serial.begin(115200);
  while (!Serial) {}

  if (!SD.begin(SD_CS_PIN))
  {
    Serial.println(F("Echec de SD.begin()."));
    return;
  }

  if (preparerFichierExemple(cheminTableau))
  {
    testerLesTroisModesOuverture();
  }
}

void loop() {}
