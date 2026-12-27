#include "participant.h"
#include "chatbot.h"
#include "modules/droits.h"
#include "quizarduino.h"   // Quiz Arduino : reponses avec les 4 boutons de la carte

#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QDate>
#include <QDialogButtonBox>
#include <QFile>
#include <QFileDialog>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QMap>
#include <QFont>
#include <QMarginsF>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QMouseEvent>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPainter>
#include <QPageLayout>
#include <QPageSize>
#include <QProgressBar>
#include <QPushButton>
#include <QRegularExpression>
#include <QSignalBlocker>
#include <QSizePolicy>
#include <QSortFilterProxyModel>
#include <QSqlError>
#include <QSqlQuery>
#include <QStatusBar>
#include <QTableView>
#include <QTextDocument>
#include <QUndoStack>
#include <QVBoxLayout>
#include <QVector>
#include <QPrinter>
#include <QDebug>
#include <QtCharts>
#include <QStringList>
#include <algorithm>

#ifdef HAS_QTPDF
#include <QPdfDocument>
#endif

#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
QT_CHARTS_USE_NAMESPACE
#endif

// ---- Colonnes reelles de PARTICIPANTS ----------------------------
#include <QSet>
bool participantsAColonne(const QString& colonne)
{
    static QSet<QString> colonnes;
    static bool lu = false;
    if (!lu) {
        QSqlQuery q;
        if (q.exec("SELECT COLUMN_NAME FROM USER_TAB_COLUMNS WHERE TABLE_NAME = 'PARTICIPANTS'")) {
            while (q.next()) colonnes.insert(q.value(0).toString().toUpper());
            lu = !colonnes.isEmpty();
        }
    }
    return colonnes.contains(colonne.toUpper());
}

// Colonnes optionnelles ecrites par ajouter() / modifier()
static QStringList colonnesOptionnelles()
{
    QStringList cols;
    if (participantsAColonne("AGE"))       cols << "AGE";
    if (participantsAColonne("ID_EQUIPE")) cols << "ID_EQUIPE";
    if (participantsAColonne("NUM"))       cols << "NUM";
    return cols;
}

static void lierOptionnelles(QSqlQuery& q, const Participant& p)
{
    if (participantsAColonne("AGE"))
        q.bindValue(":age", p.age > 0 ? QVariant(p.age) : QVariant(QMetaType::fromType<int>()));
    if (participantsAColonne("ID_EQUIPE")) q.bindValue(":id_equipe", p.idEquipe);
    if (participantsAColonne("NUM"))
        q.bindValue(":num", p.num.isEmpty() ? QVariant(QMetaType::fromType<QString>()) : QVariant(p.num));
}

        // ================================================================ Données
        QString Participant::pole() const {
    auto has = [this](const QStringList& keys) {
        for (const QString& comp : competences)
            for (const QString& k : keys)
                if (comp.compare(k, Qt::CaseInsensitive) == 0) return true;
        return false;
    };
    if (has({"Figma", "UI", "UX", "UI/UX", "Design", "Design system", "Prototypage", "Scrum", "Gestion"}))
        return "Designers & Leads";
    if (has({"IA", "LLM", "Pandas", "Data", "TensorFlow", "Machine Learning"}))
        return "IA & Data Specialists";
    return "Developers";
}

// ================================================================ Persistance BD (Atelier CRUD)
bool Participant::ajouter() {
    QSqlQuery query;
    // seules les colonnes presentes dans la base sont ecrites
    QStringList cols = {"ID_PARTICIPANT", "NOM", "PRENOM", "EMAIL", "COMPETENCES", "SEXE"};
    QStringList vals = {":id", ":nom", ":prenom", ":email", ":competences", ":sexe"};
    for (const QString& col : colonnesOptionnelles()) { cols << col; vals << ":" + col.toLower(); }
    query.prepare("INSERT INTO PARTICIPANTS (" + cols.join(", ") + ") VALUES (" + vals.join(", ") + ")");
    query.bindValue(":id", id);
    query.bindValue(":nom", nom);
    query.bindValue(":prenom", prenom);
    query.bindValue(":email", email);
    query.bindValue(":competences", competences.join(","));
    query.bindValue(":sexe", sexe);
    lierOptionnelles(query, *this);
    if (!query.exec()) {
        qDebug() << "Erreur SQL INSERT :" << query.lastError().text();
        QMessageBox::warning(nullptr, "Ajout impossible", query.lastError().text());
        return false;
    }
    QSqlQuery().exec("COMMIT");
    return true;
}

bool Participant::supprimer(QString participantId) {
    QSqlQuery query;
    query.prepare("DELETE FROM PARTICIPANTS WHERE ID_PARTICIPANT = :id");
    query.bindValue(":id", participantId);
    if (!query.exec()) {
        qDebug() << "Erreur SQL DELETE :" << query.lastError().text();
        return false;
    }
    QSqlQuery().exec("COMMIT");
    return true;
}

bool Participant::modifier() {
    QSqlQuery query;
    QString set = "NOM = :nom, PRENOM = :prenom, EMAIL = :email, COMPETENCES = :competences, SEXE = :sexe";
    for (const QString& col : colonnesOptionnelles()) set += ", " + col + " = :" + col.toLower();
    query.prepare("UPDATE PARTICIPANTS SET " + set + " WHERE ID_PARTICIPANT = :id");
    query.bindValue(":id", id);
    query.bindValue(":nom", nom);
    query.bindValue(":prenom", prenom);
    query.bindValue(":email", email);
    query.bindValue(":competences", competences.join(","));
    query.bindValue(":sexe", sexe);
    lierOptionnelles(query, *this);
    if (!query.exec()) {
        qDebug() << "Erreur SQL UPDATE :" << query.lastError().text();
        QMessageBox::warning(nullptr, "Modification impossible", query.lastError().text());
        return false;
    }
    QSqlQuery().exec("COMMIT");
    return true;
}

QString participantsStyle(bool dark) {
    const QString bg   = dark ? "#071522" : "#ffffff";
    const QString card = dark ? "#102337" : "#f5f7fa";
    const QString tx   = dark ? "#e6edf6" : "#1b2430";
    const QString tx2  = dark ? "#91a7b8" : "#5b6675";
    const QString bd   = dark ? "#1d3a50" : "#dde3ea";
    const QString ac   = dark ? "#22d3ee" : "#1f6feb";
    const QString onAc = dark ? "#04232b" : "#ffffff";
    const QString acBg = dark ? "#0e3a4a" : "#e3eefe";

    return QString(R"(
QMainWindow, QDialog, QWidget#root { background:%1; }
QWidget { color:%3; font-size:13px; }
QFrame#kpi, QFrame#statsCard { background:%2; border:1px solid %5; border-radius:9px; }
QLabel#title { font-size:22px; font-weight:600; }
QLabel#sub, QLabel#kpiTitle, QLabel#statsMuted { color:%4; }
QLabel#kpiVal { font-size:22px; font-weight:600; }
QLabel#statsCardTitle { color:%6; font-size:11px; font-weight:700; }
QLabel#statsBigValue { color:%6; font-size:27px; font-weight:700; }
QLabel#statsSmallValue { color:%3; font-size:17px; font-weight:600; }
QLineEdit, QComboBox { background:%2; border:1px solid %5; border-radius:7px; padding:6px 9px; }
QComboBox QAbstractItemView { background:%2; color:%3; selection-background-color:%8; }
QPushButton { background:transparent; border:1px solid %5; border-radius:8px; padding:7px 14px; }
QPushButton:hover { background:%2; }
QPushButton#primary { background:%6; border-color:%6; color:%7; font-weight:600; }
QPushButton#aiButton { border-color:%6; color:%6; font-weight:600; }
QTableView { background:%1; border:1px solid %5; border-radius:8px; gridline-color:transparent;
             selection-background-color:%2; selection-color:%3; }
QHeaderView::section { background:%1; color:%6; border:none; border-bottom:1px solid %5;
                       padding:8px; font-weight:600; }
QLabel#avatar { background:%8; color:%6; border-radius:40px; font-size:26px; font-weight:600; }
QLabel#chip { background:%8; color:%6; border-radius:10px; padding:2px 10px; }
QLabel#section { font-size:16px; font-weight:600; }
QListWidget { background:%2; border:1px solid %5; border-radius:8px; }
QLabel#logo { font-size:20px; font-weight:600; color:%6; }
QFrame#sidebar { background:%2; border-right:1px solid %5; }
QPushButton#navButton { border:1px solid transparent; text-align:left; padding:10px 14px; color:%4; }
QPushButton#navButton:hover { background:%1; }
QPushButton#navButton[active="true"] { background:%8; color:%6; border:1px solid %6; font-weight:600; }
QProgressBar { background:%5; border:0; border-radius:4px; min-height:7px; max-height:7px; text-align:center; }
QProgressBar::chunk { background:%6; border-radius:4px; }
)").arg(bg, card, tx, tx2, bd, ac, onAc, acBg);
}

