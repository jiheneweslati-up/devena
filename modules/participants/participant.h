#pragma once

#include <QAbstractTableModel>
#include <QColor>
#include <QDialog>
#include <QList>
#include <QMainWindow>
#include <QString>
#include <QStringList>
#include <QStyledItemDelegate>
#include <QUndoCommand>
#include <QSqlQuery>
#include <QSqlQueryModel>

class QChartView;
class QComboBox;
class QHBoxLayout;
class QLabel;
class QLineEdit;
class QListWidget;
class QNetworkAccessManager;
class QPieSeries;
class QPushButton;
class QSortFilterProxyModel;
class QTableView;
class QUndoStack;
class QVBoxLayout;

class ChatbotDialog;

// Colonnes reelles de la table PARTICIPANTS (lues une fois dans USER_TAB_COLUMNS) :
// le module n'utilise que les colonnes qui existent dans la base Devena (AGE, ID_EQUIPE, NUM...).
bool participantsAColonne(const QString& colonne);

QString participantsStyle(bool dark);

struct ParticipantsTheme {
    static inline QColor accent{31, 111, 235};
    static inline QColor accentBg{227, 238, 254};
};

struct Participant {
    QString id, nom, prenom, email;
    QStringList competences;
    int age = 0;
    QString sexe;
    QString idEquipe, nomEquipe;   // colonne ID_EQUIPE (obligatoire en base)
    QString num;                   // colonne NUM (telephone), si elle existe
    QString pole() const;

    Participant() {}
    Participant(QString id, QString nom, QString prenom, QString email = "",
                QStringList comp = {}, int age = 0, QString sexe = "")
        : id(id), nom(nom), prenom(prenom), email(email),
        competences(comp), age(age), sexe(sexe) {}

    bool ajouter();
    bool supprimer(QString id);
    bool modifier();
};

class ParticipantModel : public QAbstractTableModel {
    Q_OBJECT
public:
    enum Role { IdRole = Qt::UserRole + 1 };
    explicit ParticipantModel(QObject* parent = nullptr);
    int rowCount(const QModelIndex& parent = {}) const override;
    int columnCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role) const override;
    const QList<Participant>& all() const { return m_data; }
    const Participant& at(int row) const { return m_data.at(row); }
    int rowOf(const QString& id) const;
    QString nextId();
    void insertAt(int row, const Participant& participant);
    void removeAt(int row);
    void replace(int row, const Participant& participant);
    void remplacerTout(const QList<Participant>& participants);
signals:
    void changed();
private:
    QList<Participant> m_data;
    int m_next = 1;
};

class AddCmd : public QUndoCommand {
public:
    AddCmd(ParticipantModel* model, const Participant& participant);
    void redo() override;
    void undo() override;
private:
    ParticipantModel* m_m;
    Participant m_p;
    int m_row;
};

class DeleteCmd : public QUndoCommand {
public:
    DeleteCmd(ParticipantModel* model, const Participant& participant);
    void redo() override;
    void undo() override;
private:
    ParticipantModel* m_m;
    Participant m_p;
    int m_row;
};

class EditCmd : public QUndoCommand {
public:
    EditCmd(ParticipantModel* model, const Participant& oldParticipant,
            const Participant& newParticipant);
    void redo() override;
    void undo() override;
private:
    ParticipantModel* m_m;
    Participant m_old, m_new;
};

class CellDelegate : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;
protected:
    void paintBase(QPainter* painter, const QStyleOptionViewItem& option,
                   const QModelIndex& index) const;
};

class BadgeDelegate : public CellDelegate {
public:
    using CellDelegate::CellDelegate;
    void paint(QPainter* painter, const QStyleOptionViewItem& option,
               const QModelIndex& index) const override;
    QSize sizeHint(const QStyleOptionViewItem& option,
                   const QModelIndex& index) const override;
};

class ParticipantActionsDelegate : public CellDelegate {
    Q_OBJECT
public:
    using CellDelegate::CellDelegate;
    void paint(QPainter* painter, const QStyleOptionViewItem& option,
               const QModelIndex& index) const override;
    bool editorEvent(QEvent* event, QAbstractItemModel* model,
                     const QStyleOptionViewItem& option,
                     const QModelIndex& index) override;
signals:
    void viewClicked(const QString& id);
    void editClicked(const QString& id);
    void deleteClicked(const QString& id);
private:
    static QRect btn(const QRect& cell, int index);
};

class ProfileDialog : public QDialog {
public:
    ProfileDialog(const Participant& participant, QWidget* parent);
};

class ParticipantFormDialog : public QDialog {
public:
    explicit ParticipantFormDialog(QWidget* parent, const Participant* participant = nullptr);
    Participant result(const QString& id) const;
private:
    void validate();
    void importerCv();
    QLineEdit *m_nom, *m_prenom, *m_email, *m_comp, *m_age;
    QLineEdit *m_num = nullptr;
    QComboBox* m_sexe;
    QComboBox* m_equipe = nullptr;
    QLabel* m_err;
    QLabel* m_info;
    QPushButton* m_cvBtn;
};

struct ResultatCv {
    QStringList competences;
    QString niveau, domaine;
    bool viaIA = false;
};

class CvExtracteur : public QObject {
    Q_OBJECT
public:
    explicit CvExtracteur(QObject* parent = nullptr);
    void analyser(const QString& texteCv);
    static QString lireFichier(const QString& chemin, QString* erreur);
signals:
    void termine(const ResultatCv& resultat);
private:
    ResultatCv extractionLocale(const QString& texte) const;
    void appelIA(const QString& texte, const QString& cle);
    QNetworkAccessManager* m_net;
};

class CvPreviewDialog : public QDialog {
public:
    CvPreviewDialog(const ResultatCv& resultat, QWidget* parent);
    QStringList selection() const;
private:
    QListWidget* m_list;
};

class ParticipantsWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit ParticipantsWindow(QWidget* parent = nullptr);
    void actualiser();                      // relit la base quand on revient sur la page
signals:
    void naviguer(const QString& module);   // application integree : ouvre un autre module
private slots:
    void onAdd();
    void onEdit(const QString& id);
    void onDelete(const QString& id);
    void onView(const QString& id);
    void exportPdf();
    void toggleTheme();
    void refreshKpis();
    void ouvrirChatbot();
private:
    void applyTheme(bool dark);
    void loadSample();
    QWidget* buildSidebar();
    QWidget* buildStatsChart();
    void refreshSkillDetails();

    ParticipantModel* m_model = nullptr;
    QSortFilterProxyModel* m_proxy = nullptr;
    QTableView* m_view = nullptr;
    QUndoStack* m_stack = nullptr;
    QLineEdit* m_search = nullptr;
    QPushButton* m_themeBtn = nullptr;

    // Widgets du nouveau dashboard de compétences.
    QLabel *m_statsTotal = nullptr, *m_statsUnique = nullptr;
    QLabel *m_statsWith = nullptr, *m_statsWithout = nullptr;
    QVBoxLayout* m_topSkillsLayout = nullptr;
    QChartView* m_poleChartView = nullptr;
    QPieSeries* m_poleSeries = nullptr;
    QComboBox* m_skillCombo = nullptr;
    QLabel* m_skillDetails = nullptr;

    bool m_dark = false;
};
