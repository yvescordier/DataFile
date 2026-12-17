/**
 * @file DataFile.h
 * @brief Déclaration de la classe `DataFile` (fonctionnant par encapsulation d'un membre `File _file`
 *        plutôt que par dérivation de `SD`/`SDFile`) pour la lecture de valeurs numériques (entiers
 *        et flottants) depuis des fichiers texte sur carte SD avec gestion des commentaires de ligne,
 *        délimiteurs et positionnement.
 *
 * @author Cordier Yves (conception initiale 24/04/2016)
 * @version 2.2 (11/12/2026)
 * @date 2016-2026
 * @license GNU General Public License (GPL)
 *
 * @warning **Changement d'architecture (encapsulation vs dérivation) :**
 *          Depuis la refonte v2.2, `DataFile` ne fonctionne plus par **dérivation** (héritage public
 *          de `File` / `SDFile` avec copie brute mémoire de type `memcpy(this, ...)`), mais par
 *          **encapsulation** d'un membre privé/protégé `File _file`. Cette approche par composition
 *          est nettement **plus stable** : elle évite les corruptions d'état interne, les problèmes
 *          de cycle de vie et les réaffectations hasardeuses de descripteur liées à l'implémentation
 *          de la bibliothèque `SD` standard d'Arduino (wrapper d'un ancien `SdFat`, notamment sur
 *          Arduino Due).
 *
 * @note
 * ============================================================================
 * HISTORIQUE DES VERSIONS
 * ============================================================================
 * - v1.0 (24/04/2016) : Conception initiale par Yves Cordier (par dérivation de `SDFile`, lecture
 *   d'entiers positifs/relatifs et de réels avec commentaires de ligne optionnels).
 * - v1.1 (11/12/2026) : Correction des défauts de maintenance et d'analyse (`readposln()`, retour
 *   explicite `0L` dans `readlong()`, gestion de `'e'`/`'E'` et des signes `'+'`/`'-'` sur
 *   l'exposant dans `readfloat()`, normalisation des fins de ligne `CR`/`LF`), ajout des aides
 *   (`available()`, `seek()`, `rewind()`, `skipUntil()`, `skipAfter()`,
 *   `readfloat(char decimalSeparateur = '.')`, `readfloatln(float &valeur, bool &ok)`), et
 *   surcharges `open()` par référence (`const char (&)[N]` et `const String &`).
 * - v2.2 (11/12/2026) : Abandon de l'héritage/dérivation de `SD`/`SDFile` au profit d'une
 *   **encapsulation** (`File _file`), beaucoup plus stable sur Arduino/Due ; consolidation
 *   documentaire Doxygen et ajout des annotations de maintenance internes (invariants de lecture
 *   `CR`/`LF`, saturation `uint32_t`/`int32_t`, comportements limites des méthodes d'extraction).
 */

#ifndef __DATAFILE_H__
#define __DATAFILE_H__

#include <stddef.h>

#ifndef __SD_H__  /**< Inclusion automatique de la bibliothèque SD si non encore incluse */
#include <SD.h>
#endif

/**
 * @class DataFile
 * @brief Lecteur de valeurs numériques (entiers non signés, entiers signés et flottants)
 * encapsulant un objet `File` de la bibliothèque `SD` avec filtrage optionnel des commentaires.
 *
 * @details
 * - Encapsule un membre `_file` de type `File` offrant un cycle de vie explicite
 *   (`open()`, `close()`, `isOpen()`) sans copie brute de structure interne.
 * - Par défaut, aucun caractère de commentaire n'est actif (`carComment = -1`).
 * - Lorsque `setComment(c)` est défini (ex. `'#'`), tout texte compris entre `carComment` et la fin
 *   de ligne (`\r` ou `\n`) est ignoré par `peekComment()` et `readComment()`.
 * - Les méthodes suffixées `ln` (`readposln()`, `readlongln()`, `readfloatln()`) consomment en outre
 *   le reste de la ligne courante après extraction de la valeur.
 * - Aucune allocation dynamique (`String` ou `new`) n'est effectuée dans les routines d'analyse.
 */
class DataFile
{
protected:
  /**
   * @brief Objet fichier encapsulé gérant l'accès bas niveau à la carte SD.
   */
  File _file;

  /**
   * @brief Caractère déclenchant un commentaire jusqu'à la fin de ligne (`-1` = désactivé).
   * @note Type `int` requis pour distinguer un octet valide (`0..255`) de la désactivation (`-1`).
   */
  int carComment = -1;

public:
  /**
   * @brief Constructeur par défaut créant une instance non ouverte (`carComment = -1`).
   */
  DataFile(void);

  /**
   * @brief Construit une instance `DataFile` à partir d'un `SdFile` et d'un nom.
   * @note Conservé uniquement pour la compatibilité ascendante avec d'anciens croquis.
   * @param[in] f    Structure `SdFile` sous-jacente.
   * @param[in] name Nom associé au fichier.
   */
  DataFile(SdFile f, const char *name);