// ================================================================ Modèle (7 colonnes)
ParticipantModel::ParticipantModel(QObject* parent) : QAbstractTableModel(parent) {}

int ParticipantModel::rowCount(const QModelIndex& p) const { return p.isValid() ? 0 : m_data.size(); }
int ParticipantModel::columnCount(const QModelIndex& p) const { return p.isValid() ? 0 : 7; }

QVariant ParticipantModel::data(const QModelIndex& i, int role) const {
    if (!i.isValid()) return {};
    const Participant& p = m_data.at(i.row());
    if (role == IdRole) return p.id;
    if (role != Qt::DisplayRole) return {};

    switch (i.column()) {
    case 0: return p.id;
    case 1: return p.nom;
    case 2: return p.prenom;
    case 3: return p.competences.join(", ");
    case 4:
        if (!participantsAColonne("AGE")) return p.nomEquipe.isEmpty() ? p.idEquipe : p.nomEquipe;
        return p.age > 0 ? QString::number(p.age) : QString();
    case 5: return p.sexe;
    default: return QString();
    }
}

QVariant ParticipantModel::headerData(int s, Qt::Orientation o, int role) const {
    const QStringList h = {"ID", "Nom", "Prénom", "Compétences",
                           participantsAColonne("AGE") ? "Âge" : "Équipe", "Sexe", "Actions"};
    if (o == Qt::Horizontal && role == Qt::DisplayRole) return h.value(s);
    return {};
}

int ParticipantModel::rowOf(const QString& id) const {
    for (int i = 0; i < m_data.size(); ++i)
        if (m_data[i].id == id) return i;
    return -1;
}

QString ParticipantModel::nextId() {
    int maxNum = 0;
    for (const Participant& p : m_data) {
        QString numPart = p.id;
        numPart.remove(QRegularExpression("[^0-9]"));
        int val = numPart.toInt();
        if (val > maxNum) {
            maxNum = val;
        }
    }
    return QString("PA%1").arg(maxNum + 1, 2, 10, QChar('0'));
}

void ParticipantModel::insertAt(int row, const Participant& p) {
    beginInsertRows({}, row, row);
    m_data.insert(row, p);
    endInsertRows();
    emit changed();
}

void ParticipantModel::removeAt(int row) {
    if (row < 0 || row >= m_data.size()) return;
    beginRemoveRows({}, row, row);
    m_data.removeAt(row);
    endRemoveRows();
    emit changed();
}

void ParticipantModel::replace(int row, const Participant& p) {
    if (row < 0 || row >= m_data.size()) return;
    m_data[row] = p;
    emit dataChanged(index(row, 0), index(row, columnCount() - 1));
    emit changed();
}

void ParticipantModel::remplacerTout(const QList<Participant>& participants) {
    beginResetModel();
    m_data = participants;
    endResetModel();
    emit changed();
}

// ================================================================ Commandes d'annulation
AddCmd::AddCmd(ParticipantModel* m, const Participant& p) : m_m(m), m_p(p), m_row(m->rowCount()) {
    setText(QObject::tr("Ajouter %1 %2").arg(p.prenom, p.nom));
}
void AddCmd::redo() {
    if (m_p.ajouter()) {
        m_m->insertAt(m_row, m_p);
    }
}
void AddCmd::undo() {
    if (m_p.supprimer(m_p.id)) { m_m->removeAt(m_m->rowOf(m_p.id)); }
}

DeleteCmd::DeleteCmd(ParticipantModel* m, const Participant& p)
    : m_m(m), m_p(p), m_row(m->rowOf(p.id)) {
    setText(QObject::tr("Supprimer %1 %2").arg(p.prenom, p.nom));
}
void DeleteCmd::redo() {
    if (m_p.supprimer(m_p.id)) { m_m->removeAt(m_m->rowOf(m_p.id)); }
}
void DeleteCmd::undo() {
    if (m_p.ajouter()) { m_m->insertAt(m_row, m_p); }
}

EditCmd::EditCmd(ParticipantModel* m, const Participant& oldP, const Participant& newP)
    : m_m(m), m_old(oldP), m_new(newP) {
    setText(QObject::tr("Modifier %1 %2").arg(oldP.prenom, oldP.nom));
}
void EditCmd::redo() {
    if (m_new.modifier()) { m_m->replace(m_m->rowOf(m_new.id), m_new); }
}
void EditCmd::undo() {
    if (m_old.modifier()) { m_m->replace(m_m->rowOf(m_old.id), m_old); }
}

// ================================================================ Delegates
void CellDelegate::paintBase(QPainter* p, const QStyleOptionViewItem& o, const QModelIndex& i) const {
    QStyleOptionViewItem opt = o;
    initStyleOption(&opt, i);
    opt.text.clear();
    QStyle* s = opt.widget ? opt.widget->style() : QApplication::style();
    s->drawControl(QStyle::CE_ItemViewItem, &opt, p, opt.widget);
}

void BadgeDelegate::paint(QPainter* p, const QStyleOptionViewItem& o, const QModelIndex& i) const {
    paintBase(p, o, i);
    const QStringList tags = i.data().toString().split(", ", Qt::SkipEmptyParts);
    QFontMetrics fm(o.font);
    const int right = o.rect.right() - 4;
    int x = o.rect.left() + 4;
    p->save();
    p->setRenderHint(QPainter::Antialiasing);
    for (int k = 0; k < tags.size(); ++k) {
        const int w = fm.horizontalAdvance(tags[k]) + 16;
        if (x + w > right) {
            p->setPen(ParticipantsTheme::accent);
            p->drawText(QRect(x, o.rect.top(), qMax(0, right - x), o.rect.height()),
                        Qt::AlignVCenter, QString("+%1").arg(tags.size() - k));
            break;
        }
        QRect r(x, o.rect.center().y() - 11, w, 22);
        p->setPen(Qt::NoPen);
        p->setBrush(ParticipantsTheme::accentBg);
        p->drawRoundedRect(r, 11, 11);
        p->setPen(ParticipantsTheme::accent);
        p->drawText(r, Qt::AlignCenter, tags[k]);
        x += w + 6;
    }
    p->restore();
}

QSize BadgeDelegate::sizeHint(const QStyleOptionViewItem& o, const QModelIndex& i) const {
    return QStyledItemDelegate::sizeHint(o, i) + QSize(0, 12);
}

QRect ParticipantActionsDelegate::btn(const QRect& cell, int k) {
    return QRect(cell.left() + 8 + k * 36, cell.center().y() - 14, 28, 28);
}

