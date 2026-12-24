
#include "employee.h"

#include <QApplication>
#include <QComboBox>
#include <QDate>
#include <QPair>
#include <QDateTime>
#include <QDateEdit>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QMessageBox>
#include <QPainter>
#include <QVariantMap>
#include <QPdfWriter>
#include <QPrinter>
#include <QPushButton>
#include <QRegularExpression>
#include <QSignalBlocker>
#include <QSortFilterProxyModel>
#include <QStatusBar>
#include <QTableView>
#include <QTextDocument>
#include <QTextStream>
#include <QUndoStack>
#include <QVBoxLayout>
#include <QPixmap>
#include <QPolygonF>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>

// ══════════════════════════════════════════════════════════════════
//  Theme helper
// ══════════════════════════════════════════════════════════════════
QString makeStyle(bool dark)
{
    // jeton, mode sombre, mode clair doux (memes couleurs que le tableau de bord)
    static const char *couleurs[][3] = {
        {"{bg}",    "#050B14", "#EBF0F5"},
        {"{card}",  "#081522", "#F7F9FC"},
        {"{side}",  "#030A13", "#F2F5F9"},
        {"{tx}",    "#F3F6FA", "#1F2D3D"},
        {"{tx2}",   "#8FA9C3", "#5E6E82"},
        {"{bd}",    "#1B344B", "#D6DFE8"},
        {"{mu}",    "#4785B8", "#6B7C90"},
        {"{acTx}",  "#08D5E8", "#0A7F8F"},
        {"{acBg}",  "#092B3A", "#DCF2F5"},
        {"{acHov}", "#38e8f5", "#2CC6D8"},
        {"{onAc}",  "#030A13", "#06303A"},
        {"{hov}",   "#0D2637", "#E3EBF2"},
        {"{row}",   "#050B14", "#F7F9FC"},
        {"{ac}",    "#08D5E8", "#14B8CC"},
    };
    QString s = QStringLiteral(R"(
QWidget { background:transparent; color:{tx}; font-size:13px; font-family:'Segoe UI'; }
QMainWindow, QDialog, QWidget#root { background:{bg}; }
QToolTip { background:{card}; color:{tx}; border:1px solid {bd}; padding:4px 8px; }
QMenu { background:{card}; border:1px solid {bd}; color:{tx}; }
QMenu::item:selected { background:{acBg}; color:{acTx}; }
QComboBox QAbstractItemView { background:{card}; border:1px solid {bd}; color:{tx};
                              selection-background-color:{acBg}; selection-color:{acTx}; }
QCalendarWidget QWidget { background:{card}; color:{tx}; }
QCalendarWidget QAbstractItemView { background:{card}; color:{tx};
                                    selection-background-color:{ac}; selection-color:{onAc}; }
QCalendarWidget QToolButton { background:transparent; color:{tx}; }
QSpinBox { background:{card}; border:1px solid {bd}; border-radius:9px; padding:7px 10px; }
QCheckBox, QRadioButton { background:transparent; }
QFrame#kpi { background:{card}; border:1px solid {bd}; border-radius:12px; }
QLabel#title { font-size:30px; font-weight:700; }
QLabel#sub, QLabel#kpiTitle { color:{tx2}; }
QLabel#kpiVal { font-size:22px; font-weight:700; color:{acTx}; }
QLineEdit, QComboBox, QDateEdit, QDoubleSpinBox { background:{card}; border:1px solid {bd}; border-radius:9px; padding:7px 10px; }
QLineEdit:focus, QComboBox:focus, QDateEdit:focus, QDoubleSpinBox:focus { border:1px solid {ac}; }
QPushButton { background:{card}; border:1px solid {bd}; border-radius:9px; padding:7px 14px; color:{tx}; }
QPushButton:hover { background:{hov}; border-color:{ac}; }
QPushButton#primary { background:{ac}; border-color:{ac}; color:{onAc}; font-weight:700; }
QPushButton#primary:hover { background:{acHov}; }
QTableView { background:{row}; border:1px solid {bd}; border-radius:12px; gridline-color:transparent;
             selection-background-color:{acBg}; selection-color:{tx}; }
QHeaderView::section { background:{row}; color:{acTx}; border:none; border-bottom:1px solid {bd};
                       padding:10px 7px; font-weight:700; font-size:13px; }
QLabel#avatar { background:{acBg}; color:{acTx}; border-radius:40px; font-size:26px; font-weight:600; }
QLabel#status { border-radius:10px; padding:3px 10px; font-weight:600; }
QLabel#logo { font-size:22px; font-weight:700; color:{acTx}; }
QFrame#sidebar { background:{side}; border-right:1px solid {bd}; }
QFrame#sidebar QLabel { background:transparent; }
QPushButton#nav { background:transparent; border:1px solid transparent; text-align:left; padding:11px 14px; color:{tx2}; border-radius:9px; }
QFrame#sidebar QLabel#sub { color:{mu}; }
QPushButton#nav:hover { background:{hov}; color:{tx}; border-color:{bd}; }
QPushButton#nav[active="true"] { background:{acBg}; color:{acTx}; border:1px solid {ac}; font-weight:700; min-height:48px; }
QLabel#section { font-size:20px; font-weight:700; }
QMessageBox { background:{bg}; }
QComboBox#triCritere { border:1px solid {ac}; color:{acTx}; font-weight:600; padding:7px 12px; }
QComboBox#triCritere::drop-down { border:none; width:22px; }
QComboBox#triCritere QAbstractItemView { background:{card}; border:1px solid {bd}; color:{tx};
                                         selection-background-color:{acBg}; selection-color:{acTx}; }
QPushButton#triOrdre { background:{acBg}; border:1px solid {ac}; color:{acTx}; font-weight:700; }
QPushButton#triOrdre:checked { background:{ac}; color:{onAc}; }
QPushButton#triOrdre:hover { border-color:{ac}; }
QScrollBar:horizontal { height:8px; background:{card}; }
QScrollBar::handle:horizontal { background:{bd}; border-radius:4px; }
QScrollBar:vertical { width:8px; background:{card}; }
QScrollBar::handle:vertical { background:{bd}; border-radius:4px; }
)");
    for (const auto &c : couleurs) s.replace(QLatin1String(c[0]), QLatin1String(dark ? c[1] : c[2]));
    return s;
}

// ══════════════════════════════════════════════════════════════════
//  EmployeeModel
// ══════════════════════════════════════════════════════════════════
EmployeeModel::EmployeeModel(QObject* parent) : QAbstractTableModel(parent) {}

int EmployeeModel::rowCount   (const QModelIndex& parent) const { return parent.isValid() ? 0 : m_data.size(); }
int EmployeeModel::columnCount(const QModelIndex& parent) const { return parent.isValid() ? 0 : 10; }

QVariant EmployeeModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid()) return {};
    const Employee& e = m_data.at(index.row());
    if (role == IdRole) return e.id_emp;
    if (role == SortRole) {
        // Valeurs brutes pour un tri correct (nombres et dates, pas du texte)
        switch (index.column()) {
        case 0: { bool ok = false; const int n = e.id_emp.trimmed().toInt(&ok);
                  return ok ? QVariant(n) : QVariant(e.id_emp); }
        case 5: return QDate::fromString(e.date_embauche, "dd/MM/yyyy");
        case 6: return e.salaire;
        default: return data(index, Qt::DisplayRole).toString().toLower();
        }
    }
    if (role != Qt::DisplayRole) return {};

    switch (index.column()) {
    case 0: return e.id_emp;
    case 1: return e.nom;
    case 2: return e.prenom;
    case 3: return e.email;
    case 4: return e.telephone;
    case 5: return e.date_embauche;
    case 6: return e.salaire > 0 ? QString::number(e.salaire, 'f', 2) + " DT" : QString();
    case 7: return e.poste;
    case 8: return e.statut;
    case 9: return QString();
    default: return {};
    }
}

QVariant EmployeeModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    static const QStringList headers = {
        "ID", "Nom", "Prénom", "Email", "Téléphone", "Date embauche",
        "Salaire", "Poste", "Statut", "Actions"
    };
    if (orientation == Qt::Horizontal && role == Qt::DisplayRole)
        return headers.value(section);
    return {};
}

int EmployeeModel::rowOf(const QString& id) const
{
    for (int i = 0; i < m_data.size(); ++i)
        if (m_data[i].id_emp == id) return i;
    return -1;
}

QString EmployeeModel::nextId()
{
    return QString("EMP%1").arg(m_next++, 3, 10, QChar('0'));
}

void EmployeeModel::insertAt(int row, const Employee& e)
{
    row = qBound(0, row, m_data.size());
    beginInsertRows({}, row, row);
    m_data.insert(row, e);
    endInsertRows();
    emit changed();
}

void EmployeeModel::removeAt(int row)
{
    if (row < 0 || row >= m_data.size()) return;
    beginRemoveRows({}, row, row);
    m_data.removeAt(row);
    endRemoveRows();
    emit changed();
}

