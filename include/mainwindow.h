#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QList>
#include <QString>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class Hotel;
class FiltreHotel;
class Noeud;
class Espace;
class Reservation;
class Client;
class QActionGroup;
class QEvent;

/**
 * @author Hicham, Daouda
 * @brief Fenêtre principale de l'application.
 *
 * Deux onglets :
 *  - « Espaces et réservations » : un QTreeView branché directement sur le
 *    modèle Hotel (Espace -> Réservation -> Option) avec les boutons d'action ;
 *  - « Clients » : un tableau des clients (les clients ne sont pas dans
 *    l'arbre du modèle).
 *
 * La fenêtre ne contient AUCUNE règle métier : elle recueille la saisie
 * (dialogues), la confie à Hotel, qui valide, et affiche son refus éventuel
 * dans la barre d'état (signal Hotel::message) et dans le dialogue.
 * Hotel est créé ici et détruit avec la fenêtre.
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    /**
     * Charge un fichier .json ou .xml SANS poser de question (les slots du menu,
     * eux, demandent le fichier et la confirmation). Renvoie false et affiche
     * l'erreur si le fichier est invalide : l'hôtel actuel n'est alors pas modifié.
     */
    bool ouvrirFichier(const QString &chemin);
    /// Enregistre l'hôtel dans ce fichier (.json ou .xml selon l'extension).
    bool enregistrerVers(const QString &chemin);

    /// Change la langue de l'interface (« fr » ou « en ») et la mémorise. Même effet
    /// que le menu Langue. Renvoie faux si la langue est indisponible.
    bool changerLangue(const QString &code);

protected:
    /// Reçoit QEvent::LanguageChange (envoyé par Qt quand la langue change) et retraduit la fenêtre.
    void changeEvent(QEvent *e) override;

private slots:
    // --- Espaces, réservations, options (onglet 1) ---
    void ajouterEspace();
    void nouvelleReservation();
    void modifierReservation();
    void ajouterOption();
    void supprimerSelection();

    // --- Clients (onglet 2) ---
    void ajouterClient();
    void modifierClient();
    void supprimerClient();

    // --- Menu Fichier ---
    void nouvelHotel();                       ///< Ctrl+N : vide l'hôtel (après confirmation)
    void ouvrir();                            ///< Ctrl+O : choisit un .json / .xml et le charge
    void enregistrer();                       ///< Ctrl+S : réécrit le fichier ouvert (sinon « sous »)
    void enregistrerSous();                   ///< Ctrl+Maj+S : choisit un fichier et un format

    // --- Menu Langue ---
    void langueChoisie(QAction *action);      ///< clic sur « Français » ou « English »

    // --- Divers ---
    void chargerDemo();                       ///< remplit un hôtel vide avec des données d'exemple
    void surMessage(const QString &texte);    ///< réception de Hotel::message
    void majBoutons();                        ///< active/désactive les boutons selon la sélection
    void rafraichirClients();                 ///< reconstruit le tableau des clients

private:
    /// Noeuds (espaces, réservations, options) sélectionnés dans l'arbre.
    QList<Noeud*> noeudsSelectionnes() const;
    /// Espace de l'élément sélectionné (lui-même, ou celui de sa réservation), sinon nullptr.
    Espace* espaceSelectionne() const;
    /// Réservation sélectionnée si la sélection est exactement une réservation, sinon nullptr.
    Reservation* reservationSelectionnee() const;

    /// Demande confirmation avant de remplacer un hôtel non vide. Vrai = on continue.
    bool confirmerRemplacement();
    /// Retraduit tout ce que Qt Designer ne retraduit pas seul (tableau des clients, arbre, titre).
    void retraduire();
    /// Met les en-têtes du tableau des clients dans la langue courante.
    void traduireTableauClients();
    /// Met à jour le titre de la fenêtre (nom de l'hôtel et fichier ouvert).
    void majTitre();
    /// Rafraîchit tout l'affichage après un remplacement complet du contenu.
    void apresChargement();

    /// Client sélectionné dans l'onglet Clients (nullptr si aucun).
    Client* clientSelectionne() const;

    Ui::MainWindow *ui;
    Hotel *hotel;
    FiltreHotel *filtre;     ///< filtre de recherche + tri, entre Hotel et la vue
    QActionGroup *groupeLangues = nullptr;   ///< « Français » / « English » (une seule cochée)
    QString dernierMessage;  ///< dernier message de Hotel, pour l'afficher dans les dialogues
    QString fichierCourant;  ///< fichier ouvert ou enregistré en dernier (vide = aucun)
};
#endif // MAINWINDOW_H
