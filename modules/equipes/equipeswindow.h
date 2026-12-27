#ifndef EQUIPESWINDOW_H
#define EQUIPESWINDOW_H

#include <QMainWindow>
#include <QWidget>
#include <QLabel>
#include <QLineEdit>
#include <QTableWidget>
#include <QComboBox>
#include <QPushButton>
#include <QVector>
#include <QString>
#include <QImage>
#include <QPixmap>
#include <QDate>
#include <QByteArray>

#include "equipe.h"
#include "arduinorfid.h"

class EquipesWindow : public QMainWindow
{
    Q_OBJECT
signals:
    void naviguer(const QString &module);
public:
    explicit EquipesWindow(QWidget *parent = nullptr);
    ~EquipesWindow() override;

    void actualiser();                      // relit la base quand on revient sur la page
    void activerArduino(bool actif);        // un seul module a la fois peut utiliser le port USB

private slots:
    void update_label();

private:
    void creerInterface();
    int prochainIdEquipe() const;
    int prochainIdParticipant() const;
    int meilleureEquipe(const MembreEquipe &p) const;
    void affecterAutomatiquement();
    void ajouterEquipe();
    void modifierEquipe(int index);
    void supprimerEquipe(int index);
    void ajouterMembre(bool automatique, int indexEquipe = -1);
    void voirEquipe(int index);
    void afficherMembresEquipe(int index);
    QImage creerQR(const QString &code) const;
    void afficherQR(int index);
    QImage creerBadge(const Equipe &e, const QString &membres,
                      const QString &hommes, const QString &femmes) const;
    void afficherBadge(int index);
    void afficherEquipes();
    void afficherOrganigramme();
    QPixmap creerCourbe() const;
    QWidget *m_organigramme;
    void filtrer();
    void afficherNotification(const QString &texte, bool succes = true);
    void rafraichir();
    void exporterPDF();
    void exporterEquipePDF(int index);
    void changerModeClair();
    void trierEquipes();

    // Envoyer l'ID de l'equipe vers Arduino pour l'ecrire sur RFID
    void envoyerIdEquipeCarte(int idEquipe);

private:
    QTableWidget *m_table;
    QLineEdit *m_recherche;
    QComboBox *m_filtre;
    QComboBox *m_tri = nullptr;
    QPushButton *m_ordreTri = nullptr;
    bool m_triCroissant = true;
    class QLabel *m_notification;
    QLabel *arduinoStatus;
    QLabel *rfidLabel;          // Affichage du UID RFID
    class QLabel *m_courbe;
    class QLabel *m_totalEquipes;
    class QLabel *m_totalMembres;
    class QLabel *m_totalHommes;
    class QLabel *m_totalFemmes;
    class QWidget *m_side;
    Equipe Etmp;
    QByteArray data;
    ArduinoRfid A;
    QVector<Equipe> m_equipes;
    QVector<MembreEquipe> m_participants;
    bool m_modeClair = false;
};
#endif // MAINWINDOW_H