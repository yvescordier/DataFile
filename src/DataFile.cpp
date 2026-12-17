/**
 * @file DataFile.cpp
 * @brief Implémentation de la classe `DataFile` reposant sur l'encapsulation d'un membre `File` (`_file`)
 *        — en remplacement de l'ancienne dérivation de `SD`/`SDFile` pour une stabilité accrue —
 *        pour la lecture de nombres, la gestion des commentaires, des délimiteurs et du positionnement
 *        sur carte SD.
 *
 * @author Cordier Yves (conception initiale 24/04/2016)
 * @version 2.2 (11/12/2026)
 * @date 2016-2026
 * @license GNU General Public License (GPL)
 * @note Architecture par encapsulation (`File _file`) : plus stable que l'héritage direct des classes
 *       de la bibliothèque `SD` lors des ouvertures/fermetures successives et de la gestion du cycle
 *       de vie du descripteur.
 */

#include "DataFile.h"
#include <math.h>

/* ============================================================================
 * CONSTRUCTEURS, DESTRUCTEUR ET GESTION DU FICHIER ENCAPSULÉ
 * ============================================================================ */

/**
 * @brief Initialise un objet `DataFile` fermé avec désactivation des commentaires (`carComment = -1`).
 */
DataFile::DataFile(void)
  : _file(), carComment(-1)
{
}

/**
 * @brief Initialise un objet `DataFile` à partir d'une instance `SdFile` existante.
 * @param[in] f    Descripteur `SdFile` sous-jacent.
 * @param[in] name Nom associé au fichier.
 */
DataFile::DataFile(SdFile f, const char *name)
  : _file(f, name), carComment(-1)
{
}

/**
 * @brief Ferme le fichier SD lors de la destruction de l'instance `DataFile`.
 */
DataFile::~DataFile()
{
  close();
}

/**
 * @brief Ouvre le fichier `filename` sur la carte SD après fermeture d'un éventuel fichier ouvert.
 * @param[in] filename Chemin C du fichier à ouvrir.
 * @param[in] mode     Mode d'ouverture (`FILE_READ`, `FILE_WRITE`, etc.).
 * @return `true` si l'ouverture a réussi, `false` sinon.
 */
bool DataFile::open(const char *filename, uint8_t mode)
{
  /* Garde-fou : rejette les pointeurs nuls ou les chemins vides avant d'appeler SD.open() */
  if (filename == nullptr || filename[0] == '\0')
  {
    return false;
  }

  /* Ferme systématiquement tout fichier précédent pour éviter une fuite de descripteur SD */
  close();

  _file = SD.open(filename, mode);
  return static_cast<bool>(_file);
}

/**
 * @brief Surcharge d'ouverture acceptant une référence constante vers un `String` Arduino.
 * @param[in] filename Chemin du fichier à ouvrir.
 * @param[in] mode     Mode d'ouverture (`FILE_READ`, `FILE_WRITE`, etc.).
 * @return `true` si l'ouverture a réussi, `false` sinon.
 */
bool DataFile::open(const String &filename, uint8_t mode)
{
  if (filename.length() == 0)
  {
    return false;
  }
  return open(filename.c_str(), mode);
}

/**
 * @brief Ferme `_file` uniquement s'il est actuellement ouvert.
 */
void DataFile::close()
{
  if (_file)
  {
    _file.close();
  }
}

/**
 * @brief Vérifie si le descripteur `_file` est ouvert et valide.
 * @return `true` si ouvert, `false` sinon.
 */
bool DataFile::isOpen() const
{
  return static_cast<bool>(_file);
}

/**
 * @brief Opérateur de conversion booléenne testant l'état d'ouverture de `_file`.
 * @return `true` si ouvert, `false` sinon.
 */
DataFile::operator bool() const
{
  return static_cast<bool>(_file);
}

/**
 * @brief Retourne une référence vers l'objet `File` sous-jacent.
 * @return Référence sur `_file`.
 */
File& DataFile::rawFile()
{
  return _file;
}