void EmployeeModel::replace(int row, const Employee& e)
{
    if (row < 0 || row >= m_data.size()) return;
    m_data[row] = e;
    emit dataChanged(index(row, 0), index(row, columnCount() - 1));
    emit changed();
}

// ──────────────────────────────────────────────────────────────────
void EmployeeModel::loadFromDatabase()
{
    QSqlDatabase db = QSqlDatabase::database("devena_conn");
    if (!db.isOpen()) {
        QMessageBox::warning(nullptr, "Base de données",
            "Connexion Oracle non disponible.\nChargement des données de démonstration.");
        loadSampleData();
        return;
    }

    QSqlQuery q(db);
    if (!q.exec("SELECT ID_EMPLOYE, NOM, PRENOM, MOT_DE_PASSE, POSTE, EMAIL, TELEPHONE, "
                "TO_CHAR(DATE_EMBAUCHE, 'DD/MM/YYYY') AS DATE_EMB, SALAIRE "
                "FROM EMPLOYES ORDER BY NOM")) {
        QMessageBox::warning(nullptr, "Erreur SQL",
            "Impossible de charger les employés :\n" + q.lastError().text());
        loadSampleData();
        return;
    }

    beginResetModel();
    m_data.clear();
    while (q.next()) {
        Employee e;
        e.id_emp       = q.value("ID_EMPLOYE").toString();
        e.nom          = q.value("NOM").toString();
        e.prenom       = q.value("PRENOM").toString();
        e.mot_de_passe = q.value("MOT_DE_PASSE").toString();
        e.poste        = q.value("POSTE").toString();
        e.email        = q.value("EMAIL").toString();
        e.telephone    = q.value("TELEPHONE").toString();
        e.date_embauche= q.value("DATE_EMB").toString();
        e.salaire      = q.value("SALAIRE").toDouble();
        // Champs non stockes dans Oracle
        e.photo_profil = "";
        e.statut       = "Actif";
        m_data.append(e);
    }
    endResetModel();
    emit changed();
}

// ──────────────────────────────────────────────────────────────────
void EmployeeModel::loadSampleData()
{
    beginResetModel();
    m_data.clear();
    const QList<Employee> samples = {
        {"EMP001", "Ben Ali",   "Yassine", "yassine.benali@esprit.tn",  "+216 20 111 111", "12/09/2025", 1800, "EV01", "123456", "", "Actif"},
        {"EMP002", "Trabelsi",  "Aya",     "aya.trabelsi@esprit.tn",    "+216 21 222 222", "18/09/2025", 1450, "EV02", "123456", "", "Actif"},
        {"EMP003", "Sassi",     "Omar",    "omar.sassi@esprit.tn",      "+216 22 333 333", "01/10/2025", 1500, "EV02", "123456", "", "Actif"},
        {"EMP004", "Kacem",     "Salma",   "salma.kacem@esprit.tn",     "+216 23 444 444", "14/10/2025", 1750, "EV01", "123456", "", "Inactif"},
        {"EMP005", "Jaziri",    "Mohamed", "mohamed.jaziri@esprit.tn",  "+216 24 555 555", "20/10/2025", 1450, "EV03", "123456", "", "Actif"}
    };
    m_data = samples;
    endResetModel();
    emit changed();
}

// ══════════════════════════════════════════════════════════════════
//  Undo commands (unchanged logic, still work after DB reloads)
// ══════════════════════════════════════════════════════════════════
AddEmployeeCmd::AddEmployeeCmd(EmployeeModel* model, const Employee& employee)
    : m_model(model), m_employee(employee), m_row(model->rowCount())
{
    setText(QObject::tr("Ajouter %1 %2").arg(employee.prenom, employee.nom));
}
void AddEmployeeCmd::redo() { m_model->insertAt(m_row, m_employee); }
void AddEmployeeCmd::undo() { m_model->removeAt(m_model->rowOf(m_employee.id_emp)); }

DeleteEmployeeCmd::DeleteEmployeeCmd(EmployeeModel* model, const Employee& employee)
    : m_model(model), m_employee(employee), m_row(model->rowOf(employee.id_emp))
{
    setText(QObject::tr("Supprimer %1 %2").arg(employee.prenom, employee.nom));
}
void DeleteEmployeeCmd::redo() { m_model->removeAt(m_model->rowOf(m_employee.id_emp)); }
void DeleteEmployeeCmd::undo() { m_model->insertAt(m_row, m_employee); }

EditEmployeeCmd::EditEmployeeCmd(EmployeeModel* model, const Employee& oldEmployee,
                                 const Employee& newEmployee)
    : m_model(model), m_oldEmployee(oldEmployee), m_newEmployee(newEmployee)
{
    setText(QObject::tr("Modifier %1 %2").arg(oldEmployee.prenom, oldEmployee.nom));
}
void EditEmployeeCmd::redo() { m_model->replace(m_model->rowOf(m_newEmployee.id_emp), m_newEmployee); }
void EditEmployeeCmd::undo() { m_model->replace(m_model->rowOf(m_oldEmployee.id_emp), m_oldEmployee); }

// ══════════════════════════════════════════════════════════════════
//  ActionsDelegate
// ══════════════════════════════════════════════════════════════════
QRect ActionsDelegate::buttonRect(const QRect& cell, int index)
{
    return QRect(cell.left() + 6 + index * 34, cell.center().y() - 13, 28, 26);
}

void ActionsDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option,
                            const QModelIndex& index) const
{
    QStyleOptionViewItem opt(option);
    initStyleOption(&opt, index);
    opt.text.clear();
    QApplication::style()->drawControl(QStyle::CE_ItemViewItem, &opt, painter, opt.widget);

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    const char* glyphs[] = {"👁", "✏", "📄", "🗑"};
    for (int i = 0; i < 4; ++i) {
        QRect r = buttonRect(option.rect, i);
        painter->drawText(r, Qt::AlignCenter, QString::fromUtf8(glyphs[i]));
    }
    painter->restore();
}

bool ActionsDelegate::editorEvent(QEvent* event, QAbstractItemModel*,
                                  const QStyleOptionViewItem& option,
                                  const QModelIndex& index)
{
    if (event->type() != QEvent::MouseButtonRelease) return false;
    const auto* mouse = static_cast<QMouseEvent*>(event);
    const QString id = index.data(EmployeeModel::IdRole).toString();
    if      (buttonRect(option.rect, 0).contains(mouse->pos())) emit viewClicked(id);
    else if (buttonRect(option.rect, 1).contains(mouse->pos())) emit editClicked(id);
    else if (buttonRect(option.rect, 2).contains(mouse->pos())) emit pdfClicked(id);
    else if (buttonRect(option.rect, 3).contains(mouse->pos())) emit deleteClicked(id);
    return true;
}

// ══════════════════════════════════════════════════════════════════
//  StatusDelegate
// ══════════════════════════════════════════════════════════════════
void StatusDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option,
                           const QModelIndex& index) const
{
    QStyleOptionViewItem opt(option);
    initStyleOption(&opt, index);
    opt.text.clear();
    QApplication::style()->drawControl(QStyle::CE_ItemViewItem, &opt, painter, opt.widget);

    const QString status = index.data().toString();
    QRect r = option.rect.adjusted(8, 9, -8, -9);
    const bool active = status.compare("Actif", Qt::CaseInsensitive) == 0;
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setPen(Qt::NoPen);
    if (Theme::dark) {
        painter->setBrush(QColor(active ? "#123d30" : "#3a2530"));
        painter->drawRoundedRect(r, 10, 10);
        painter->setPen(QColor(active ? "#4ade80" : "#fb7185"));
    } else {
        painter->setBrush(QColor(active ? "#DDF3E6" : "#FBE3E7"));
        painter->drawRoundedRect(r, 10, 10);
        painter->setPen(QColor(active ? "#1E8E4E" : "#C2364F"));
    }
    painter->drawText(r, Qt::AlignCenter, status);
    painter->restore();
}

QSize StatusDelegate::sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    return QStyledItemDelegate::sizeHint(option, index) + QSize(0, 10);
}