  /**
   * @brief Destructeur : ferme proprement `_file` si ouvert afin d'éviter toute fuite de
   * descripteur ou perte de tampon en écriture.
   */
  ~DataFile();

  /**
   * @brief Ouvre un fichier sur la carte SD à partir d'un chemin C (`const char *`).
   * @pre `SD.begin(...)` doit avoir été appelé avec succès au préalable.
   * @details Ferme proprement un éventuel fichier déjà ouvert sur cette instance avant d'ouvrir
   * `filename` via `SD.open()`.
   * @param[in] filename Chemin du fichier sur la carte SD (ex. `"/DONNEES.TXT"`).
   * @param[in] mode     Mode d'ouverture (`FILE_READ` par défaut, ou `FILE_WRITE`).
   * @return `true` si l'ouverture a réussi, `false` si le chemin est vide/nul ou si `SD.open()` échoue.
   */
  bool open(const char *filename, uint8_t mode = FILE_READ);

  /**
   * @brief Surcharge d'ouverture sans pointeur pour un tableau de caractères ou littéral (`char[N]`).
   * @details Déduit automatiquement la taille `N` à la compilation sans allocation dynamique.
   * @tparam N Taille du tableau de caractères incluant le terminateur nul `'\0'`.
   * @param[in] filename Référence constante vers le tableau contenant le chemin du fichier.
   * @param[in] mode     Mode d'ouverture (`FILE_READ` par défaut, ou `FILE_WRITE`).
   * @return `true` si l'ouverture a réussi, `false` sinon.
   */
  template <size_t N>
  bool open(const char (&filename)[N], uint8_t mode = FILE_READ)
  {
    /* Maintenance : vérifie à la fois une taille non nulle et une chaîne non vide */
    if (N == 0 || filename[0] == '\0')
    {
      return false;
    }
    return open(static_cast<const char *>(filename), mode);
  }

  /**
   * @brief Surcharge d'ouverture sans pointeur acceptant une référence constante vers un `String`.
   * @param[in] filename Référence constante vers l'objet `String` contenant le chemin du fichier.
   * @param[in] mode     Mode d'ouverture (`FILE_READ` par défaut, ou `FILE_WRITE`).
   * @return `true` si l'ouverture a réussi, `false` sinon.
   */
  bool open(const String &filename, uint8_t mode = FILE_READ);

  /**
   * @brief Ferme le fichier encapsulé s'il est actuellement ouvert.
   */
  void close();

  /**
   * @brief Indique si le fichier encapsulé est actuellement ouvert et valide.
   * @return `true` si `_file` est ouvert (`static_cast<bool>(_file)`), `false` sinon.
   */
  bool isOpen() const;

  /**
   * @brief Conversion booléenne explicite permettant de tester l'état d'ouverture (`if (df)`).
   * @return `true` si ouvert, `false` sinon.
   */
  explicit operator bool() const;

  /**
   * @brief Fournit un accès direct en lecture/écriture à l'objet `File` encapsulé.
   * @warning Toute lecture directe sur `rawFile()` contourne le filtrage des commentaires
   * géré par `peekComment()` / `readComment()`.
   * @return Référence vers le membre `_file`.
   */
  File& rawFile();

  /**
   * @brief Retourne le nombre d'octets restant à lire dans le fichier encapsulé.
   * @return Nombre d'octets disponibles (`0` si fichier fermé ou en fin de fichier).
   */
  int available();

  /**
   * @brief Déplace la position courante de lecture/écriture dans le fichier encapsulé.
   * @param[in] pos Position cible en octets depuis le début du fichier (`0` = début).
   * @return `true` si le positionnement a réussi, `false` si le fichier est fermé ou `pos` invalide.
   */
  bool seek(uint32_t pos);

  /**
   * @brief Replace la tête de lecture au début du fichier (`pos = 0UL`).
   * @return `true` si le repositionnement a réussi, `false` sinon.
   */
  bool rewind();

  /**
   * @brief Consulte le prochain octet utile en ignorant les commentaires de ligne, sans avancer
   * au-delà de l'octet retourné.
   * @warning Si le curseur est positionné sur `carComment`, le flux est avancé jusqu'au saut de
   * ligne (`\r` ou `\n`) afin de retourner l'octet suivant le commentaire.
   * @return Prochain caractère disponible (`0..255`), ou `-1` en cas de fin de fichier / erreur.
   */
  int peekComment();

  /**
   * @brief Définit le caractère initiant un commentaire jusqu'à la fin de ligne.
   * @param[in] c Code ASCII du caractère de commentaire (ex. `'#'` ou `';'`), ou `-1` pour
   *              désactiver le filtrage des commentaires.
   */
  void setComment(int c);