void ParticipantActionsDelegate::paint(QPainter* p, const QStyleOptionViewItem& o, const QModelIndex& i) const {
    paintBase(p, o, i);
    static const char* glyph[3] = {"👁", "✏", "🗑"};
    p->save();
    p->setRenderHint(QPainter::Antialiasing);
    for (int k = 0; k < 3; ++k) {
        QRect r = btn(o.rect, k);
        p->setPen(QPen(QColor(36, 51, 80), 1));
        p->setBrush(QColor(21, 32, 51));
        p->drawRoundedRect(r, 6, 6);
        p->setPen(QColor(230, 237, 246));
        p->drawText(r, Qt::AlignCenter, QString::fromUtf8(glyph[k]));
    }
    p->restore();
}

bool ParticipantActionsDelegate::editorEvent(QEvent* e, QAbstractItemModel*, const QStyleOptionViewItem& o,
                                  const QModelIndex& i) {
    if (e->type() != QEvent::MouseButtonRelease) return false;
    const QPoint pos = static_cast<QMouseEvent*>(e)->pos();
    const QString id = i.data(ParticipantModel::IdRole).toString();
    if (btn(o.rect, 0).contains(pos)) emit viewClicked(id);
    else if (btn(o.rect, 1).contains(pos)) emit editClicked(id);
    else if (btn(o.rect, 2).contains(pos)) emit deleteClicked(id);
    return true;
}

// ================================================================ Dialogues
ProfileDialog::ProfileDialog(const Participant& p, QWidget* parent) : QDialog(parent) {
    setWindowTitle("Profil du participant");
    setMinimumWidth(340);
    auto* v = new QVBoxLayout(this);
    v->setSpacing(8);

    auto* av = new QLabel((p.prenom.left(1) + p.nom.left(1)).toUpper());
    av->setObjectName("avatar");
    av->setFixedSize(80, 80);
    av->setAlignment(Qt::AlignCenter);
    v->addWidget(av, 0, Qt::AlignHCenter);

    auto* name = new QLabel(p.prenom + " " + p.nom);
    name->setObjectName("title");
    v->addWidget(name, 0, Qt::AlignHCenter);

    auto* id = new QLabel(p.id);
    id->setObjectName("sub");
    v->addWidget(id, 0, Qt::AlignHCenter);

    auto* lbl = new QLabel("Compétences clés");
    lbl->setObjectName("sub");
    v->addSpacing(8);
    v->addWidget(lbl);
    auto* skills = new QHBoxLayout;
    for (const QString& c : p.competences) {
        auto* chip = new QLabel(c);
        chip->setObjectName("chip");
        skills->addWidget(chip);
    }
    skills->addStretch();
    v->addLayout(skills);

    v->addSpacing(8);
    v->addWidget(new QLabel("✉  " + p.email));
    if (p.age > 0) v->addWidget(new QLabel("🎂 Âge : " + QString::number(p.age)));
    if (!p.idEquipe.isEmpty())
        v->addWidget(new QLabel("👥 Équipe : " + (p.nomEquipe.isEmpty() ? p.idEquipe : p.nomEquipe + " (" + p.idEquipe + ")")));
    if (!p.num.isEmpty()) v->addWidget(new QLabel("📞 " + p.num));
    if (!p.sexe.isEmpty()) v->addWidget(new QLabel("👤 Sexe : " + p.sexe));

    auto* close = new QPushButton("Fermer");
    connect(close, &QPushButton::clicked, this, &QDialog::accept);
    v->addSpacing(8);
    v->addWidget(close);
}

ParticipantFormDialog::ParticipantFormDialog(QWidget* parent, const Participant* p) : QDialog(parent) {
    setWindowTitle(p ? "Modifier le participant" : "Ajouter un participant");
    setMinimumWidth(500);

    this->setStyleSheet(
        "QDialog {"
        "   background-color: #0b1329;"
        "   color: #ffffff;"
        "   border-radius: 10px;"
        "}"
        "QLabel {"
        "   color: #ffffff;"
        "   font-family: 'Segoe UI', sans-serif;"
        "}"
        "QLineEdit {"
        "   background-color: #0f1c3f;"
        "   border: 1px solid #1e294b;"
        "   border-radius: 6px;"
        "   padding: 8px;"
        "   color: #ffffff;"
        "}"
        "QLineEdit:focus {"
        "   border: 1px solid #06b6d4;"
        "}"
        "QPushButton {"
        "   background-color: transparent;"
        "   border: 1px solid #1e294b;"
        "   border-radius: 6px;"
        "   padding: 8px 16px;"
        "   color: #ffffff;"
        "   font-weight: bold;"
        "}"
        "QPushButton:hover {"
        "   background-color: #1e294b;"
        "}"
        "QPushButton#primaryBtn {"
        "   background-color: #06b6d4;"
        "   color: #0b1329;"
        "   border: none;"
        "}"
        "QPushButton#primaryBtn:hover {"
        "   background-color: #38bdf8;"
        "}"
        );

    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(25, 25, 25, 25);
    mainLayout->setSpacing(15);

    auto* headerLayout = new QVBoxLayout();
    headerLayout->setSpacing(4);

    auto* titleLabel = new QLabel(p ? "MODIFIER UN PARTICIPANT" : "AJOUTER UN PARTICIPANT", this);
    titleLabel->setStyleSheet("font-size: 18px; font-weight: bold; color: #06b6d4;");

    auto* subtitleLabel = new QLabel("Informations du participant", this);
    subtitleLabel->setStyleSheet("font-size: 13px; color: #8fa0b6;");

    headerLayout->addWidget(titleLabel);
    headerLayout->addWidget(subtitleLabel);
    mainLayout->addLayout(headerLayout);

    QFrame* line = new QFrame(this);
    line->setFrameShape(QFrame::HLine);
    line->setStyleSheet("background-color: #1e294b; border: none; max-height: 1px;");
    mainLayout->addWidget(line);

    m_nom = new QLineEdit(this);
    m_prenom = new QLineEdit(this);
    m_email = new QLineEdit(this);
    m_age = new QLineEdit(this);
    m_sexe = new QComboBox(this);
    m_sexe->addItem("Choisir le sexe", "");
    m_sexe->addItem("Homme", "Homme");
    m_sexe->addItem("Femme", "Femme");
    m_sexe->setCurrentIndex(0);
    m_comp = new QLineEdit(this);

    m_nom->setPlaceholderText("Ex: Ben Ali");
    m_prenom->setPlaceholderText("Ex: Yassine");
    m_email->setPlaceholderText("exemple@esprit.tn");
    m_age->setPlaceholderText("Ex: 20");
    m_comp->setPlaceholderText("C++, Qt, Python, SQL");

    m_err = new QLabel(this);
    m_err->setStyleSheet("color: #f87171; font-size: 12px;");

    m_info = new QLabel(this);
    m_info->setStyleSheet("color: #38bdf8; font-size: 12px;");

    m_cvBtn = new QPushButton("Importer un CV", this);


    auto* formLayout = new QFormLayout();
    formLayout->setSpacing(12);
    formLayout->addRow("Nom", m_nom);
    formLayout->addRow("Prénom", m_prenom);
    formLayout->addRow("Email", m_email);
    // Age seulement si la colonne existe ; Equipe (obligatoire) et telephone si presents
    if (participantsAColonne("AGE")) formLayout->addRow("Âge", m_age);
    else m_age->hide();
    formLayout->addRow("Sexe", m_sexe);
    if (participantsAColonne("ID_EQUIPE")) {
        m_equipe = new QComboBox(this);
        m_equipe->addItem("Choisir une équipe", "");
        QSqlQuery qe;
        if (qe.exec("SELECT ID_EQUIPE, NOM_EQUIPE FROM EQUIPES ORDER BY NOM_EQUIPE"))
            while (qe.next())
                m_equipe->addItem(qe.value(1).toString() + "  (" + qe.value(0).toString().trimmed() + ")",
                                  qe.value(0).toString().trimmed());
        formLayout->addRow("Équipe *", m_equipe);
    }
    if (participantsAColonne("NUM")) {
        m_num = new QLineEdit(this);
        m_num->setPlaceholderText("Ex: 20123456");
        formLayout->addRow("Téléphone", m_num);
    }

    auto* rowComp = new QHBoxLayout();
    rowComp->addWidget(m_comp, 1);
    rowComp->addWidget(m_cvBtn);
    formLayout->addRow("Compétences", rowComp);

    mainLayout->addLayout(formLayout);
    mainLayout->addWidget(m_info);
    mainLayout->addWidget(m_err);

    auto* btnLayout = new QHBoxLayout();
    btnLayout->addStretch();

    auto* btnCancel = new QPushButton("Annuler", this);
    auto* btnSave = new QPushButton("Enregistrer", this);
    btnSave->setObjectName("primaryBtn");

    btnLayout->addWidget(btnCancel);
    btnLayout->addWidget(btnSave);
    mainLayout->addLayout(btnLayout);

    connect(btnSave, &QPushButton::clicked, this, [this] { validate(); });
    connect(btnCancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_cvBtn, &QPushButton::clicked, this, [this] { importerCv(); });

    if (p) {
        m_nom->setText(p->nom);
        m_prenom->setText(p->prenom);
        m_email->setText(p->email);
        m_comp->setText(p->competences.join(", "));
        m_age->setText(p->age > 0 ? QString::number(p->age) : "");
        const int sexeIndex = m_sexe->findData(p->sexe);
        if (sexeIndex >= 0) m_sexe->setCurrentIndex(sexeIndex);
        if (m_equipe) { const int e = m_equipe->findData(p->idEquipe); if (e >= 0) m_equipe->setCurrentIndex(e); }
        if (m_num) m_num->setText(p->num);
    }
}