// ══════════════════════════════════════════════════════════════════
//  EmployeeProfileDialog
// ══════════════════════════════════════════════════════════════════
EmployeeProfileDialog::EmployeeProfileDialog(const Employee& e, QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle("Profil de l'employé");
    setMinimumWidth(430);
    auto* v = new QVBoxLayout(this);
    v->setSpacing(8);

    auto* avatar = new QLabel;
    avatar->setObjectName("avatar");
    avatar->setFixedSize(80, 80);
    avatar->setAlignment(Qt::AlignCenter);
    if (!e.photo_profil.isEmpty() && QFileInfo::exists(e.photo_profil)) {
        QPixmap pix(e.photo_profil);
        avatar->setPixmap(pix.scaled(80, 80, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation));
    } else {
        avatar->setText((e.prenom.left(1) + e.nom.left(1)).toUpper());
    }
    v->addWidget(avatar, 0, Qt::AlignHCenter);

    auto* name = new QLabel(e.prenom + " " + e.nom);
    name->setObjectName("title");
    v->addWidget(name, 0, Qt::AlignHCenter);
    auto* id = new QLabel(e.id_emp);
    id->setObjectName("sub");
    v->addWidget(id, 0, Qt::AlignHCenter);

    auto* form = new QFormLayout;
    form->addRow("Email",         new QLabel(e.email.isEmpty()        ? "(non renseigné)" : e.email));
    form->addRow("Téléphone",     new QLabel(e.telephone.isEmpty()    ? "(non renseigné)" : e.telephone));
    form->addRow("Date embauche", new QLabel(e.date_embauche.isEmpty()? "(non renseigné)" : e.date_embauche));
    form->addRow("Salaire",       new QLabel(e.salaire > 0 ? QString::number(e.salaire, 'f', 2) + " DT" : "(non renseigné)"));
    form->addRow("Poste",         new QLabel(e.poste));
    form->addRow("Statut",        new QLabel(e.statut));
    v->addSpacing(8);
    v->addLayout(form);

    auto* close = new QPushButton("Fermer");
    connect(close, &QPushButton::clicked, this, &QDialog::accept);
    v->addSpacing(8);
    v->addWidget(close);
}