/**
 * @brief Retourne le nombre d'octets restant à lire dans `_file`.
 * @return Nombre d'octets disponibles (`0` si fermé).
 */
int DataFile::available()
{
  if (!_file)
  {
    return 0;
  }
  return _file.available();
}

/**
 * @brief Positionne le curseur de lecture/écriture à l'offset `pos`.
 * @param[in] pos Position en octets depuis le début du fichier.
 * @return `true` si le déplacement réussit, `false` sinon.
 */
bool DataFile::seek(uint32_t pos)
{
  if (!_file)
  {
    return false;
  }
  return _file.seek(pos);
}

/**
 * @brief Replace le curseur de lecture/écriture au début du fichier (`0UL`).
 * @return `true` si le repositionnement réussit, `false` sinon.
 */
bool DataFile::rewind()
{
  return seek(0UL);
}

/**
 * @brief Détermine si la fin du fichier est atteinte en tenant compte d'un éventuel commentaire final.
 * @return `true` si aucun octet utile ne subsiste (`peekComment() <= 0`), `false` sinon.
 */
bool DataFile::eof()
{
  return (peekComment() <= 0);
}

/* ============================================================================
 * GESTION DES COMMENTAIRES, DÉLIMITEURS ET SAUTS DE LIGNE
 * ============================================================================ */

/**
 * @brief Configure le caractère déclencheur de commentaire de fin de ligne.
 * @param[in] c Code ASCII du caractère de commentaire, ou `-1` pour désactiver.
 */
void DataFile::setComment(int c)
{
  carComment = c;
}

/**
 * @brief Consulte le prochain octet non commenté du flux.
 * @details
 * Maintenance :
 * - Si le flux pointe sur `carComment`, tous les octets jusqu'à `CR` (13) ou `LF` (10) sont
 *   consommés afin d'exposer le caractère de fin de ligne lui-même (`13` ou `10`) au prochain `peek()`.
 * - Cela garantit que `skipeoln()` (qui attend `c == 10`) et `readComment()` (qui consomme la paire
 *   `CRLF` et renvoie `32`) voient bien le saut de ligne suivant le commentaire.
 * @return Code de l'octet suivant (`0..255`), ou `-1` en fin de fichier / fichier fermé.
 */
int DataFile::peekComment()
{
  if (!_file)
  {
    return -1;
  }

  int c = _file.peek();
  if (carComment < 0)
  {
    return c;
  }

  if (c == carComment)
  {
    /* Consomme tout le texte du commentaire jusqu'à rencontrer CR (13), LF (10) ou EOF (<= 0) */
    while ((c = _file.read()) > 0)
    {
      if (c == 13 || c == 10)
      {
        break;
      }
    }
    /* Retourne le caractère immédiatement après le saut de ligne ayant interrompu le commentaire */
    return _file.peek();
  }

  return c;
}

/**
 * @brief Lit et consomme le prochain octet utile en neutralisant commentaires et fins de ligne.
 * @details
 * Maintenance :
 * - Si un commentaire démarre à la position courante, avance jusqu'à `CR` (13) ou `LF` (10),
 *   absorbe un éventuel `LF` suivant un `CR` (format Windows `\r\n`), et retourne `' '` (32).
 * - Toute fin de ligne isolée (`10` ou `13`) est également convertie en espace (`32`) pour servir
 *   de délimiteur blanc homogène lors de la lecture de séries de nombres.
 * @return Caractère lu, `32` (`' '`) sur saut de ligne/commentaire, ou `-1` en fin de fichier.
 */
int DataFile::readComment()
{
  if (!_file)
  {
    return -1;
  }

  if (carComment < 0)
  {
    return _file.read();
  }

  int c = _file.peek();
  if (c == carComment)
  {
    /* Avance jusqu'au marqueur de fin de ligne (CR=13 ou LF=10) ou fin de fichier */
    while ((c = _file.read()) > 0)
    {
      if (c == 13 || c == 10)
      {
        break;
      }
    }
    /* Absorbe le LF d'une séquence CRLF (Windows) pour ne pas laisser un '\n' orphelin */
    if (c == 13 && _file.peek() == 10)
    {
      _file.read();
    }
    return 32; /* Retourne un espace séparateur */
  }

  c = _file.read();
  if (c == 10 || c == 13)
  {
    return 32; /* Normalise LF et CR en espace séparateur */
  }
  return c;
}