Participant ParticipantFormDialog::result(const QString& id) const {
    Participant p;
    p.id = id;
    p.nom = m_nom->text().trimmed();
    p.prenom = m_prenom->text().trimmed();
    p.email = m_email->text().trimmed();
    p.age = m_age->text().toInt();
    p.sexe = m_sexe->currentData().toString();
    if (m_equipe) {
        p.idEquipe = m_equipe->currentData().toString();
        p.nomEquipe = m_equipe->currentText().section("  (", 0, 0);
    }
    if (m_num) p.num = m_num->text().trimmed();
    for (const QString& c : m_comp->text().split(',', Qt::SkipEmptyParts))
        p.competences << c.trimmed();
    return p;
}

void ParticipantFormDialog::validate() {
    if (m_nom->text().trimmed().isEmpty() || m_prenom->text().trimmed().isEmpty()) {
        m_err->setText("Renseignez le nom et le prénom.");
        return;
    }
    if (m_equipe && m_equipe->currentData().toString().isEmpty()) {
        m_err->setText("Choisissez l'équipe du participant.");
        return;
    }
    static const QRegularExpression re(R"(^\S+@\S+\.\S+$)");
    if (!re.match(m_email->text().trimmed()).hasMatch()) {
        m_err->setText("Saisissez une adresse e-mail valide.");
        return;
    }
    if (m_sexe->currentData().toString().isEmpty()) {
        m_err->setText("Choisissez Homme ou Femme.");
        return;
    }
    accept();
}

// ================================================================ Fenêtre principale
ParticipantsWindow::ParticipantsWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("Devena - Participants");
    resize(1360, 900);

    m_model = new ParticipantModel(this);

    // Recherche globale et tri alphabétique dans le tableau.
    m_proxy = new QSortFilterProxyModel(this);
    m_proxy->setSourceModel(m_model);
    m_proxy->setFilterCaseSensitivity(Qt::CaseInsensitive);
    m_proxy->setFilterKeyColumn(-1);
    m_proxy->setSortCaseSensitivity(Qt::CaseInsensitive);
    m_proxy->setSortRole(Qt::DisplayRole);
    m_proxy->setDynamicSortFilter(true);

    m_stack = new QUndoStack(this);

    // La connexion Oracle doit être ouverte dans main.cpp avant MainWindow.
    loadSample();

    auto* shell = new QWidget;
    shell->setObjectName("root");
    auto* h = new QHBoxLayout(shell);
    h->setContentsMargins(0, 0, 0, 0);
    h->setSpacing(0);
    h->addWidget(buildSidebar());

    auto* root = new QWidget;
    h->addWidget(root, 1);
    setCentralWidget(shell);

    auto* v = new QVBoxLayout(root);
    v->setContentsMargins(20, 16, 20, 16);
    v->setSpacing(10);

    auto* head = new QHBoxLayout;
    auto* titles = new QVBoxLayout;
    auto* title = new QLabel("Participants");
    title->setObjectName("title");
    auto* sub = new QLabel("Gérez les participants du hackathon");
    sub->setObjectName("sub");
    titles->addWidget(title);
    titles->addWidget(sub);
    head->addLayout(titles);
    head->addStretch();

    m_themeBtn = new QPushButton("🌙 Mode sombre");
    auto* pdfBtn = new QPushButton("Exporter en PDF");
    auto* addBtn = new QPushButton("+ Ajouter un participant");
    auto* aiBtn = new QPushButton("✦ Devena AI");
    auto* quizBtn = new QPushButton("◆ Quiz Arduino");
    addBtn->setObjectName("primary");
    aiBtn->setObjectName("aiButton");
    quizBtn->setObjectName("aiButton");
    quizBtn->setToolTip("Quiz : réponses avec les 4 boutons de la carte Arduino");

    head->addWidget(m_themeBtn);
    head->addWidget(pdfBtn);
    head->addWidget(aiBtn);
    head->addWidget(quizBtn);
    head->addWidget(addBtn);
    v->addLayout(head);

    auto* bar = new QHBoxLayout;
    m_search = new QLineEdit;
    m_search->setPlaceholderText("Rechercher un participant...");
    m_search->setClearButtonEnabled(true);
    auto* undoBtn = new QPushButton("↶ Annuler (Ctrl+Z)");
    bar->addWidget(m_search, 1);
    bar->addWidget(undoBtn);
    v->addLayout(bar);

    m_view = new QTableView;
    m_view->setModel(m_proxy);
    m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->setSelectionMode(QAbstractItemView::SingleSelection);
    m_view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_view->setShowGrid(false);
    m_view->setSortingEnabled(true);
    m_view->horizontalHeader()->setSortIndicatorShown(true);
    m_view->verticalHeader()->hide();
    m_view->verticalHeader()->setDefaultSectionSize(42);
    m_view->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_view->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Fixed);
    m_view->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Fixed);
    m_view->horizontalHeader()->setSectionResizeMode(5, QHeaderView::Fixed);
    m_view->horizontalHeader()->setSectionResizeMode(6, QHeaderView::Fixed);
    m_view->setColumnWidth(0, 90);
    m_view->setColumnWidth(4, 65);
    m_view->setColumnWidth(5, 90);
    m_view->setColumnWidth(6, 130);
    m_view->sortByColumn(1, Qt::AscendingOrder);

    auto* badges = new BadgeDelegate(m_view);
    auto* actions = new ParticipantActionsDelegate(m_view);
    m_view->setItemDelegateForColumn(3, badges);
    m_view->setItemDelegateForColumn(6, actions);
    m_view->setMinimumHeight(260);
    v->addWidget(m_view, 1);

    // Nouveau dashboard : quatre cartes alignées en bas de la page.
    v->addWidget(buildStatsChart(), 0);

    QAction* undoAct = m_stack->createUndoAction(this, "Annuler");
    undoAct->setShortcut(QKeySequence::Undo);
    QAction* redoAct = m_stack->createRedoAction(this, "Rétablir");
    redoAct->setShortcut(QKeySequence::Redo);
    addAction(undoAct);
    addAction(redoAct);

    connect(undoBtn, &QPushButton::clicked, m_stack, &QUndoStack::undo);
    connect(m_search, &QLineEdit::textChanged,
            m_proxy, &QSortFilterProxyModel::setFilterFixedString);
    connect(addBtn, &QPushButton::clicked, this, &ParticipantsWindow::onAdd);
    connect(aiBtn, &QPushButton::clicked, this, &ParticipantsWindow::ouvrirChatbot);
    connect(quizBtn, &QPushButton::clicked, this, [this] {
        QList<QPair<QString, QString>> joueurs;
        for (int r = 0; r < m_model->rowCount(); ++r) {
            const Participant& pa = m_model->at(r);
            joueurs.append({pa.id, pa.prenom + " " + pa.nom});
        }
        QuizArduinoDialog dlg(this, joueurs);
        dlg.exec();
    });
    connect(pdfBtn, &QPushButton::clicked, this, &ParticipantsWindow::exportPdf);
    connect(m_themeBtn, &QPushButton::clicked, this, &ParticipantsWindow::toggleTheme);
    connect(m_model, &ParticipantModel::changed, this, &ParticipantsWindow::refreshKpis);
    connect(m_skillCombo, &QComboBox::currentTextChanged,
            this, [this](const QString&) { refreshSkillDetails(); });

    connect(m_view, &QTableView::clicked, this, [this](const QModelIndex& i) {
        if (i.column() < 2)
            onView(i.data(ParticipantModel::IdRole).toString());
    });
    connect(actions, &ParticipantActionsDelegate::viewClicked, this, &ParticipantsWindow::onView, Qt::QueuedConnection);
    connect(actions, &ParticipantActionsDelegate::editClicked, this, &ParticipantsWindow::onEdit, Qt::QueuedConnection);
    connect(actions, &ParticipantActionsDelegate::deleteClicked, this, &ParticipantsWindow::onDelete, Qt::QueuedConnection);

    applyTheme(true);   // mode sombre par defaut, comme le reste de l'application
    refreshKpis();
}