// ══════════════════════════════════════════════════════════════════
//  EmployeeFormDialog
// ══════════════════════════════════════════════════════════════════
EmployeeFormDialog::EmployeeFormDialog(QWidget* parent, const Employee* e,
                                       const QString& suggestedId)
    : QDialog(parent)
{
    setWindowTitle(e ? "Modifier un employé" : "Ajouter un employé");
    setMinimumWidth(520);

    // ── ID field (editable when adding, read-only when editing) ──
    m_id        = new QLineEdit;
    m_id->setPlaceholderText("ex: 009");
    if (e) {
        m_id->setText(e->id_emp);
        m_id->setReadOnly(true);
        m_id->setStyleSheet("color:#8FA9C3;");   // greyed out
    } else {
        m_id->setText(suggestedId);
    }

    m_nom       = new QLineEdit;
    m_prenom    = new QLineEdit;
    m_email     = new QLineEdit;
    m_telephone = new QLineEdit;
    m_date      = new QDateEdit(QDate::currentDate());
    m_date->setCalendarPopup(true);
    m_date->setDisplayFormat("dd/MM/yyyy");
    m_salaire   = new QDoubleSpinBox;
    m_salaire->setRange(0, 99999999);
    m_salaire->setDecimals(2);
    m_salaire->setSuffix(" DT");
    m_poste     = new QComboBox;
    m_poste->addItems({"EV01", "EV02", "EV03", "EV04", "ADMIN"});
    m_password  = new QLineEdit;
    m_password->setEchoMode(QLineEdit::Password);
    m_photo     = new QLineEdit;
    m_photo->setReadOnly(true);
    auto* photoBtn = new QPushButton("Choisir...");
    m_statut    = new QComboBox;
    m_statut->addItems({"Actif", "Inactif"});
    m_error     = new QLabel;
    m_error->setStyleSheet("color:#ef4444;");
    m_error->setWordWrap(true);

    // Le formulaire affiche les attributs de la table EMPLOYES :
    //   ID_EMPLOYE, NOM, PRENOM, MOT_DE_PASSE, POSTE, EMAIL, TELEPHONE, DATE_EMBAUCHE, SALAIRE
    m_email->setPlaceholderText("prenom.nom@esprit.tn");
    m_telephone->setPlaceholderText("ex: 20 123 456");
    m_date->setMaximumDate(QDate::currentDate());
    auto* form = new QFormLayout;
    form->setSpacing(10);
    form->addRow("ID Employé *",      m_id);
    form->addRow("Nom *",             m_nom);
    form->addRow("Prénom *",          m_prenom);
    form->addRow("Mot de passe *",    m_password);
    form->addRow("Poste *",           m_poste);
    form->addRow("Email",             m_email);
    form->addRow("Téléphone",         m_telephone);
    form->addRow("Date d'embauche *", m_date);
    form->addRow("Salaire",           m_salaire);

    // Photo et statut n'existent pas dans la base : caches, gardes en memoire
    // pour que le reste du module (fiche, PDF) continue de fonctionner.
    for (QWidget* cache : {static_cast<QWidget*>(m_photo), static_cast<QWidget*>(photoBtn),
                           static_cast<QWidget*>(m_statut)}) {
        cache->setParent(this);
        cache->hide();
    }

    auto* bb = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(bb,       &QDialogButtonBox::accepted, this, [this] { validate(); });
    connect(bb,       &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(photoBtn, &QPushButton::clicked,       this, &EmployeeFormDialog::choosePhoto);

    auto* v = new QVBoxLayout(this);
    v->addLayout(form);
    v->addWidget(m_error);
    v->addWidget(bb);

    if (e) {
        m_nom->setText(e->nom);
        m_prenom->setText(e->prenom);
        m_email->setText(e->email);
        m_telephone->setText(e->telephone);
        const QDate d = QDate::fromString(e->date_embauche, "dd/MM/yyyy");
        if (d.isValid()) m_date->setDate(d);
        m_salaire->setValue(e->salaire);
        m_poste->setCurrentText(e->poste);
        m_password->setText(e->mot_de_passe);
        m_photo->setText(e->photo_profil);
        m_statut->setCurrentText(e->statut);
    }
}

Employee EmployeeFormDialog::result() const
{
    Employee e;
    e.id_emp        = m_id->text().trimmed();
    e.nom           = m_nom->text().trimmed();
    e.prenom        = m_prenom->text().trimmed();
    e.email         = m_email->text().trimmed();
    e.telephone     = m_telephone->text().trimmed();
    e.date_embauche = m_date->date().toString("dd/MM/yyyy");
    e.salaire       = m_salaire->value();
    e.poste         = m_poste->currentText();
    e.mot_de_passe  = m_password->text();
    e.photo_profil  = m_photo->text().trimmed();
    e.statut        = m_statut->currentText();
    return e;
}

void EmployeeFormDialog::choosePhoto()
{
    const QString file = QFileDialog::getOpenFileName(
        this, "Choisir une photo", QString(),
        "Images (*.png *.jpg *.jpeg *.bmp *.webp)");
    if (!file.isEmpty()) m_photo->setText(file);
}

void EmployeeFormDialog::validate()
{
    if (m_id->text().trimmed().isEmpty()) {
        m_error->setText("L'ID employé est obligatoire (ex: 009).");
        return;
    }
    if (m_nom->text().trimmed().isEmpty() || m_prenom->text().trimmed().isEmpty()) {
        m_error->setText("Le nom et le prénom sont obligatoires.");
        return;
    }
    if (m_password->text().isEmpty()) {
        m_error->setText("Le mot de passe est obligatoire.");
        return;
    }
    const QString email = m_email->text().trimmed();
    static const QRegularExpression reEmail("^[A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\\.[A-Za-z]{2,}$");
    if (!email.isEmpty() && !reEmail.match(email).hasMatch()) {
        m_error->setText("Adresse email invalide (ex: prenom.nom@esprit.tn).");
        return;
    }
    QString tel = m_telephone->text();
    tel.remove(' ').remove('-').remove('.');
    static const QRegularExpression reTel("^(\\+216)?[2-9][0-9]{7}$");
    if (!tel.isEmpty() && !reTel.match(tel).hasMatch()) {
        m_error->setText("Téléphone invalide : 8 chiffres, éventuellement précédés de +216.");
        return;
    }
    if (m_date->date() > QDate::currentDate()) {
        m_error->setText("La date d'embauche ne peut pas être dans le futur.");
        return;
    }
    accept();
}

// ══════════════════════════════════════════════════════════════════
//  Statistiques : 4 cartes (meme style que l'organigramme des equipes)
//  Les donnees sont passees par les proprietes "counts" (QVariantMap) et "dark".
// ══════════════════════════════════════════════════════════════════
namespace {
class EmployeeStatsPanel : public QWidget {
public:
    explicit EmployeeStatsPanel(QWidget *parent = nullptr) : QWidget(parent) {
        setMinimumHeight(215);
        setMaximumHeight(235);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    }
protected:
    struct Pal { QColor card, border, text, muted, accent, track, purple, grey; };
    Pal pal() const {
        const bool dark = property("dark").toBool();
        Pal c;
        c.card   = QColor(dark ? "#0d1826" : "#F7F9FC");
        c.border = QColor(dark ? "#1b344b" : "#D6DFE8");
        c.text   = QColor(dark ? "#e2e8f0" : "#1F2D3D");
        c.muted  = QColor(dark ? "#94a3b8" : "#5E6E82");
        c.accent = QColor(dark ? "#1dd9ee" : "#14B8CC");
        c.track  = QColor(dark ? "#1e3348" : "#E1E8EF");
        c.purple = QColor(dark ? "#a78bfa" : "#9F8CF0");
        c.grey   = QColor(dark ? "#475569" : "#A7B4C2");
        return c;
    }
    int n(const char *k) const { return property("counts").toMap().value(k).toInt(); }
    // Texte en couleur : un peu plus fonce en mode clair pour rester lisible sans eblouir
    QColor txt(const QColor &col) const { return property("dark").toBool() ? col : col.darker(140); }

    void card(QPainter &p, const QRectF &r, const QString &title, const Pal &c) {
        p.setPen(QPen(c.border, 1));
        p.setBrush(c.card);
        p.drawRoundedRect(r, 10, 10);
        QFont f = font(); f.setPixelSize(12); f.setBold(true); f.setLetterSpacing(QFont::AbsoluteSpacing, 0.6);
        p.setFont(f);
        p.setPen(txt(c.accent));
        p.drawText(QRectF(r.left()+16, r.top()+10, r.width()-32, 20), Qt::AlignLeft|Qt::AlignVCenter, title);
        p.setPen(QPen(c.border, 1));
        p.drawLine(QPointF(r.left()+16, r.top()+36), QPointF(r.right()-16, r.top()+36));
    }
    void bar(QPainter &p, const QRectF &r, qreal y, const QString &label, int value, int maxv, const QColor &col, const Pal &c) {
        QFont f = font(); f.setPixelSize(11); f.setBold(false); p.setFont(f);
        p.setPen(c.text);
        const qreal lx = r.left()+16;
        p.drawText(QRectF(lx, y, 78, 18), Qt::AlignLeft|Qt::AlignVCenter, label);
        const QRectF track(lx+80, y+5, r.width()-32-80-30, 8);
        p.setPen(Qt::NoPen);
        p.setBrush(c.track);
        p.drawRoundedRect(track, 4, 4);
        if (value > 0 && maxv > 0) {
            QRectF fill = track;
            fill.setWidth(qMax<qreal>(8, track.width()*value/qreal(maxv)));
            p.setBrush(col);
            p.drawRoundedRect(fill, 4, 4);
        }
        QFont fb = font(); fb.setPixelSize(12); fb.setBold(true); p.setFont(fb);
        p.setPen(txt(col));
        p.drawText(QRectF(r.right()-16-28, y, 28, 18), Qt::AlignRight|Qt::AlignVCenter, QString::number(value));
    }
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        const Pal c = pal();
        const int total = n("TOTAL"), admin = n("ADMIN"), other = n("OTHER");
        const int ev01 = n("EV01"), ev02 = n("EV02"), ev03 = n("EV03"), ev04 = n("EV04");
        const int jurys = ev01 + ev02 + ev03 + ev04;

        const qreal gap = 14, w = (width() - 3*gap - 2) / 4.0, h = height() - 2;
        QRectF r[4];
        for (int i = 0; i < 4; ++i) r[i] = QRectF(1 + i*(w+gap), 1, w, h);

        // 1. Employes
        card(p, r[0], "EMPLOYÉS", c);
        QFont big = font(); big.setPixelSize(38); big.setBold(true); p.setFont(big);
        p.setPen(txt(c.accent));
        p.drawText(QRectF(r[0].left(), r[0].top()+46, r[0].width(), 56), Qt::AlignCenter, QString::number(total));
        const int mx1 = qMax(1, qMax(admin, jurys));
        bar(p, r[0], r[0].top()+118, "Admins", admin, mx1, c.purple, c);
        bar(p, r[0], r[0].top()+150, "Jurys", jurys, mx1, c.accent, c);

        // 2. Repartition par poste
        card(p, r[1], "RÉPARTITION PAR POSTE", c);
        const int mx2 = qMax(1, qMax(qMax(admin, ev01), qMax(qMax(ev02, ev03), ev04)));
        bar(p, r[1], r[1].top()+46,  "Admin",     admin, mx2, c.purple, c);
        bar(p, r[1], r[1].top()+81,  "Jury IA",   ev01,  mx2, c.accent, c);
        bar(p, r[1], r[1].top()+116, "Jury Web",  ev02,  mx2, c.accent, c);
        bar(p, r[1], r[1].top()+151, "Jury IoT",  ev03,  mx2, c.accent, c);
        bar(p, r[1], r[1].top()+186, "Jury Sécu", ev04,  mx2, c.accent, c);

        // 3. Droits d'acces
        card(p, r[2], "DROITS D'ACCÈS", c);
        const int mx3 = qMax(1, qMax(admin, qMax(jurys, other)));
        bar(p, r[2], r[2].top()+52,  "Complet",     admin, mx3, c.purple, c);
        bar(p, r[2], r[2].top()+92,  "Évaluations", jurys, mx3, c.accent, c);
        bar(p, r[2], r[2].top()+132, "Aucun",       other, mx3, c.grey,   c);
        QFont nf = font(); nf.setPixelSize(10); p.setFont(nf); p.setPen(c.muted);
        p.drawText(QRectF(r[2].left()+16, r[2].top()+160, r[2].width()-32, 40), Qt::AlignLeft|Qt::TextWordWrap,
                   "Complet : tous les modules\nÉvaluations : lecture ailleurs");

        // 4. Repartition par role (donut)
        card(p, r[3], "RÉPARTITION PAR RÔLE", c);
        const qreal d = qMin<qreal>(r[3].height()-70, r[3].width()*0.5);
        const QRectF ring(r[3].left()+18, r[3].top()+52, d, d);
        const qreal th = 14;
        const QRectF arc = ring.adjusted(th/2, th/2, -th/2, -th/2);
        const int sum = admin + jurys + other;
        p.setBrush(Qt::NoBrush);
        if (sum == 0) {
            p.setPen(QPen(c.track, th, Qt::SolidLine, Qt::FlatCap));
            p.drawEllipse(arc);
        } else {
            qreal start = 90*16;
            const struct { int v; QColor col; } seg[3] = {{jurys, c.accent}, {admin, c.purple}, {other, c.grey}};
            for (const auto &sg : seg) {
                if (sg.v <= 0) continue;
                const qreal span = -360.0*16*sg.v/sum;
                p.setPen(QPen(sg.col, th, Qt::SolidLine, Qt::FlatCap));
                p.drawArc(arc, int(start), int(span));
                start += span;
            }
        }
        QFont cf = font(); cf.setPixelSize(18); cf.setBold(true); p.setFont(cf);
        p.setPen(c.text);
        p.drawText(ring, Qt::AlignCenter, QString::number(total));
        QFont lf = font(); lf.setPixelSize(11); p.setFont(lf);
        const qreal lx = ring.right() + 14;
        qreal ly = r[3].top() + 62;
        const struct { QString t; QColor col; } leg[3] = {
            {QString("Jurys : %1").arg(jurys), c.accent}, {QString("Admins : %1").arg(admin), c.purple},
            {QString("Autres : %1").arg(other), c.grey}};
        for (const auto &l : leg) {
            p.setPen(Qt::NoPen); p.setBrush(l.col);
            p.drawEllipse(QPointF(lx, ly+9), 3.5, 3.5);
            p.setPen(txt(l.col));
            p.drawText(QRectF(lx+9, ly, r[3].right()-lx-12, 18), Qt::AlignLeft|Qt::AlignVCenter, l.t);
            ly += 22;
        }
    }
};
} // namespace