/**
 * @brief Ignore tous les caractères restants sur la ligne courante jusqu'au saut de ligne (`\n`).
 * @details
 * Maintenance : repose sur `peekComment()` et `readComment()` afin que tout caractère de commentaire
 * rencontré avant la fin de ligne soit correctement traversé sans bloquer la recherche du `LF` (`10`).
 */
void DataFile::skipeoln()
{
  int c;
  while (((c = peekComment()) > 0) && (c != 10))
  {
    readComment();
  }
  /* Consomme le '\n' final s'il est présent (cas normal hors EOF immédiat) */
  if (peekComment() == 10)
  {
    readComment();
  }
}

/**
 * @brief Avance jusqu'à la première occurrence du délimiteur `delim` sans le consommer.
 * @param[in] delim Caractère recherché.
 * @return `true` si `delim` est atteint, `false` si EOF est atteint auparavant.
 */
bool DataFile::skipUntil(char delim)
{
  int c;
  while ((c = peekComment()) > 0)
  {
    /* Cast en unsigned char pour éviter toute extension de signe négative sur les caractères étendus */
    if (c == static_cast<unsigned char>(delim))
    {
      return true;
    }
    readComment();
  }
  return false;
}

/**
 * @brief Avance jusqu'à `delim` et consomme ce délimiteur.
 * @param[in] delim Caractère recherché et franchi.
 * @return `true` si `delim` a été trouvé et consommé, `false` sinon.
 */
bool DataFile::skipAfter(char delim)
{
  if (!skipUntil(delim))
  {
    return false;
  }
  readComment(); /* Consomme le délimiteur laissé en tête par skipUntil() */
  return true;
}

/* ============================================================================
 * EXTRACTION DE NOMBRES ENTIERS ET FLOTTANTS
 * ============================================================================ */

/**
 * @brief Saute tous les caractères non numériques jusqu'au premier chiffre (ou `'-'` si `minus == true`).
 * @param[in] minus Indique si le signe moins `'-'` doit arrêter l'avance.
 */
void DataFile::skipNonNumeric(bool minus)
{
  bool continuer = true;
  int c;

  while (continuer && ((c = peekComment()) > 0))
  {
    bool estChiffre = (c >= '0') && (c <= '9');
    bool estSigneMoins = minus && (c == '-');

    if (!estChiffre && !estSigneMoins)
    {
      readComment();
    }
    else
    {
      continuer = false;
    }
  }
}

/**
 * @brief Lit une suite contiguë de chiffres décimaux et calcule sa valeur entière non signée.
 * @details
 * Maintenance :
 * - Si la séquence dépasse `0xFFFFFFFFUL` (`4294967295`), la valeur reste saturée au maximum
 *   représentable plutôt que de provoquer un débordement silencieux modulo 2^32, tandis que
 *   les chiffres restants continuent d'être consommés dans le flux.
 * @param[out] nbChiffresLus Compteur optionnel du nombre de chiffres valides traités.
 * @return Valeur entière accumulée (`0UL` si aucun chiffre n'est lu).
 */
unsigned long DataFile::readnumberpos(int *nbChiffresLus)
{
  unsigned long resultat = 0UL;
  int c;

  while ((c = peekComment()) > 0)
  {
    if ((c >= '0') && (c <= '9'))
    {
      unsigned long chiffre = static_cast<unsigned long>(c - '0');
      /* Garde-fou anti-overflow 32 bits : vérifie que resultat * 10 + chiffre <= 0xFFFFFFFFUL */
      if (resultat <= (0xFFFFFFFFUL - chiffre) / 10UL)
      {
        resultat = resultat * 10UL + chiffre;
      }
      if (nbChiffresLus != nullptr)
      {
        (*nbChiffresLus)++;
      }
      readComment();
    }
    else
    {
      break;
    }
  }

  return resultat;
}