QWidget* ParticipantsWindow::buildStatsChart() {
    auto* container = new QWidget(this);
    container->setObjectName("skillsDashboard");
    container->setMinimumHeight(220);
    container->setMaximumHeight(255);

    auto* outer = new QVBoxLayout(container);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(7);

    auto* title = new QLabel("Statistiques des compétences");
    title->setObjectName("section");
    outer->addWidget(title);

    auto makeCard = [container](const QString& heading) {
        auto* card = new QFrame(container);
        card->setObjectName("statsCard");
        card->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        auto* layout = new QVBoxLayout(card);
        layout->setContentsMargins(12, 10, 12, 10);
        layout->setSpacing(7);
        auto* label = new QLabel(heading.toUpper(), card);
        label->setObjectName("statsCardTitle");
        layout->addWidget(label);
        return qMakePair(card, layout);
    };

    auto* row = new QHBoxLayout;
    row->setSpacing(10);

    // Carte 1 : vue générale.
    auto overview = makeCard("Vue générale");
    auto* totalRow = new QHBoxLayout;
    m_statsTotal = new QLabel("0", overview.first);
    m_statsTotal->setObjectName("statsBigValue");
    auto* totalCaption = new QLabel("Participants\nenregistrés", overview.first);
    totalCaption->setObjectName("statsMuted");
    totalRow->addWidget(m_statsTotal);
    totalRow->addWidget(totalCaption, 1);
    overview.second->addLayout(totalRow);
    overview.second->addSpacing(2);

    auto addSummaryLine = [overview](const QString& caption, QLabel*& valueLabel) {
        auto* line = new QHBoxLayout;
        auto* text = new QLabel(caption, overview.first);
        text->setObjectName("statsMuted");
        valueLabel = new QLabel("0", overview.first);
        valueLabel->setObjectName("statsSmallValue");
        line->addWidget(text, 1);
        line->addWidget(valueLabel);
        overview.second->addLayout(line);
    };
    addSummaryLine("Compétences différentes", m_statsUnique);
    addSummaryLine("Avec compétences", m_statsWith);
    addSummaryLine("Sans compétences", m_statsWithout);
    overview.second->addStretch();
    row->addWidget(overview.first, 1);

    // Carte 2 : top 5 des compétences.
    auto top = makeCard("Top 5 compétences");
    m_topSkillsLayout = new QVBoxLayout;
    m_topSkillsLayout->setSpacing(5);
    top.second->addLayout(m_topSkillsLayout, 1);
    row->addWidget(top.first, 1);

    // Carte 3 : répartition par pôle.
    auto poles = makeCard("Répartition par pôle");
    m_poleSeries = new QPieSeries;
    m_poleSeries->setHoleSize(0.52);
    auto* chart = new QChart;
    chart->addSeries(m_poleSeries);
    chart->setBackgroundVisible(false);
    chart->setBackgroundRoundness(0);
    chart->legend()->setAlignment(Qt::AlignBottom);
    chart->legend()->setLabelColor(QColor("#9fb3c8"));
    chart->setMargins(QMargins(0, 0, 0, 0));
    m_poleChartView = new QChartView(chart, poles.first);
    m_poleChartView->setRenderHint(QPainter::Antialiasing);
    m_poleChartView->setStyleSheet("background:transparent; border:none;");
    m_poleChartView->setMinimumHeight(145);
    poles.second->addWidget(m_poleChartView, 1);
    row->addWidget(poles.first, 1);

    // Carte 4 : détail des participants selon une compétence.
    auto detail = makeCard("Participants par compétence");
    m_skillCombo = new QComboBox(detail.first);
    m_skillCombo->setMinimumHeight(30);
    detail.second->addWidget(m_skillCombo);
    m_skillDetails = new QLabel("Sélectionnez une compétence pour voir les participants.", detail.first);
    m_skillDetails->setObjectName("statsMuted");
    m_skillDetails->setWordWrap(true);
    m_skillDetails->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    detail.second->addWidget(m_skillDetails, 1);
    row->addWidget(detail.first, 1);

    outer->addLayout(row, 1);
    return container;
}

static bool memesDonnees(const QList<Participant>& a, const QList<Participant>& b) {
    if (a.size() != b.size()) return false;
    const auto cle = [](const Participant& p) {
        return QStringList{p.id, p.nom, p.prenom, p.email, p.competences.join(','),
                           QString::number(p.age), p.sexe, p.idEquipe, p.nomEquipe, p.num};
    };
    for (int i = 0; i < a.size(); ++i)
        if (cle(a[i]) != cle(b[i])) return false;
    return true;
}

void ParticipantsWindow::actualiser() { loadSample(); }

void ParticipantsWindow::loadSample() {
    QList<Participant> lus;
    // noms des equipes (table EQUIPES) pour l'affichage
    QMap<QString, QString> equipes;
    {
        QSqlQuery qe;
        if (qe.exec("SELECT ID_EQUIPE, NOM_EQUIPE FROM EQUIPES"))
            while (qe.next()) equipes[qe.value(0).toString().trimmed()] = qe.value(1).toString();
    }
    QSqlQuery query;
    const QString sql =
        QString("SELECT ID_PARTICIPANT, NOM, PRENOM, EMAIL, COMPETENCES, %1, SEXE, %2, %3 "
                "FROM PARTICIPANTS ORDER BY ID_PARTICIPANT")
            .arg(participantsAColonne("AGE") ? "AGE" : "NULL")
            .arg(participantsAColonne("ID_EQUIPE") ? "ID_EQUIPE" : "NULL")
            .arg(participantsAColonne("NUM") ? "NUM" : "NULL");

    if (!query.exec(sql)) {
        qCritical() << "Erreur de lecture PARTICIPANTS :" << query.lastError().text();
        QMessageBox::warning(this, "Connexion Oracle",
                             "Impossible de charger les participants depuis Oracle.\n\n"
                                 + query.lastError().text());
        return;
    }

    while (query.next()) {
        Participant p;
        p.id = query.value(0).toString();
        p.nom = query.value(1).toString();
        p.prenom = query.value(2).toString();
        p.email = query.value(3).toString();
        p.competences = query.value(4).toString().split(',', Qt::SkipEmptyParts);
        for (QString& competence : p.competences)
            competence = competence.trimmed();
        p.competences.removeAll(QString());
        p.age = query.value(5).toInt();
        p.sexe = query.value(6).toString();
        p.idEquipe = query.value(7).toString().trimmed();
        p.nomEquipe = equipes.value(p.idEquipe);
        p.num = query.value(8).toString();
        lus.append(p);
    }
    query.finish();

    // Rien n'a change : on garde le tableau et l'historique d'annulation.
    // Sinon l'historique ne correspond plus aux lignes affichees : on le vide.
    if (memesDonnees(lus, m_model->all())) return;
    m_model->remplacerTout(lus);
    m_stack->clear();
}