// ══════════════════════════════════════════════════════════════════
//  EmployeWindow
// ══════════════════════════════════════════════════════════════════
EmployeWindow::EmployeWindow(QWidget* parent) : QMainWindow(parent)
{
    setWindowTitle("Devena - Employés");
    resize(1450, 820);
    setMinimumSize(1120, 650);

    m_model = new EmployeeModel(this);
    m_proxy = new QSortFilterProxyModel(this);
    m_proxy->setSourceModel(m_model);
    m_proxy->setFilterCaseSensitivity(Qt::CaseInsensitive);
    m_proxy->setFilterKeyColumn(-1);
    m_proxy->setSortRole(EmployeeModel::SortRole);   // tri numerique (ID, salaire) et par date
    m_stack = new QUndoStack(this);

    // Load from Oracle; falls back to demo data automatically on failure
    m_model->loadFromDatabase();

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
    v->setSpacing(12);

    auto* head = new QHBoxLayout;
    auto* titles = new QVBoxLayout;
    auto* title = new QLabel("Employés");
    title->setObjectName("title");
    auto* sub = new QLabel("Gérez les employés du hackathon");
    sub->setObjectName("sub");
    titles->addWidget(title);
    titles->addWidget(sub);
    head->addLayout(titles);
    head->addStretch();

    m_themeBtn = new QPushButton("🌙 Mode sombre");
    auto* pdfBtn = new QPushButton("Exporter en PDF");
    auto* addBtn = new QPushButton("+ Ajouter un employé");
    addBtn->setObjectName("primary");
    head->addWidget(m_themeBtn);
    head->addWidget(pdfBtn);
    head->addWidget(addBtn);
    v->addLayout(head);

    auto* bar = new QHBoxLayout;
    m_search = new QLineEdit;
    m_search->setPlaceholderText("Rechercher : nom, prénom, ID, poste...");
    m_search->setClearButtonEnabled(true);
    auto* undoBtn = new QPushButton("↶ Annuler (Ctrl+Z)");

    // Tri : critere + ordre (les clics sur les en-tetes du tableau restent possibles)
    auto* triLabel = new QLabel("Trier par");
    triLabel->setObjectName("sub");
    auto* triCritere = new QComboBox;
    triCritere->setObjectName("triCritere");
    triCritere->setCursor(Qt::PointingHandCursor);
    triCritere->setMinimumWidth(170);
    triCritere->addItem("Nom",             1);
    triCritere->addItem("Prénom",          2);
    triCritere->addItem("ID",              0);
    triCritere->addItem("Salaire",         6);
    triCritere->addItem("Date d'embauche", 5);
    triCritere->addItem("Poste",           7);
    auto* triOrdre = new QPushButton;
    triOrdre->setObjectName("triOrdre");
    triOrdre->setCheckable(true);                 // coche = decroissant
    triOrdre->setCursor(Qt::PointingHandCursor);
    triOrdre->setMinimumWidth(150);
    triOrdre->setToolTip("Inverser l'ordre du tri");

    bar->addWidget(m_search, 1);
    bar->addSpacing(8);
    bar->addWidget(triLabel);
    bar->addWidget(triCritere);
    bar->addWidget(triOrdre);
    bar->addSpacing(8);
    bar->addWidget(undoBtn);
    v->addLayout(bar);

    m_view = new QTableView;
    m_view->setModel(m_proxy);
    m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->setSelectionMode(QAbstractItemView::SingleSelection);
    m_view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_view->setShowGrid(false);
    m_view->setSortingEnabled(true);
    m_view->setWordWrap(false);
    m_view->verticalHeader()->hide();
    m_view->verticalHeader()->setDefaultSectionSize(48);
    m_view->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_view->horizontalHeader()->setStretchLastSection(false);
    m_view->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    m_view->horizontalHeader()->setSectionResizeMode(9, QHeaderView::Fixed);
    m_view->setColumnWidth(0, 78);
    m_view->setColumnWidth(1, 105);
    m_view->setColumnWidth(2, 105);
    m_view->setColumnWidth(4, 115);
    m_view->setColumnWidth(5, 105);
    m_view->setColumnWidth(6, 105);
    m_view->setColumnWidth(7, 125);
    m_view->setColumnWidth(8, 95);
    m_view->setColumnWidth(9, 154);
    m_view->sortByColumn(1, Qt::AscendingOrder);

    // Branchement du tri
    auto majBoutonOrdre = [triOrdre] {
        triOrdre->setText(triOrdre->isChecked() ? "↓  Décroissant" : "↑  Croissant");
    };
    majBoutonOrdre();
    auto appliquerTri = [this, triCritere, triOrdre, majBoutonOrdre] {
        majBoutonOrdre();
        m_view->sortByColumn(triCritere->currentData().toInt(),
                             triOrdre->isChecked() ? Qt::DescendingOrder : Qt::AscendingOrder);
    };
    connect(triCritere, &QComboBox::currentIndexChanged, this, appliquerTri);
    connect(triOrdre,   &QPushButton::toggled,           this, appliquerTri);
    // Clic sur un en-tete : le menu et le bouton suivent
    connect(m_view->horizontalHeader(), &QHeaderView::sortIndicatorChanged, this,
            [triCritere, triOrdre, majBoutonOrdre](int colonne, Qt::SortOrder ordre) {
        const int i = triCritere->findData(colonne);
        if (i >= 0) { QSignalBlocker b(triCritere); triCritere->setCurrentIndex(i); }
        { QSignalBlocker b(triOrdre); triOrdre->setChecked(ordre == Qt::DescendingOrder); }
        majBoutonOrdre();
    });

    auto* statusDelegate  = new StatusDelegate(m_view);
    auto* actionsDelegate = new ActionsDelegate(m_view);
    m_view->setItemDelegateForColumn(8, statusDelegate);
    m_view->setItemDelegateForColumn(9, actionsDelegate);
    v->addWidget(m_view, 1);

    auto *trendTitle = new QLabel("Organigramme des employés");
    trendTitle->setObjectName("section");
    v->addWidget(trendTitle);
    m_stats = new EmployeeStatsPanel;
    v->addWidget(m_stats, 0);

    auto* kpis = new QHBoxLayout;
    m_kTotal    = addKpi(kpis, "Total employés");
    m_kActive   = addKpi(kpis, "Jury IA (EV01)");
    m_kInactive = addKpi(kpis, "Jury Web (EV02)");
    m_kAdmins   = addKpi(kpis, "IoT + Sécu (EV03/04)");
    v->addLayout(kpis);

    QAction* undoAct = m_stack->createUndoAction(this, "Annuler");
    undoAct->setShortcut(QKeySequence::Undo);
    QAction* redoAct = m_stack->createRedoAction(this, "Rétablir");
    redoAct->setShortcut(QKeySequence::Redo);
    addAction(undoAct);
    addAction(redoAct);

    connect(undoBtn,   &QPushButton::clicked,    m_stack, &QUndoStack::undo);
    connect(m_search,  &QLineEdit::textChanged,  m_proxy, &QSortFilterProxyModel::setFilterFixedString);
    connect(addBtn,    &QPushButton::clicked,    this,    &EmployeWindow::onAdd);
    connect(pdfBtn,    &QPushButton::clicked,    this,    &EmployeWindow::exportPdf);
    connect(m_themeBtn,&QPushButton::clicked,    this,    &EmployeWindow::toggleTheme);
    connect(m_model,   &EmployeeModel::changed,  this,    &EmployeWindow::refreshKpis);

    connect(m_view, &QTableView::clicked, this, [this](const QModelIndex& index) {
        if (index.column() < 9)
            onView(index.data(EmployeeModel::IdRole).toString());
    });
    connect(actionsDelegate, &ActionsDelegate::viewClicked,   this, &EmployeWindow::onView,   Qt::QueuedConnection);
    connect(actionsDelegate, &ActionsDelegate::editClicked,   this, &EmployeWindow::onEdit,   Qt::QueuedConnection);
    connect(actionsDelegate, &ActionsDelegate::deleteClicked, this, &EmployeWindow::onDelete, Qt::QueuedConnection);
    connect(actionsDelegate, &ActionsDelegate::pdfClicked,    this, &EmployeWindow::exportFichePdf, Qt::QueuedConnection);

    applyTheme(true);
    refreshKpis();
}

// ──────────────────────────────────────────────────────────────────
QLabel* EmployeWindow::addKpi(QHBoxLayout* layout, const QString& title)
{
    auto* card  = new QFrame;
    card->setObjectName("kpi");
    auto* l     = new QVBoxLayout(card);
    auto* t     = new QLabel(title);
    t->setObjectName("kpiTitle");
    auto* value = new QLabel("0");
    value->setObjectName("kpiVal");
    l->addWidget(t);
    l->addWidget(value);
    layout->addWidget(card);
    return value;
}

// ──────────────────────────────────────────────────────────────────
//  CRUD — Oracle-backed operations
// ──────────────────────────────────────────────────────────────────
// Email, telephone, date d'embauche et salaire : NULL en base quand ils sont vides
static void bindChampsOptionnels(QSqlQuery& q, const Employee& e)
{
    const QVariant texteNul{QMetaType::fromType<QString>()};
    const QVariant nombreNul{QMetaType::fromType<double>()};
    q.bindValue(":email",   e.email.isEmpty()     ? texteNul  : QVariant(e.email));
    q.bindValue(":tel",     e.telephone.isEmpty() ? texteNul  : QVariant(e.telephone));
    q.bindValue(":dateemb", e.date_embauche.isEmpty() ? texteNul : QVariant(e.date_embauche));
    q.bindValue(":salaire", e.salaire > 0         ? QVariant(e.salaire) : nombreNul);
}

