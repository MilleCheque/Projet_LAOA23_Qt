#ifndef MAINWINDOW_H
#define MAINWINDOW_H

//on a une base de donnée qui représente :
//info perso client, info réservation client et  info status client (mettre dans un structure de user ? )
//info , info réservation de chambre et  info status chambre (mettre dans un structure de user ? )

//idée de fonctionnement de l'ui ? :
//4 représentation de tableaux déroulants : Toute les clients, Toutes les chambres, les chambres d'un client, les clients d'une chambre (on peut utiliser une icone d'info plus tot qu'un tableau  )

#include <QMainWindow>
#include <QList>
#include <QString>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class Hotel;
class Noeud;
class Espace;
class Reservation;

/**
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

private slots:
    // --- Espaces, réservations, options (onglet 1) ---
    void ajouterEspace();
    void nouvelleReservation();
    void modifierReservation();
    void ajouterOption();
    void supprimerSelection();

    // --- Clients (onglet 2) ---
    void ajouterClient();
    void supprimerClient();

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

    Ui::MainWindow *ui;
    Hotel *hotel;            ///< modèle ; enfant de la fenêtre (détruit avec elle)
    QString dernierMessage;  ///< dernier message de Hotel, pour l'afficher dans les dialogues
};
#endif // MAINWINDOW_H