/**
 * @brief Saute les caractères non numériques (y compris `'-'`) puis lit un entier non signé.
 * @return Entier positif lu (`0UL` si absent).
 */
unsigned long DataFile::readpos()
{
  skipNonNumeric(false);
  return readnumberpos();
}

/**
 * @brief Saute les caractères non numériques puis lit un entier relatif signé (`long`).
 * @details
 * Maintenance :
 * - Gère proprement la borne minimale `LONG_MIN` (`-2147483648` sur 32 bits) sans comportement
 *   indéfini lors de la négation en comparant `mag >= 2147483648UL` avant le cast en `long`.
 * - Attention : un `'-'` isolé (ex. `"--5"` ou `"- 5"`) appelle `readpos()` qui saute ensuite
 *   les caractères non numériques jusqu'au prochain chiffre.
 * @return Entier relatif lu (`0L` en fin de fichier).
 */
long DataFile::readlong()
{
  skipNonNumeric(true);

  int c = peekComment();
  if (c <= 0)
  {
    return 0L;
  }

  if (c == '-')
  {
    readComment();
    unsigned long mag = readpos();
    /* Saturation propre à LONG_MIN (-2147483648) pour éviter tout UB de dépassement signé */
    if (mag >= 2147483648UL)
    {
      return -2147483647L - 1L;
    }
    return -static_cast<long>(mag);
  }

  return static_cast<long>(readpos());
}

/**
 * @brief Lit un nombre à virgule flottante (`float`), incluant la partie décimale et l'exposant.
 * @details
 * Maintenance :
 * - Utilise `double` en interne pendant l'accumulation pour limiter les erreurs d'arrondi avant
 *   la conversion finale en `float` (sur AVR, `double` est un alias 32 bits de `float`, tandis que
 *   sur Arduino Due / ARM Cortex-M3, `double` offre une précision 64 bits).
 * - Note : si le nombre commence directement par un séparateur décimal sans zéro initial (ex. `".5"`),
 *   `readlong()` consommera le séparateur via `skipNonNumeric(true)` ; privilégier `"0.5"` ou
 *   `readfloatln(float&, bool&)` pour les entrées sans zéro initial.
 * @param[in] decimalSeparateur Séparateur décimal attendu (`'.'` par défaut).
 * @return Valeur flottante extraite (`0.0f` en l'absence de nombre).
 */
float DataFile::readfloat(char decimalSeparateur)
{
  long partieEntiere = readlong();
  bool estNegatif = (partieEntiere < 0);

  double valeurAbs = (partieEntiere < 0) ? -static_cast<double>(partieEntiere) : static_cast<double>(partieEntiere);

  int c = peekComment();

  /* Extraction de la partie fractionnaire si le séparateur décimal suit immédiatement */
  if (c == static_cast<unsigned char>(decimalSeparateur))
  {
    readComment();
    int rangDecimale = 1;
    while ((c = peekComment()) > 0)
    {
      if ((c >= '0') && (c <= '9'))
      {
        valeurAbs += static_cast<double>(c - '0') * pow(10.0, -rangDecimale);
        rangDecimale++;
        readComment();
      }
      else
      {
        break;
      }
    }
  }

  /* Extraction de l'exposant scientifique éventuel ('e' ou 'E', signé '+'/'-' ou non signé) */
  if ((c == 'E') || (c == 'e'))
  {
    readComment();

    int signeExpo = 1;
    c = peekComment();
    if (c == '-')
    {
      signeExpo = -1;
      readComment();
    }
    else if (c == '+')
    {
      signeExpo = 1;
      readComment();
    }

    unsigned long magExpo = readnumberpos();
    int expo = signeExpo * static_cast<int>(magExpo);

    if (expo != 0)
    {
      valeurAbs *= pow(10.0, static_cast<double>(expo));
    }
  }

  double resultat = estNegatif ? -valeurAbs : valeurAbs;
  return static_cast<float>(resultat);
}

/**
 * @brief Lit un réel via `readfloat()` puis consomme la fin de la ligne courante.
 * @return Valeur flottante lue (`0.0f` si absente ou erreur).
 */