void EmployeWindow::onAdd()
{
    // Suggest next Oracle-style ID ("009", "010", ...)
    QString suggestedId = "009";
    QSqlDatabase db = QSqlDatabase::database("devena_conn");
    if (db.isOpen()) {
        QSqlQuery q(db);
        if (q.exec("SELECT MAX(TO_NUMBER(TRIM(ID_EMPLOYE))) FROM EMPLOYES "
                   "WHERE REGEXP_LIKE(TRIM(ID_EMPLOYE), '^[0-9]+$')") && q.next()) {
            int maxId = q.value(0).toInt();
            suggestedId = QString("%1").arg(maxId + 1, 3, 10, QChar('0'));
        }
    }

    EmployeeFormDialog dialog(this, nullptr, suggestedId);
    if (dialog.exec() != QDialog::Accepted) return;

    Employee e = dialog.result();   // ID comes from the form's m_id field

    if (db.isOpen()) {
        QSqlQuery ins(db);
        ins.prepare("INSERT INTO EMPLOYES (ID_EMPLOYE, NOM, PRENOM, MOT_DE_PASSE, POSTE, "
                    "EMAIL, TELEPHONE, DATE_EMBAUCHE, SALAIRE) "
                    "VALUES (:id, :nom, :prenom, :pwd, :poste, "
                    ":email, :tel, TO_DATE(:dateemb, 'DD/MM/YYYY'), :salaire)");
        ins.bindValue(":id",     e.id_emp);
        ins.bindValue(":nom",    e.nom);
        ins.bindValue(":prenom", e.prenom);
        ins.bindValue(":pwd",    e.mot_de_passe);
        ins.bindValue(":poste",  e.poste);
        bindChampsOptionnels(ins, e);

        if (!ins.exec()) {
            QMessageBox::critical(this, "Erreur SQL — INSERT échoué",
                "L'employé n'a PAS été enregistré en base Oracle.\n\n"
                "Raison : " + ins.lastError().text() +
                "\n\nVérifiez que l'ID «" + e.id_emp + "» n'existe pas déjà.");
            return;
        }
        m_model->loadFromDatabase();
        statusBar()->showMessage("✓ Employé «" + e.prenom + " " + e.nom +
                                 "» ajouté en base Oracle (ID: " + e.id_emp + ").", 5000);
    } else {
        // Offline mode — in-memory only, warn the user
        m_stack->push(new AddEmployeeCmd(m_model, e));
        QMessageBox::warning(this, "Mode hors-ligne",
            "Oracle non connecté. L'employé est ajouté localement seulement\n"
            "et sera perdu à la fermeture de l'application.");
    }
}

void EmployeWindow::onEdit(const QString& id)
{
    const int row = m_model->rowOf(id);
    if (row < 0) return;
    const Employee oldEmployee = m_model->at(row);

    EmployeeFormDialog dialog(this, &oldEmployee);
    if (dialog.exec() != QDialog::Accepted) return;

    Employee updated = dialog.result();   // ID stays locked to oldEmployee.id_emp

    QSqlDatabase db = QSqlDatabase::database("devena_conn");
    if (db.isOpen()) {
        QSqlQuery q(db);
        q.prepare("UPDATE EMPLOYES SET NOM=:nom, PRENOM=:prenom, "
                  "MOT_DE_PASSE=:pwd, POSTE=:poste, EMAIL=:email, TELEPHONE=:tel, "
                  "DATE_EMBAUCHE=TO_DATE(:dateemb, 'DD/MM/YYYY'), SALAIRE=:salaire "
                  "WHERE ID_EMPLOYE=:id");
        q.bindValue(":nom",   updated.nom);
        q.bindValue(":prenom",updated.prenom);
        q.bindValue(":pwd",   updated.mot_de_passe);
        q.bindValue(":poste", updated.poste);
        bindChampsOptionnels(q, updated);
        q.bindValue(":id",    updated.id_emp);

        if (!q.exec()) {
            QMessageBox::warning(this, "Erreur SQL",
                "Impossible de modifier l'employé :\n" + q.lastError().text());
            return;
        }
        m_model->loadFromDatabase();
        statusBar()->showMessage("Employé modifié avec succès.", 4000);
    } else {
        m_stack->push(new EditEmployeeCmd(m_model, oldEmployee, updated));
    }
}

void EmployeWindow::onDelete(const QString& id)
{
    const int row = m_model->rowOf(id);
    if (row < 0) return;
    const Employee employee = m_model->at(row);

    if (QMessageBox::question(this, "Supprimer l'employé",
                              "Supprimer " + employee.prenom + " " + employee.nom + " ?",
                              QMessageBox::Yes | QMessageBox::No) != QMessageBox::Yes)
        return;

    QSqlDatabase db = QSqlDatabase::database("devena_conn");
    if (db.isOpen()) {
        QSqlQuery q(db);
        q.prepare("DELETE FROM EMPLOYES WHERE ID_EMPLOYE=:id");
        q.bindValue(":id", id);

        if (!q.exec()) {
            // Handle FK constraint from GERER table gracefully
            const QString errText = q.lastError().text();
            if (errText.contains("ORA-02292") || errText.contains("integrity constraint")) {
                QMessageBox::warning(this, "Contrainte de clé étrangère",
                    "Cet employé est référencé dans la table GERER.\n"
                    "Supprimez d'abord les évaluations associées.");
            } else {
                QMessageBox::warning(this, "Erreur SQL",
                    "Impossible de supprimer l'employé :\n" + errText);
            }
            return;
        }
        // Supprime aussi sa signature faciale (sans erreur si la table n'existe pas encore)
        QSqlQuery visage(db);
        visage.prepare("DELETE FROM VISAGE_EMPLOYE WHERE ID_EMPLOYE = TRIM(:id)");
        visage.bindValue(":id", id);
        visage.exec();
        m_model->loadFromDatabase();
        statusBar()->showMessage("Employé supprimé.", 4000);
    } else {
        m_stack->push(new DeleteEmployeeCmd(m_model, employee));
        statusBar()->showMessage("Employé supprimé. Ctrl+Z pour annuler.", 5000);
    }
}

void EmployeWindow::onView(const QString& id)
{
    const int row = m_model->rowOf(id);
    if (row < 0) return;
    EmployeeProfileDialog(m_model->at(row), this).exec();
}

// ──────────────────────────────────────────────────────────────────
//  KPI — Oracle GROUP BY query
// ──────────────────────────────────────────────────────────────────
void EmployeWindow::refreshKpis()
{
    QSqlDatabase db = QSqlDatabase::database("devena_conn");
    if (db.isOpen()) {
        // Total
        {
            QSqlQuery q(db);
            if (q.exec("SELECT COUNT(*) FROM EMPLOYES") && q.next())
                m_kTotal->setText(q.value(0).toString());
        }
        // Per-poste counts
        int ev01 = 0, ev02 = 0, ev0304 = 0;
        {
            QSqlQuery q(db);
            if (q.exec("SELECT POSTE, COUNT(*) FROM EMPLOYES GROUP BY POSTE")) {
                while (q.next()) {
                    const QString poste = q.value(0).toString();
                    const int     cnt   = q.value(1).toInt();
                    if      (poste == "EV01") ev01   += cnt;
                    else if (poste == "EV02") ev02   += cnt;
                    else if (poste == "EV03" || poste == "EV04") ev0304 += cnt;
                }
            }
        }
        m_kActive  ->setText(QString::number(ev01));
        m_kInactive->setText(QString::number(ev02));
        m_kAdmins  ->setText(QString::number(ev0304));
    } else {
        // Offline: derive from in-memory model
        int total = m_model->rowCount();
        int ev01 = 0, ev02 = 0, ev0304 = 0;
        for (const Employee& e : m_model->all()) {
            if      (e.poste == "EV01") ++ev01;
            else if (e.poste == "EV02") ++ev02;
            else if (e.poste == "EV03" || e.poste == "EV04") ++ev0304;
        }
        m_kTotal   ->setText(QString::number(total));
        m_kActive  ->setText(QString::number(ev01));
        m_kInactive->setText(QString::number(ev02));
        m_kAdmins  ->setText(QString::number(ev0304));
    }

    // Cartes statistiques (a partir des employes charges en memoire)
    if (m_stats) {
        QVariantMap counts;
        int total = 0, admin = 0, other = 0;
        for (const Employee& e : m_model->all()) {
            ++total;
            const QString p = e.poste.trimmed().toUpper();
            if (p == "ADMIN") ++admin;
            else if (p == "EV01" || p == "EV02" || p == "EV03" || p == "EV04")
                counts[p] = counts.value(p).toInt() + 1;
            else ++other;
        }
        counts["TOTAL"] = total; counts["ADMIN"] = admin; counts["OTHER"] = other;
        m_stats->setProperty("counts", counts);
        m_stats->update();
    }
}

// ──────────────────────────────────────────────────────────────────
//  PDF export
// ──────────────────────────────────────────────────────────────────
// Libelle du poste (code POSTE de la base)
static QString libellePoste(const QString& code)
{
    const QString p = code.trimmed().toUpper();
    if (p == "ADMIN") return "Administrateur";
    if (p == "EV01")  return "Jury IA";
    if (p == "EV02")  return "Jury Web";
    if (p == "EV03")  return "Jury IoT";
    if (p == "EV04")  return "Jury Securite";
    return p.isEmpty() ? QString("-") : p;
}