void ParticipantsWindow::onAdd() {
    if (ecritureRefusee(this, SessionManager::Module::Participants)) return;
    ParticipantFormDialog dlg(this);
    if (dlg.exec() == QDialog::Accepted)
        m_stack->push(new AddCmd(m_model, dlg.result(m_model->nextId())));
}

void ParticipantsWindow::onEdit(const QString& id) {
    if (ecritureRefusee(this, SessionManager::Module::Participants)) return;
    int r = m_model->rowOf(id);
    if (r < 0) return;
    const Participant old = m_model->at(r);
    ParticipantFormDialog dlg(this, &old);
    if (dlg.exec() == QDialog::Accepted)
        m_stack->push(new EditCmd(m_model, old, dlg.result(old.id)));
}

void ParticipantsWindow::onDelete(const QString& id) {
    if (ecritureRefusee(this, SessionManager::Module::Participants)) return;
    int r = m_model->rowOf(id);
    if (r < 0) return;
    m_stack->push(new DeleteCmd(m_model, m_model->at(r)));
    statusBar()->showMessage("Participant supprimé. Ctrl+Z pour annuler.", 5000);
}

void ParticipantsWindow::onView(const QString& id) {
    int r = m_model->rowOf(id);
    if (r < 0) return;
    ProfileDialog(m_model->at(r), this).exec();
}