  /**
   * @brief Lit et consomme le prochain octet utile en ignorant les commentaires de ligne.
   * @details Si un commentaire commence à la position courante, avance jusqu'à la fin de ligne
   * (`CR`/`LF`), consomme la paire `CRLF` éventuelle puis retourne un espace (`32`) ; normalise
   * également `'\n'` (`10`) et `'\r'` (`13`) isolés en espace (`32`) afin de servir de séparateur
   * naturel entre deux valeurs numériques sur des lignes consécutives.
   * @return Caractère lu, espace (`32`) sur fin de ligne/commentaire, ou `-1` si fin de fichier.
   */
  int readComment();

  /**
   * @brief Consomme tous les caractères jusqu'à la fin de la ligne courante (`'\n'`).
   * @note S'appuie sur `peekComment()` et `readComment()` afin de traverser correctement
   * les commentaires présents avant le saut de ligne.
   */
  void skipeoln();

  /**
   * @brief Avance dans le flux jusqu'à ce que le prochain caractère utile (hors commentaires)
   * soit égal à `delim`, sans consommer `delim`.
   * @param[in] delim Caractère délimiteur cible à atteindre.
   * @return `true` si `delim` a été atteint, `false` si la fin de fichier est atteinte avant.
   */
  bool skipUntil(char delim);

  /**
   * @brief Avance dans le flux jusqu'à `delim` et consomme également ce caractère délimiteur.
   * @param[in] delim Caractère délimiteur cible à franchir.
   * @return `true` si `delim` a été trouvé et consommé, `false` sinon.
   */
  bool skipAfter(char delim);

  /**
   * @brief Indique si la fin du fichier est atteinte (ou si le fichier est fermé).
   * @return `true` si `peekComment() <= 0`, `false` sinon.
   */
  bool eof();

  /**
   * @brief Avance dans le flux en ignorant les caractères non numériques.
   * @param[in] minus Si `true`, préserve le caractère `'-'` sans le consommer (pour la lecture
   *                  d'un nombre signé) ; si `false`, saute également `'-'`.
   */
  void skipNonNumeric(bool minus);

  /**
   * @brief Lit le prochain entier non signé (`unsigned long`) dans le flux.
   * @return Valeur entière positive lue (`0UL` si absente ou fin de fichier).
   */
  unsigned long readpos();

  /**
   * @brief Lit le prochain entier relatif (`long`, positif ou négatif) dans le flux.
   * @return Entier relatif lu (`0L` si fin de fichier ou absence de nombre).
   */
  long readlong();

  /**
   * @brief Lit le prochain nombre réel (`float`) dans le flux (décimal ou notation scientifique
   * `e`/`E` avec signe optionnel `'+'` ou `'-'` sur l'exposant).
   * @param[in] decimalSeparateur Caractère séparateur décimal accepté (`'.'` par défaut, ou `','`).
   * @return Valeur flottante lue (`0.0f` si aucune donnée numérique valide).
   */
  float readfloat(char decimalSeparateur = '.');

  /**
   * @brief Lit un nombre réel (`float`) puis consomme le reste de la ligne courante.
   * @return Valeur flottante lue (`0.0f` si erreur / fin de fichier).
   */
  float readfloatln();

  /**
   * @brief Lit un nombre réel (`float`) et passe à la ligne suivante en indiquant explicitement
   * si au moins un chiffre a été rencontré avant la fin de ligne.
   * @details Accepte indifféremment le point `'.'` et la virgule `','` comme séparateur décimal.
   * @param[out] valeur Valeur flottante lue (`0.0f` si invalide ou ligne vide/commentaire).
   * @param[out] ok     `true` si une donnée numérique valide a été trouvée sur la ligne, `false` sinon.
   * @return Identique à `ok` (`true` si lecture valide, `false` sinon).
   */
  bool readfloatln(float &valeur, bool &ok);

  /**
   * @brief Lit un entier relatif (`long`) puis consomme le reste de la ligne courante.
   * @return Valeur entière signée lue (`0L` si erreur / fin de fichier).
   */
  long readlongln();

  /**
   * @brief Lit un entier positif (`unsigned long`) puis consomme le reste de la ligne courante.
   * @return Valeur entière positive lue (`0UL` en cas d'absence/erreur).
   */
  unsigned long readposln();

private:
  /**
   * @brief Lit et accumule une séquence contiguë de chiffres décimaux (`'0'..'9'`) à partir de la
   * position courante du flux encapsulé.
   * @details Protège l'accumulateur contre le débordement arithmétique au-delà de `0xFFFFFFFFUL`.
   * @param[out] nbChiffresLus Pointeur optionnel incrémenté pour chaque chiffre effectivement lu.
   * @return Valeur entière accumulée (`0UL` si aucun chiffre n'est présent à la position courante).
   */
  unsigned long readnumberpos(int *nbChiffresLus = nullptr);
};

#endif
