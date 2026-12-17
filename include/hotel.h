#ifndef HOTEL_H
#define HOTEL_H

#include <QAbstractItemModel>   // classe mère : l'interface "modèle" de Qt
#include <QModelIndex>
#include <QModelIndexList>
#include <QVariant>
#include <QString>
#include <QList>
#include <QDate>

class Noeud;
class Espace;
class Client;
class Reservation;
class Option;


/**
 * @brief Modèle principal de l'application : l'hôtel
 *
 * Contient les espaces, les clients et les réservations (composition)
 * et les expose à Qt sous forme d'arbre : Espace -> Réservation -> Option
 *
 * @author Hicham
 */
class Hotel : public QAbstractItemModel {
    Q_OBJECT    // nécessaire pour les signaux/slots (et traité par le moc)

  private:
    QString nom;
    QList<Espace*> espaces;
    QList<Client*> clients;
    QList<Reservation*> reservations;

  public:
    explicit Hotel(const QString &nom = QString(), QObject *parent = nullptr);
    ~Hotel() override; // libère les espaces, clients et réservations

    QModelIndex index(int row, int column, const QModelIndex &parent = QModelIndex()) const override;
    QModelIndex parent(const QModelIndex &child) const override;
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    bool setData(const QModelIndex &index, const QVariant &value, int role = Qt::EditRole) override;
    Qt::ItemFlags flags(const QModelIndex &index) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;

    bool ajouterEspace(Espace* e);
    bool ajouterClient(Client* c);
    bool supprimerClient(Client* c); // refusé si le client a une réservation
    bool ajouterReservation(Espace* e, Reservation* r);
    bool modifierReservation(Reservation* r, const QDate &arrivee, const QDate &depart, int nbPersonnes);
    bool ajouterOption(Reservation* r, Option* o);
    bool supprimerElement(const QModelIndex &index);
    bool supprimerElements(const QModelIndexList &indexes); // sélection multiple

    QString getNom() const;
    void setNom(const QString &nom);
    const QList<Espace*> &getEspaces() const;
    const QList<Client*> &getClients() const;
    const QList<Reservation*> &getReservations() const;

  signals:
    /// Message à afficher dans la barre d'état (erreur de saisie, etc.).
    void message(const QString &texte);
};

#endif // HOTEL_H