float DataFile::readfloatln()
{
  float res = readfloat();
  skipeoln();
  return res;
}

/**
 * @brief Lit un réel avec détection explicite de validité et avance à la ligne suivante.
 * @details
 * Maintenance :
 * - Contrairement à `readfloat()`, cette surcharge distingue explicitement une valeur `0.0f`
 *   valide (ex. `"0.0"`) d'une ligne vide ou purement commentée (`ok = false`), et supporte
 *   les écritures sans zéro initial (ex. `".25"` ou `"-.25"`) ainsi que `'.'` et `','`.
 * - Attention : `skipNonNumeric(true)` peut traverser un saut de ligne si la ligne courante
 *   ne contient aucun chiffre avant de trouver un nombre sur une ligne suivante.
 * @param[out] valeur Valeur flottante extraite (`0.0f` si échec).
 * @param[out] ok     `true` si au moins un chiffre entier ou décimal a été lu, `false` sinon.
 * @return Identique à `ok`.
 */
bool DataFile::readfloatln(float &valeur, bool &ok)
{
  valeur = 0.0f;
  ok = false;

  skipNonNumeric(true);
  int c = peekComment();
  if (c <= 0)
  {
    skipeoln();
    return false;
  }

  /* Détection du signe négatif éventuel en tête du nombre */
  bool estNegatif = false;
  if (c == '-')
  {
    estNegatif = true;
    readComment();
  }

  /* Lecture de la partie entière (peut contenir 0 chiffre dans le cas ".5") */
  int chiffresEntiers = 0;
  unsigned long magEntier = readnumberpos(&chiffresEntiers);
  double valeurAbs = static_cast<double>(magEntier);

  /* Lecture de la partie décimale (accepte indifféremment '.' et ',') */
  int chiffresDec = 0;
  c = peekComment();
  if (c == '.' || c == ',')
  {
    readComment();
    int rangDecimale = 1;
    while ((c = peekComment()) > 0)
    {
      if ((c >= '0') && (c <= '9'))
      {
        valeurAbs += static_cast<double>(c - '0') * pow(10.0, -rangDecimale);
        rangDecimale++;
        chiffresDec++;
        readComment();
      }
      else
      {
        break;
      }
    }
  }

  /* Lecture de l'exposant scientifique éventuel */
  if ((c == 'E') || (c == 'e'))
  {
    readComment();
    int signeExpo = 1;
    c = peekComment();
    if (c == '-')
    {
      signeExpo = -1;
      readComment();
    }
    else if (c == '+')
    {
      signeExpo = 1;
      readComment();
    }
    int chiffresExpo = 0;
    unsigned long magExpo = readnumberpos(&chiffresExpo);
    if (chiffresExpo > 0)
    {
      int expo = signeExpo * static_cast<int>(magExpo);
      if (expo != 0)
      {
        valeurAbs *= pow(10.0, static_cast<double>(expo));
      }
    }
  }

  /* Avance systématiquement jusqu'à la fin de la ligne courante */
  skipeoln();

  /* Valide uniquement si au moins un chiffre significatif a été trouvé dans la mantisse */
  if ((chiffresEntiers + chiffresDec) == 0)
  {
    valeur = 0.0f;
    ok = false;
    return false;
  }

  double resultat = estNegatif ? -valeurAbs : valeurAbs;
  valeur = static_cast<float>(resultat);
  ok = true;
  return true;
}

/**
 * @brief Lit un entier relatif via `readlong()` puis consomme le reste de la ligne courante.
 * @return Entier relatif lu (`0L` en cas d'absence/erreur).
 */
long DataFile::readlongln()
{
  long res = readlong();
  skipeoln();
  return res;
}

/**
 * @brief Lit un entier non signé via `readpos()` puis consomme le reste de la ligne courante.
 * @return Entier positif lu (`0UL` en cas d'absence/erreur).
 */
unsigned long DataFile::readposln()
{
  unsigned long res = readpos();
  skipeoln();
  return res;
}
