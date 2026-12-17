# Gestion hôtelière (LAOA23)

Application Qt (C++) de gestion d'un hôtel : espaces (chambres, suites, pièces
privatisables), clients, réservations et options. Enregistrement et chargement en
**JSON** ou **XML**. Interface en **français** et en **anglais**.

Auteurs : Hicham, Daouda.

## Compiler et lancer

Il faut Qt 6.4 ou plus (Core, Widgets), CMake 3.19 ou plus et un compilateur C++17.

**Avec Qt Creator** : *Fichier → Ouvrir un fichier ou un projet…* → `CMakeLists.txt`,
choisir un kit Desktop Qt 6, puis **Ctrl+R**.

**En ligne de commande** :
```bash
cmake -S . -B build
cmake --build build
./build/Projet_LAOA23_Qt
```

Documentation du code : `doxygen Doxyfile`, puis ouvrir `doc/html/index.html`.

## Utiliser

1. **Fichier → Ouvrir…** (Ctrl+O) et choisir `exemples/hotel_exemple.json`
   (ou `.xml`, même contenu). Autre possibilité : *Charger des données de démonstration*.
2. Onglet **Espaces et réservations** : un arbre Espace → Réservation → Option.
3. Onglet **Clients** : liste des clients.

| Je veux… | Je fais… |
|---|---|
| Ajouter une chambre, suite ou pièce | **Nouvel espace…** |
| Réserver | **Nouvelle réservation…** |
| Modifier une réservation | la sélectionner, **Modifier la réservation…** (ou double-clic) |
| Ajouter une option (petit-déjeuner, parking, piscine privée, navette) | sélectionner une réservation de chambre ou de suite, **Ajouter une option…** |
| Renommer un espace, changer son prix | double-clic sur le nom ou le prix |
| Supprimer | sélectionner (Ctrl/Maj pour plusieurs), **Suppr** |
| Chercher | taper dans le champ au-dessus de l'arbre |
| Trier | cliquer sur l'en-tête d'une colonne |
| Ajouter ou modifier un client | onglet Clients : **Nouveau client…** / **Modifier le client…** |
| Changer de langue | menu **Langue** (choix mémorisé) |

| Menu Fichier | Raccourci |
|---|---|
| Nouvel hôtel vide | Ctrl+N |
| Ouvrir… | Ctrl+O |
| Enregistrer | Ctrl+S |
| Enregistrer sous… (choix JSON ou XML) | Ctrl+Maj+S |
| Quitter | Ctrl+Q |

Les refus (chevauchement, capacité dépassée, séjour trop court…) s'affichent dans la
barre d'état, et en rouge dans les formulaires.

## Règles principales

- Une réservation occupe **[arrivée, départ[** : on peut arriver le jour où un autre part.
- Pas de chevauchement sur un même espace ; nombre de personnes ≤ capacité.
- **Suite** : séjour minimum de 2 nuits (constante `Suite::SEJOUR_MINIMUM`).
- **Pièce privatisable** : louée à la journée, sans options.
- Un espace ou un client qui a des réservations ne peut pas être supprimé.

## Fichiers JSON / XML

Un fichier contient les clients, puis les espaces avec leurs réservations et leurs options.
Le format complet est décrit dans `include/persistance.h` ; les deux fichiers de `exemples/`
servent de modèle. L'import est « tout ou rien » : si le fichier contient une erreur,
l'hôtel actuel n'est pas modifié et le message indique l'endroit fautif.

## Organisation du code

```
CMakeLists.txt   Doxyfile   README.md
exemples/        hotel_exemple.json, hotel_exemple.xml
translations/    Projet_LAOA23_Qt_en.ts (traduction anglaise, Qt Linguist)
include/, src/   en-têtes et sources
```

| Classe | Rôle |
|---|---|
| `Noeud`, `Espace` (`ChambreSimple`, `Suite`, `PiecePrivatisable`), `Reservation`, `Option` (`PetitDejeuner`, `Parking`, `PiscinePrivee`, `Navette`), `Client` | le modèle métier |
| `Hotel` | modèle Qt de l'arbre, applique **toutes** les règles métier |
| `Persistance` | import / export JSON et XML |
| `FiltreHotel`, `DelegueEspace` | recherche / tri, édition dans l'arbre |
| `Langue` | français / anglais |
| `MainWindow`, `Dialog*` | interface, sans règle métier |

## Limites

- Pas de sauvegarde automatique ni d'avertissement à la fermeture : penser à **Enregistrer**.
- Pas de panneau de détails séparé : seuls le nom et le prix d'un espace s'éditent dans l'arbre.