// Couleurs du design Devena (identiques au module Equipes)
namespace PdfDevena {
const QColor navy("#071421");
const QColor navyCard("#102538");
const QColor navyAlt("#0B1C2B");
const QColor turquoise("#18D9EF");
const QColor white("#FFFFFF");
const QColor grey("#8EA0B7");
const QColor lineColor("#29445A");
const QColor purple("#A78BFA");

void entete(QPainter& p, int W, int margin, const QString& titre)
{
    const int largeur = W - 2 * margin;
    p.setPen(turquoise);
    p.setFont(QFont("Segoe UI", 25, QFont::Bold));
    p.drawText(QRect(margin, 25, largeur, 42), Qt::AlignLeft | Qt::AlignVCenter, "DEVENA");
    p.setPen(grey);
    p.setFont(QFont("Segoe UI", 9));
    p.drawText(QRect(margin, 68, largeur, 22), Qt::AlignLeft, "SMART HACKATHON MANAGEMENT");
    p.drawText(QRect(margin, 68, largeur, 22), Qt::AlignRight,
               "Exporté le " + QDateTime::currentDateTime().toString("dd/MM/yyyy 'à' HH:mm"));
    p.setPen(turquoise);
    p.setFont(QFont("Segoe UI", 15, QFont::Bold));
    p.drawText(QRect(margin, 105, largeur, 30), Qt::AlignCenter, titre);
    p.setPen(QPen(turquoise, 2));
    p.drawLine(margin, 145, W - margin, 145);
}

void pied(QPainter& p, int W, int H, int margin, int page)
{
    p.setPen(lineColor);
    p.drawLine(margin, H - 48, W - margin, H - 48);
    p.setPen(turquoise);
    p.setFont(QFont("Segoe UI", 9, QFont::Bold));
    p.drawText(QRect(margin, H - 40, W - 2 * margin, 20), Qt::AlignCenter,
               "DEVENA - HACK TODAY / BUILD TOMORROW");
    if (page > 0) {
        p.setPen(grey);
        p.setFont(QFont("Segoe UI", 8));
        p.drawText(QRect(margin, H - 40, W - 2 * margin, 20), Qt::AlignRight,
                   "Page " + QString::number(page));
    }
}
} // namespace PdfDevena

// ──────────────────────────────────────────────────────────────────
//  Export PDF : liste des employes (design Devena, comme le module Equipes)
//  Les lignes suivent le tri et la recherche affiches a l'ecran.
// ──────────────────────────────────────────────────────────────────
void EmployeWindow::exportPdf()
{
    using namespace PdfDevena;
    const QString file = QFileDialog::getSaveFileName(
        this, "Exporter les employés en PDF", "Devena_Employes.pdf", "PDF (*.pdf)");
    if (file.isEmpty()) return;

    // Employes dans l'ordre affiche (tri + filtre de recherche)
    QList<Employee> liste;
    for (int r = 0; r < m_proxy->rowCount(); ++r) {
        const QString id = m_proxy->index(r, 0).data(EmployeeModel::IdRole).toString();
        const int row = m_model->rowOf(id);
        if (row >= 0) liste.append(m_model->at(row));
    }

    QPdfWriter pdf(file);
    pdf.setPageSize(QPageSize(QPageSize::A4));
    pdf.setPageOrientation(QPageLayout::Landscape);
    pdf.setResolution(96);
    pdf.setTitle("Devena - Liste des employes");
    pdf.setCreator("Devena");

    QPainter painter(&pdf);
    if (!painter.isActive()) {
        QMessageBox::warning(this, "Erreur", "Impossible de créer le PDF.");
        return;
    }
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::TextAntialiasing);

    const int W = painter.viewport().width();
    const int H = painter.viewport().height();
    const int margin = 35;
    const int largeur = W - 2 * margin;
    const int headerHeight = 42;
    const int rowHeight = 36;

    const QStringList titres = {"ID", "Nom", "Prénom", "Email", "Téléphone",
                                "Date embauche", "Salaire", "Poste", "Rôle"};
    const QList<double> poids = {0.6, 1.1, 1.1, 2.2, 1.2, 1.1, 1.0, 0.7, 1.2};
    double somme = 0; for (double x : poids) somme += x;
    QVector<int> largeurs;
    int utilise = 0;
    for (int i = 0; i < poids.size(); ++i) {
        const int w = (i == poids.size() - 1) ? largeur - utilise : int(poids[i] * largeur / somme);
        largeurs.append(w);
        utilise += w;
    }

    // Resume : total, masse salariale, tri utilise
    double masse = 0; int avecSalaire = 0;
    for (const Employee& e : liste) if (e.salaire > 0) { masse += e.salaire; ++avecSalaire; }
    const int colTri = m_view->horizontalHeader()->sortIndicatorSection();
    const bool decroissant = m_view->horizontalHeader()->sortIndicatorOrder() == Qt::DescendingOrder;
    const QString tri = m_model->headerData(colTri, Qt::Horizontal, Qt::DisplayRole).toString()
                        + (decroissant ? " (décroissant)" : " (croissant)");

    int page = 1;
    auto dessinerEntete = [&]() -> int {
        painter.fillRect(0, 0, W, H, navy);
        entete(painter, W, margin, "LISTE DES EMPLOYÉS");
        painter.setPen(grey);
        painter.setFont(QFont("Segoe UI", 9));
        QString resume = "Nombre d'employés : " + QString::number(liste.size())
                       + "     |     Trié par : " + tri;
        if (avecSalaire > 0)
            resume += "     |     Salaire moyen : " + QString::number(masse / avecSalaire, 'f', 2) + " DT";
        if (!m_search->text().trimmed().isEmpty())
            resume += "     |     Filtre : « " + m_search->text().trimmed() + " »";
        painter.drawText(QRect(margin, 155, largeur, 22), Qt::AlignLeft, resume);

        const int y = 190;
        painter.setPen(Qt::NoPen);
        painter.setBrush(navyCard);
        painter.drawRoundedRect(QRect(margin, y, largeur, headerHeight), 6, 6);
        painter.setFont(QFont("Segoe UI", 9, QFont::Bold));
        painter.setPen(turquoise);
        int x = margin;
        for (int i = 0; i < titres.size(); ++i) {
            painter.drawText(QRect(x + 5, y, largeurs[i] - 10, headerHeight), Qt::AlignCenter, titres[i]);
            x += largeurs[i];
        }
        return y + headerHeight;
    };

    int y = dessinerEntete();
    for (int r = 0; r < liste.size(); ++r) {
        if (y + rowHeight > H - 65) {
            pied(painter, W, H, margin, page++);
            pdf.newPage();
            y = dessinerEntete();
        }
        const Employee& e = liste[r];
        painter.setPen(Qt::NoPen);
        painter.setBrush(r % 2 == 0 ? navyCard : navyAlt);
        painter.drawRect(margin, y, largeur, rowHeight);

        const QStringList valeurs = {
            e.id_emp, e.nom, e.prenom,
            e.email.isEmpty() ? "-" : e.email,
            e.telephone.isEmpty() ? "-" : e.telephone,
            e.date_embauche.isEmpty() ? "-" : e.date_embauche,
            e.salaire > 0 ? QString::number(e.salaire, 'f', 2) + " DT" : "-",
            e.poste, libellePoste(e.poste)};
        painter.setFont(QFont("Segoe UI", 8));
        int x = margin;
        for (int i = 0; i < valeurs.size(); ++i) {
            const bool gauche = (i == 1 || i == 2 || i == 3);
            painter.setPen(i == 8 && e.poste.trimmed().toUpper() == "ADMIN" ? purple : white);
            painter.drawText(QRect(x + 6, y + 2, largeurs[i] - 12, rowHeight - 4),
                             (gauche ? Qt::AlignLeft : Qt::AlignHCenter) | Qt::AlignVCenter,
                             painter.fontMetrics().elidedText(valeurs[i], Qt::ElideRight, largeurs[i] - 14));
            x += largeurs[i];
        }
        painter.setPen(QPen(lineColor, 1));
        painter.drawLine(margin, y + rowHeight, W - margin, y + rowHeight);
        y += rowHeight;
    }
    if (liste.isEmpty()) {
        painter.setPen(grey);
        painter.setFont(QFont("Segoe UI", 11));
        painter.drawText(QRect(margin, y + 20, largeur, 30), Qt::AlignCenter, "Aucun employé à afficher.");
    }
    pied(painter, W, H, margin, page);
    painter.end();

    statusBar()->showMessage("PDF exporté : " + file, 5000);
    QMessageBox::information(this, "Export PDF",
                             "La liste des employés a été exportée avec succès.");
}