void ParticipantsWindow::exportPdf() {
    QString file = QFileDialog::getSaveFileName(
        this,
        "Exporter la liste des participants en PDF",
        QString("Devena_Participants_%1.pdf").arg(QDate::currentDate().toString("yyyyMMdd")),
        "Fichier PDF (*.pdf)");

    if (file.isEmpty())
        return;
    if (!file.endsWith(".pdf", Qt::CaseInsensitive))
        file += ".pdf";

    const QList<Participant>& participants = m_model->all();

    QString html = R"HTML(
<!DOCTYPE html>
<html>
<head>
<meta charset="utf-8">
<style>
    body { font-family: Arial, sans-serif; color: #eaf3fa; background: #071522; font-size: 8pt; }
    .header { width: 100%; border-bottom: 2px solid #22d3ee; padding-bottom: 9px; margin-bottom: 15px; }
    .brand { color: #22d3ee; font-size: 25pt; font-weight: bold; letter-spacing: 1px; }
    .tagline { color: #91a7b8; font-size: 7pt; }
    .date { color: #91a7b8; font-size: 7pt; text-align: right; }
    h1 { color: #22d3ee; font-size: 14pt; text-align: center; margin: 12px 0 8px 0; }
    .summary { color: #91a7b8; font-size: 8pt; margin: 8px 0 10px 0; }
    table { width: 100%; border-collapse: collapse; table-layout: fixed; }
    th { background: #12334a; color: #22d3ee; border: 1px solid #24465b; padding: 6px 4px; font-size: 7pt; }
    td { background: #0d2030; color: #eaf3fa; border: 1px solid #1d3a50; padding: 6px 4px; font-size: 6.5pt; word-wrap: break-word; }
    tr:nth-child(even) td { background: #10283b; }
    .id { color: #22d3ee; font-weight: bold; }
    .empty { text-align: center; color: #91a7b8; padding: 18px; }
    .footer { border-top: 1px solid #24465b; margin-top: 24px; padding-top: 8px; text-align: center; }
    .footer-title { color: #22d3ee; font-weight: bold; font-size: 9pt; }
    .footer-sub { color: #91a7b8; font-size: 6.5pt; }
</style>
</head>
<body>
<div class="header">
<table style="border-collapse:collapse; border:none;">
<tr>
<td style="background:#071522; border:none; width:55%; padding:0;">
<div class="brand">DEVENA</div>
<div class="tagline">GESTION DES HACKATHONS • MODULE PARTICIPANTS</div>
</td>
<td style="background:#071522; border:none; text-align:right; padding:0;" class="date">
Exporté le DATE_EXPORT
</td>
</tr>
</table>
</div>
<h1>LISTE DES PARTICIPANTS</h1>
<p class="summary">Nombre de participants : TOTAL_PARTICIPANTS</p>
<table>
<colgroup>
<col style="width:9%"><col style="width:13%"><col style="width:13%">
<col style="width:20%"><col style="width:25%"><col style="width:8%"><col style="width:12%">
</colgroup>
<thead>
<tr><th>ID</th><th>Nom</th><th>Prénom</th><th>Email</th><th>Compétences</th><th>Âge</th><th>Sexe</th></tr>
</thead>
<tbody>
)HTML";

    html.replace("DATE_EXPORT", QDate::currentDate().toString("dd/MM/yyyy"));
    html.replace("TOTAL_PARTICIPANTS", QString::number(participants.size()));

    if (participants.isEmpty()) {
        html += "<tr><td colspan='7' class='empty'>Aucun participant enregistré.</td></tr>";
    } else {
        for (const Participant& p : participants) {
            const QString age = p.age > 0 ? QString::number(p.age) : QString("—");
            const QString sexe = p.sexe.isEmpty() ? QString("—") : p.sexe;
            const QString competences = p.competences.isEmpty()
                                            ? QString("—")
                                            : p.competences.join(", ");
            html += QString(
                        "<tr><td class='id'>%1</td><td>%2</td><td>%3</td><td>%4</td>"
                        "<td>%5</td><td>%6</td><td>%7</td></tr>")
                        .arg(p.id.toHtmlEscaped())
                        .arg(p.nom.toHtmlEscaped())
                        .arg(p.prenom.toHtmlEscaped())
                        .arg(p.email.toHtmlEscaped())
                        .arg(competences.toHtmlEscaped())
                        .arg(age.toHtmlEscaped())
                        .arg(sexe.toHtmlEscaped());
        }
    }

    html += R"HTML(
</tbody>
</table>
<div class="footer">
    <div class="footer-title">DEVENA</div>
    <div class="footer-sub">HACK TODAY / BUILD TOMORROW</div>
    <div class="footer-sub">Document généré automatiquement depuis les données des participants.</div>
</div>
</body>
</html>
)HTML";

    QTextDocument document;
    document.setDefaultFont(QFont("Arial", 8));
    document.setDocumentMargin(8);
    document.setHtml(html);

    QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setOutputFileName(file);
    printer.setPageSize(QPageSize(QPageSize::A4));
    printer.setPageOrientation(QPageLayout::Portrait);
    printer.setPageMargins(QMarginsF(12, 12, 12, 14), QPageLayout::Millimeter);
    document.setPageSize(printer.pageLayout().paintRect(QPageLayout::Point).size());

    document.print(&printer);

    statusBar()->showMessage("PDF exporté : " + file, 6000);
    QMessageBox::information(this, "Export PDF",
                             "Le PDF a été créé avec succès :\n" + file);
}

void ParticipantsWindow::toggleTheme() { applyTheme(!m_dark); }

static void styleChart(QChart* chart, bool dark) {
    if (!chart)
        return;
    const QColor textColor = dark ? QColor("#9fb3c8") : QColor("#5b6675");
    chart->setTitleBrush(QBrush(textColor));
    chart->legend()->setLabelColor(textColor);
}

void ParticipantsWindow::applyTheme(bool dark) {
    m_dark = dark;
    ParticipantsTheme::accent = dark ? QColor(34, 211, 238) : QColor(31, 111, 235);
    ParticipantsTheme::accentBg = dark ? QColor(14, 58, 74) : QColor(227, 238, 254);
    setStyleSheet(participantsStyle(dark));   // seulement ce module, pas toute l'application

    if (m_poleChartView)
        styleChart(m_poleChartView->chart(), dark);

    if (m_themeBtn)
        m_themeBtn->setText(dark ? "☀ Mode clair" : "🌙 Mode sombre");
    if (m_view)
        m_view->viewport()->update();
}

void ParticipantsWindow::refreshKpis() {
    if (!m_model)
        return;

    QMap<QString, int> frequency;
    QStringList uniqueSkills;
    int withSkills = 0;
    int developerCount = 0;
    int iaCount = 0;
    int designCount = 0;

    for (const Participant& participant : m_model->all()) {
        QStringList participantSkills;
        for (const QString& rawSkill : participant.competences) {
            const QString skill = rawSkill.trimmed();
            if (skill.isEmpty())
                continue;

            QString canonical;
            for (const QString& existing : uniqueSkills) {
                if (existing.compare(skill, Qt::CaseInsensitive) == 0) {
                    canonical = existing;
                    break;
                }
            }
            if (canonical.isEmpty()) {
                canonical = skill;
                uniqueSkills.append(canonical);
            }
            if (!participantSkills.contains(canonical, Qt::CaseInsensitive))
                participantSkills.append(canonical);
        }

        if (!participantSkills.isEmpty()) {
            ++withSkills;
            for (const QString& skill : participantSkills)
                ++frequency[skill];

            const QString pole = participant.pole();
            if (pole == "IA & Data Specialists") ++iaCount;
            else if (pole == "Designers & Leads") ++designCount;
            else ++developerCount;
        }
    }

    if (m_statsTotal) m_statsTotal->setText(QString::number(m_model->rowCount()));
    if (m_statsUnique) m_statsUnique->setText(QString::number(uniqueSkills.size()));
    if (m_statsWith) m_statsWith->setText(QString::number(withSkills));
    if (m_statsWithout) m_statsWithout->setText(QString::number(m_model->rowCount() - withSkills));

    // Top 5 skills : tri par fréquence décroissante, puis ordre alphabétique.
    if (m_topSkillsLayout) {
        while (QLayoutItem* item = m_topSkillsLayout->takeAt(0)) {
            if (QWidget* widget = item->widget())
                widget->deleteLater();
            delete item;
        }

        QVector<QPair<QString, int>> topSkills;
        topSkills.reserve(frequency.size());
        for (auto it = frequency.cbegin(); it != frequency.cend(); ++it)
            topSkills.append(qMakePair(it.key(), it.value()));

        std::sort(topSkills.begin(), topSkills.end(),
                  [](const auto& a, const auto& b) {
                      if (a.second != b.second) return a.second > b.second;
                      return a.first.compare(b.first, Qt::CaseInsensitive) < 0;
                  });

        const int maximum = topSkills.isEmpty() ? 1 : topSkills.first().second;
        const int limit = qMin(5, static_cast<int>(topSkills.size()));
        if (limit == 0) {
            auto* empty = new QLabel("Aucune compétence enregistrée.");
            empty->setObjectName("statsMuted");
            m_topSkillsLayout->addWidget(empty);
        } else {
            for (int i = 0; i < limit; ++i) {
                auto* itemWidget = new QWidget;
                auto* itemLayout = new QVBoxLayout(itemWidget);
                itemLayout->setContentsMargins(0, 0, 0, 0);
                itemLayout->setSpacing(2);

                auto* line = new QHBoxLayout;
                auto* name = new QLabel(topSkills[i].first);
                auto* count = new QLabel(QString::number(topSkills[i].second));
                count->setStyleSheet("font-weight:600;");
                line->addWidget(name, 1);
                line->addWidget(count);

                auto* bar = new QProgressBar;
                bar->setRange(0, maximum);
                bar->setValue(topSkills[i].second);
                bar->setTextVisible(false);
                bar->setFixedHeight(7);

                itemLayout->addLayout(line);
                itemLayout->addWidget(bar);
                m_topSkillsLayout->addWidget(itemWidget);
            }
        }
        m_topSkillsLayout->addStretch();
    }

    // Diagramme en anneau : chaque participant n'est compté qu'une fois.
    if (m_poleSeries) {
        m_poleSeries->clear();
        QPieSlice* dev = m_poleSeries->append("Developers", developerCount);
        QPieSlice* ia = m_poleSeries->append("IA & Data", iaCount);
        QPieSlice* design = m_poleSeries->append("Designers & Leads", designCount);
        if (dev) dev->setBrush(QBrush(QColor("#22c6df")));
        if (ia) ia->setBrush(QBrush(QColor("#f4b942")));
        if (design) design->setBrush(QBrush(QColor("#f47764")));
        for (QPieSlice* slice : m_poleSeries->slices())
            slice->setLabelVisible(false);
    }

    // Liste déroulante des compétences disponibles.
    if (m_skillCombo) {
        const QString previous = m_skillCombo->currentText();
        const QSignalBlocker blocker(m_skillCombo);
        m_skillCombo->clear();
        QStringList sortedSkills = uniqueSkills;
        sortedSkills.sort(Qt::CaseInsensitive);
        m_skillCombo->addItems(sortedSkills);
        const int oldIndex = m_skillCombo->findText(previous, Qt::MatchFixedString);
        if (oldIndex >= 0)
            m_skillCombo->setCurrentIndex(oldIndex);
    }

    refreshSkillDetails();
}

void ParticipantsWindow::refreshSkillDetails() {
    if (!m_skillCombo || !m_skillDetails)
        return;

    const QString selectedSkill = m_skillCombo->currentText().trimmed();
    if (selectedSkill.isEmpty()) {
        m_skillDetails->setText("Aucune compétence disponible.");
        return;
    }

    QStringList names;
    for (const Participant& participant : m_model->all()) {
        bool hasSkill = false;
        for (const QString& skill : participant.competences) {
            if (skill.trimmed().compare(selectedSkill, Qt::CaseInsensitive) == 0) {
                hasSkill = true;
                break;
            }
        }
        if (hasSkill)
            names.append(participant.prenom + " " + participant.nom);
    }

    if (names.isEmpty()) {
        m_skillDetails->setText("Aucun participant ne possède cette compétence.");
    } else {
        m_skillDetails->setText(
            QString("%1 participant(s) possèdent %2 :\n• %3")
                .arg(names.size())
                .arg(selectedSkill)
                .arg(names.join("\n• ")));
    }
}

QWidget* ParticipantsWindow::buildSidebar()
{
    QWidget* bar = new QWidget(this);
    bar->setObjectName("sidebar");
    bar->setFixedWidth(220);

    QVBoxLayout* l = new QVBoxLayout(bar);
    l->setContentsMargins(12, 20, 12, 20);
    l->setSpacing(10);

    QLabel* logo = new QLabel("DEVENA");
    logo->setObjectName("logo");
    logo->setAlignment(Qt::AlignCenter);
    l->addWidget(logo);

    l->addSpacing(25);

    const QStringList items = {
        "Tableau de bord",
        "Employés",
        "Participants",
        "Équipes",
        "Projets",
        "Évaluations",
        "Paramètres"
    };

    for (const QString& item : items)
    {
        QPushButton* b = new QPushButton(item);
        b->setObjectName("navButton");
        b->setCursor(Qt::PointingHandCursor);
        b->setMinimumHeight(42);

        if (item == "Participants")
            b->setProperty("active", true);

        connect(b, &QPushButton::clicked, this,
                [this, item]()
                {
                    if (item == "Participants")
                    {
                        // Le module Participants est déjà affiché.
                        return;
                    }

                    if (item != "Paramètres")
                    {
                        emit naviguer(item);   // AppShell ouvre le module demande
                        return;
                    }

                    statusBar()->showMessage(
                        item + " : bientôt disponible", 3000);
                });

        l->addWidget(b);
    }

    l->addStretch();

    QLabel* foot = new QLabel("Devena - Gestion des Hackathons");
    foot->setObjectName("sub");
    foot->setAlignment(Qt::AlignCenter);
    l->addWidget(foot);

    return bar;
}


void ParticipantFormDialog::importerCv() {
    const QString f = QFileDialog::getOpenFileName(this, "Choisir un CV", QString(), "CV (*.pdf *.txt)");
    if (f.isEmpty()) return;

    QString erreur;
    const QString texte = CvExtracteur::lireFichier(f, &erreur);
    if (texte.trimmed().isEmpty()) {
        m_err->setText(erreur.isEmpty() ? "Aucun texte lisible dans ce fichier." : erreur);
        return;
    }
    m_err->clear();
    m_cvBtn->setEnabled(false);
    m_info->setText("Analyse du CV en cours...");

    auto* ex = new CvExtracteur(this);
    connect(ex, &CvExtracteur::termine, this, [this, ex](const ResultatCv& r) {
        ex->deleteLater();
        m_cvBtn->setEnabled(true);
        m_info->clear();
        CvPreviewDialog dlg(r, this);
        if (dlg.exec() != QDialog::Accepted) return;
        QStringList all = m_comp->text().split(',', Qt::SkipEmptyParts);
        for (QString& s : all) s = s.trimmed();
        for (const QString& c : dlg.selection())
            if (!all.contains(c, Qt::CaseInsensitive)) all << c;
        m_comp->setText(all.join(", "));
    });
    ex->analyser(texte);
}

CvExtracteur::CvExtracteur(QObject* parent) : QObject(parent), m_net(new QNetworkAccessManager(this)) {}

QString CvExtracteur::lireFichier(const QString& chemin, QString* erreur) {
    if (chemin.endsWith(".pdf", Qt::CaseInsensitive)) {
#ifdef HAS_QTPDF
        QPdfDocument doc;
        if (doc.load(chemin) != QPdfDocument::Error::None) {
            if (erreur) *erreur = "Impossible d'ouvrir ce PDF.";
            return {};
        }
        QString t;
        for (int i = 0; i < doc.pageCount(); ++i) t += doc.getAllText(i).text() + "\n";
        return t;
#else
        if (erreur) *erreur = "Lecture PDF indisponible (Qt 6 + module pdf requis). Utilisez un fichier .txt.";
        return {};
#endif
    }
    QFile f(chemin);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        if (erreur) *erreur = "Impossible d'ouvrir le fichier.";
        return {};
    }
    return QString::fromUtf8(f.readAll());
}

void CvExtracteur::analyser(const QString& texteCv) {
    const QString cle = qEnvironmentVariable("DEVENA_AI_KEY");
    if (cle.isEmpty()) {
        emit termine(extractionLocale(texteCv));
        return;
    }
    appelIA(texteCv.left(8000), cle);
}

ResultatCv CvExtracteur::extractionLocale(const QString& texte) const {
    ResultatCv r;
    QStringList keywords = {"C++", "Qt", "Python", "Java", "Figma", "SQL", "TensorFlow", "Pandas", "Scrum", "Réseaux", "Deep learning", "MQTT"};
    for (const QString& kw : keywords) {
        if (texte.contains(kw, Qt::CaseInsensitive))
            r.competences << kw;
    }
    return r;
}

void CvExtracteur::appelIA(const QString& texte, const QString& cle) {
    const QString consigne =
        "Tu es un assistant de recrutement pour un hackathon. Analyse le CV ci-dessous. "
        "Réponds uniquement avec un objet JSON valide contenant les clés : "
        "competences (tableau de chaînes), niveau (Débutant, Intermédiaire ou Expert), "
        "domaine (Dev, IA et Data, Design ou Gestion). "
        "N'invente aucune compétence absente du CV.\n\nCV :\n" + texte;

    QNetworkRequest req(QUrl("https://api.anthropic.com/v1/messages"));
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    req.setRawHeader("x-api-key", cle.toUtf8());
    req.setRawHeader("anthropic-version", "2023-06-01");
#if QT_VERSION >= QT_VERSION_CHECK(5, 15, 0)
    req.setTransferTimeout(15000);
#endif

    const QJsonObject message{{"role", "user"}, {"content", consigne}};
    const QJsonObject body{
        {"model", qEnvironmentVariable("DEVENA_AI_MODEL", "claude-haiku-4-5-20251001")},
        {"max_tokens", 700},
        {"messages", QJsonArray{message}}
    };

    QNetworkReply* reply = m_net->post(
        req, QJsonDocument(body).toJson(QJsonDocument::Compact));

    connect(reply, &QNetworkReply::finished, this, [this, reply, texte]() {
        const QByteArray responseBytes = reply->readAll();
        ResultatCv result;

        if (reply->error() != QNetworkReply::NoError) {
            qWarning() << "Erreur Anthropic API :" << reply->errorString();
            result = extractionLocale(texte);
            reply->deleteLater();
            emit termine(result);
            return;
        }

        const QJsonObject root = QJsonDocument::fromJson(responseBytes).object();
        const QJsonArray content = root.value("content").toArray();
        QString responseText;
        for (const QJsonValue& value : content) {
            if (value.isObject()) {
                const QJsonObject block = value.toObject();
                if (block.value("type").toString() == "text") {
                    responseText = block.value("text").toString().trimmed();
                    break;
                }
            }
        }

        // Accepte aussi une réponse entourée de balises Markdown ```json.
        if (responseText.startsWith("```")) {
            const qsizetype firstNewLine = responseText.indexOf('\n');
            if (firstNewLine >= 0)
                responseText = responseText.mid(firstNewLine + 1);
            if (responseText.trimmed().endsWith("```"))
                responseText = responseText.trimmed().chopped(3).trimmed();
        }

        QJsonParseError parseError;
        const QJsonDocument parsed = QJsonDocument::fromJson(responseText.toUtf8(), &parseError);
        if (parseError.error == QJsonParseError::NoError && parsed.isObject()) {
            const QJsonObject data = parsed.object();
            const QJsonArray skills = data.value("competences").toArray();
            for (const QJsonValue& skillValue : skills) {
                const QString skill = skillValue.toString().trimmed();
                if (!skill.isEmpty() && !result.competences.contains(skill, Qt::CaseInsensitive))
                    result.competences.append(skill);
            }
            result.niveau = data.value("niveau").toString();
            result.domaine = data.value("domaine").toString();
            result.viaIA = !result.competences.isEmpty();
        } else {
            qWarning() << "Réponse JSON Anthropic invalide :" << parseError.errorString();
            result = extractionLocale(texte);
        }

        reply->deleteLater();
        emit termine(result);
    });
}

CvPreviewDialog::CvPreviewDialog(const ResultatCv& r, QWidget* parent) : QDialog(parent) {
    setWindowTitle("Aperçu du CV analysé");
    auto* l = new QVBoxLayout(this);
    l->addWidget(new QLabel("Compétences détectées :"));

    m_list = new QListWidget(this);
    for (const QString& c : r.competences) {
        auto* item = new QListWidgetItem(c, m_list);
        item->setCheckState(Qt::Checked);
    }
    l->addWidget(m_list);

    auto* bb = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(bb, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(bb, &QDialogButtonBox::rejected, this, &QDialog::reject);
    l->addWidget(bb);
}

QStringList CvPreviewDialog::selection() const {
    QStringList sel;
    if (!m_list) return sel;
    for (int i = 0; i < m_list->count(); ++i) {
        if (m_list->item(i)->checkState() == Qt::Checked)
            sel << m_list->item(i)->text();
    }
    return sel;
}
void ParticipantsWindow::ouvrirChatbot()
{
    ChatbotDialog dialog(this);
    dialog.exec();
}