// ──────────────────────────────────────────────────────────────────
//  Export PDF : fiche d'un employe (design Devena, comme la fiche equipe)
// ──────────────────────────────────────────────────────────────────
void EmployeWindow::exportFichePdf(const QString& id)
{
    using namespace PdfDevena;
    const int row = m_model->rowOf(id);
    if (row < 0) return;
    const Employee e = m_model->at(row);

    const QString file = QFileDialog::getSaveFileName(
        this, "Exporter la fiche employé", "Devena_Employe_" + e.id_emp.trimmed() + ".pdf", "PDF (*.pdf)");
    if (file.isEmpty()) return;

    QPdfWriter pdf(file);
    pdf.setPageSize(QPageSize(QPageSize::A4));
    pdf.setPageOrientation(QPageLayout::Portrait);
    pdf.setResolution(96);
    pdf.setTitle("Devena - Fiche employe " + e.id_emp);
    pdf.setCreator("Devena");

    QPainter p(&pdf);
    if (!p.isActive()) {
        QMessageBox::warning(this, "Erreur", "Impossible de créer le PDF.");
        return;
    }
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::TextAntialiasing);

    const int W = p.viewport().width();
    const int H = p.viewport().height();
    const int margin = 45;
    p.fillRect(0, 0, W, H, navy);
    entete(p, W, margin, "FICHE EMPLOYÉ");

    // Avatar (initiales) + identite
    const int d = 90;
    const QRect avatar((W - d) / 2, 170, d, d);
    p.setPen(QPen(turquoise, 3));
    p.setBrush(navyCard);
    p.drawEllipse(avatar);
    p.setPen(turquoise);
    p.setFont(QFont("Segoe UI", 26, QFont::Bold));
    p.drawText(avatar, Qt::AlignCenter, (e.prenom.left(1) + e.nom.left(1)).toUpper());

    p.setPen(white);
    p.setFont(QFont("Segoe UI", 21, QFont::Bold));
    p.drawText(QRect(margin, 272, W - 2 * margin, 40), Qt::AlignCenter, e.prenom + " " + e.nom);
    p.setPen(turquoise);
    p.setFont(QFont("Segoe UI", 11, QFont::DemiBold));
    p.drawText(QRect(margin, 312, W - 2 * margin, 25), Qt::AlignCenter, "ID : " + e.id_emp);

    // Anciennete calculee a partir de la date d'embauche
    QString anciennete = "-";
    const QDate embauche = QDate::fromString(e.date_embauche, "dd/MM/yyyy");
    if (embauche.isValid()) {
        const int jours = embauche.daysTo(QDate::currentDate());
        const int ans = jours / 365, mois = (jours % 365) / 30;
        anciennete = ans > 0 ? QString("%1 an(s) %2 mois").arg(ans).arg(mois)
                             : QString("%1 mois").arg(qMax(0, mois));
    }

    // Cartes
    const int gap = 14;
    const int cardW = (W - 2 * margin - gap) / 2;
    const int cardH = 85;
    const int cardY = 360;
    const QStringList titresCartes = {"POSTE", "SALAIRE", "DATE D'EMBAUCHE", "ANCIENNETÉ"};
    const QStringList valeursCartes = {
        e.poste + "  ·  " + libellePoste(e.poste),
        e.salaire > 0 ? QString::number(e.salaire, 'f', 2) + " DT" : "-",
        e.date_embauche.isEmpty() ? "-" : e.date_embauche,
        anciennete};
    for (int i = 0; i < 4; ++i) {
        const int x = margin + (i % 2) * (cardW + gap);
        const int cy = cardY + (i / 2) * (cardH + gap);
        p.setPen(Qt::NoPen);
        p.setBrush(navyCard);
        p.drawRoundedRect(QRect(x, cy, cardW, cardH), 10, 10);
        p.setPen(grey);
        p.setFont(QFont("Segoe UI", 9, QFont::Bold));
        p.drawText(QRect(x + 15, cy + 12, cardW - 30, 22), Qt::AlignLeft, titresCartes[i]);
        p.setPen(white);
        p.setFont(QFont("Segoe UI", 16, QFont::Bold));
        p.drawText(QRect(x + 15, cy + 36, cardW - 30, 35), Qt::AlignLeft | Qt::AlignVCenter,
                   p.fontMetrics().elidedText(valeursCartes[i], Qt::ElideRight, cardW - 30));
    }

    // Coordonnees et droits d'acces
    int infoY = cardY + 2 * cardH + gap + 40;
    p.setPen(turquoise);
    p.setFont(QFont("Segoe UI", 12, QFont::Bold));
    p.drawText(QRect(margin + 5, infoY, W - 2 * margin, 30), Qt::AlignLeft, "COORDONNÉES ET DROITS D'ACCÈS");
    infoY += 42;

    const QString poste = e.poste.trimmed().toUpper();
    const QString droits = poste == "ADMIN"
        ? "Accès complet : tous les modules, gestion des employés"
        : (poste.startsWith("EV") ? "Évaluations (modification), autres modules en lecture seule, pas d'accès aux employés"
                                  : "Tableau de bord uniquement");
    const QList<QPair<QString, QString>> lignes = {
        {"Email",            e.email.isEmpty() ? "-" : e.email},
        {"Téléphone",        e.telephone.isEmpty() ? "-" : e.telephone},
        {"Rôle",             libellePoste(e.poste)},
        {"Droits d'accès",   droits}};
    for (int i = 0; i < lignes.size(); ++i) {
        const QRect ligne(margin, infoY, W - 2 * margin, 48);
        p.setPen(Qt::NoPen);
        p.setBrush(i % 2 == 0 ? navyCard : navyAlt);
        p.drawRoundedRect(ligne, 6, 6);
        p.setPen(grey);
        p.setFont(QFont("Segoe UI", 10, QFont::Bold));
        p.drawText(ligne.adjusted(18, 0, 0, 0), Qt::AlignLeft | Qt::AlignVCenter, lignes[i].first);
        p.setPen(white);
        p.setFont(QFont("Segoe UI", 10));
        p.drawText(ligne.adjusted(190, 0, -18, 0), Qt::AlignLeft | Qt::AlignVCenter | Qt::TextWordWrap,
                   lignes[i].second);
        infoY += 56;
    }

    pied(p, W, H, margin, 0);
    p.end();

    statusBar()->showMessage("Fiche PDF exportée : " + file, 5000);
    QMessageBox::information(this, "Export PDF",
                             "La fiche de " + e.prenom + " " + e.nom + " a été exportée avec succès.");
}

// ──────────────────────────────────────────────────────────────────
void EmployeWindow::toggleTheme()         { applyTheme(!m_dark); emit themeChange(m_dark); }
void EmployeWindow::setModeSombre(bool dark) { if (dark != m_dark) applyTheme(dark); }

void EmployeWindow::applyTheme(bool dark)
{
    m_dark = dark;
    Theme::dark     = dark;
    Theme::accent   = QColor(dark ? "#08D5E8" : "#14B8CC");
    Theme::accentBg = QColor(dark ? "#092B3A" : "#DCF2F5");
    // Style applique a ce module : le menu de gauche a ainsi le meme aspect
    // que celui du tableau de bord et des equipes.
    setStyleSheet(makeStyle(dark));
    m_themeBtn->setText(dark ? "☀ Mode clair" : "🌙 Mode sombre");
    m_view->viewport()->update();
    if (m_stats) { m_stats->setProperty("dark", dark); m_stats->update(); }
}

// ──────────────────────────────────────────────────────────────────
QWidget* EmployeWindow::buildSidebar()
{
    auto* bar = new QFrame;
    bar->setObjectName("sidebar");
    bar->setFixedWidth(236);
    auto* l = new QVBoxLayout(bar);
    l->setContentsMargins(13, 22, 13, 18);
    l->setSpacing(8);

    auto* logo   = new QLabel("◆ Devena");
    logo->setObjectName("logo");
    auto* slogan = new QLabel("Connecter les talents,\nconstruire l'avenir");
    slogan->setObjectName("sub");
    l->addWidget(logo);
    l->addWidget(slogan);
    l->addSpacing(18);

    const QStringList items = {"Tableau de bord", "Employés", "Participants",
                               "Équipes", "Projets", "Évaluations", "Paramètres"};
    for (const QString& item : items) {
        auto* button = new QPushButton(item);
        button->setObjectName("nav");
        button->setMinimumHeight(44);
        button->setCursor(Qt::PointingHandCursor);
        button->setProperty("active", item == "Employés");
        connect(button, &QPushButton::clicked, this, [this, item] {
            if (item == "Tableau de bord") emit navigateDashboard();
            else if (item != "Employés" && item != "Paramètres") emit navigateModule(item);
            else if (item != "Employés")
                statusBar()->showMessage("Module « " + item + " » : bientôt disponible", 3000);
        });
        l->addWidget(button);
    }
    l->addStretch();

    auto* foot = new QLabel("Hack today\nBuild tomorrow");
    foot->setObjectName("sub");
    foot->setAlignment(Qt::AlignCenter);
    l->addWidget(foot);
    return bar;
}
