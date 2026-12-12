#include "store.hpp"
#include "sqlite3.h"
#include <algorithm>
#include <filesystem>
#include <stdexcept>
#include <unordered_map>

namespace fin {

// ---------------- Stmt ----------------
Stmt::Stmt(sqlite3* db, std::string_view sql) {
    if (sqlite3_prepare_v3(db, sql.data(), static_cast<int>(sql.size()),
                           SQLITE_PREPARE_PERSISTENT, &s_, nullptr) != SQLITE_OK)
        throw std::runtime_error(std::string("SQL: ") + sqlite3_errmsg(db));
}
Stmt::~Stmt() { if (s_) sqlite3_finalize(s_); }
Stmt& Stmt::operator=(Stmt&& o) noexcept {
    if (this != &o) { if (s_) sqlite3_finalize(s_); s_ = o.s_; o.s_ = nullptr; }
    return *this;
}
Stmt& Stmt::bind(int i, std::int64_t v) { sqlite3_bind_int64(s_, i, v); return *this; }
Stmt& Stmt::bind(int i, std::string_view v) {
    sqlite3_bind_text(s_, i, v.data(), static_cast<int>(v.size()), SQLITE_TRANSIENT);
    return *this;
}
Stmt& Stmt::bindNull(int i) { sqlite3_bind_null(s_, i); return *this; }
bool Stmt::step() {
    const int rc = sqlite3_step(s_);
    if (rc == SQLITE_ROW) return true;
    if (rc == SQLITE_DONE) return false;
    const std::string err = sqlite3_errmsg(sqlite3_db_handle(s_));
    sqlite3_reset(s_);
    throw std::runtime_error("SQLite: " + err);
}
void Stmt::exec() { step(); reset(); }
void Stmt::reset() { sqlite3_reset(s_); sqlite3_clear_bindings(s_); }
std::int64_t Stmt::i64(int c) const { return sqlite3_column_int64(s_, c); }
std::string Stmt::text(int c) const {
    auto p = reinterpret_cast<const char*>(sqlite3_column_text(s_, c));
    return p ? std::string(p, static_cast<size_t>(sqlite3_column_bytes(s_, c))) : std::string();
}

static void execSql(sqlite3* db, const char* sql) {
    char* err = nullptr;
    if (sqlite3_exec(db, sql, nullptr, nullptr, &err) != SQLITE_OK) {
        std::string e = err ? err : "?";
        sqlite3_free(err);
        throw std::runtime_error("SQLite: " + e);
    }
}

// ---------------- Store ----------------
Store::Store(const std::string& path) {
    if (sqlite3_open_v2(path.c_str(), &db_,
            SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_NOMUTEX, nullptr) != SQLITE_OK)
        throw std::runtime_error("No se pudo abrir la base de datos: " + path);
    // Privacidad: en Linux/macOS el archivo solo lo puede leer y escribir su dueño (0600).
    // Los archivos -wal/-shm que crea SQLite heredan estos permisos.
#ifndef _WIN32
    if (path != ":memory:") {
        std::error_code ec;
        std::filesystem::permissions(path, std::filesystem::perms::owner_read | std::filesystem::perms::owner_write,
                                     std::filesystem::perm_options::replace, ec);
    }
#endif
    // WAL + NORMAL: escrituras rápidas y a prueba de cortes de luz (solo se puede perder
    // la última transacción, nunca se corrompe el archivo).
    // Base nueva: liberar espacio al borrar (debe fijarse antes de crear tablas).
    execSql(db_, "PRAGMA auto_vacuum=INCREMENTAL;");
    execSql(db_, "PRAGMA journal_mode=WAL; PRAGMA synchronous=NORMAL; PRAGMA foreign_keys=ON;"
                 "PRAGMA temp_store=MEMORY; PRAGMA cache_size=-4000;"
                 // El archivo -wal no pasa de ~1 MB y se vuelca a la base cada 256 páginas.
                 "PRAGMA journal_size_limit=1048576; PRAGMA wal_autocheckpoint=256;");
    migrate();
    insTxn_ = Stmt(db_, "INSERT INTO txn(date,kind,amount,account_id,to_account_id,category_id,"
                        "installments,recurring_id,planned_id,note,loan_id) VALUES(?,?,?,?,?,?,?,?,?,?,?)");
    updTxn_ = Stmt(db_, "UPDATE txn SET date=?,kind=?,amount=?,account_id=?,to_account_id=?,"
                        "category_id=?,installments=?,recurring_id=?,planned_id=?,note=?,loan_id=? WHERE id=?");
    delTxn_ = Stmt(db_, "DELETE FROM txn WHERE id=?");
    loadAll();
}

Store::~Store() {
    insTxn_ = {}; updTxn_ = {}; delTxn_ = {};
    if (db_) {
        // Al cerrar: devolver al disco el espacio libre y dejar el -wal en 0 bytes.
        sqlite3_exec(db_, "PRAGMA optimize; PRAGMA incremental_vacuum; PRAGMA wal_checkpoint(TRUNCATE);",
                     nullptr, nullptr, nullptr);
        sqlite3_close_v2(db_);
    }
}

void Store::begin()  { execSql(db_, "BEGIN IMMEDIATE"); }
void Store::commit() { execSql(db_, "COMMIT"); }

void Store::migrate() {
    Stmt v(db_, "PRAGMA user_version");
    v.step();
    const auto version = v.i64(0);
    v = {};
    if (version < 1) {
        execSql(db_, R"SQL(
BEGIN;
CREATE TABLE meta(key TEXT PRIMARY KEY, value TEXT NOT NULL) WITHOUT ROWID;
CREATE TABLE account(
  id INTEGER PRIMARY KEY, name TEXT NOT NULL, kind INTEGER NOT NULL,
  currency TEXT NOT NULL DEFAULT 'PEN', opening INTEGER NOT NULL DEFAULT 0,
  credit_limit INTEGER NOT NULL DEFAULT 0, close_day INTEGER NOT NULL DEFAULT 0,
  due_day INTEGER NOT NULL DEFAULT 0, spendable INTEGER NOT NULL DEFAULT 1,
  archived INTEGER NOT NULL DEFAULT 0, color INTEGER NOT NULL DEFAULT 8150271);
CREATE TABLE category(
  id INTEGER PRIMARY KEY, name TEXT NOT NULL, income INTEGER NOT NULL,
  budget INTEGER NOT NULL DEFAULT 0, archived INTEGER NOT NULL DEFAULT 0);
CREATE TABLE recurring(
  id INTEGER PRIMARY KEY, name TEXT NOT NULL, income INTEGER NOT NULL,
  passive INTEGER NOT NULL DEFAULT 0, amount INTEGER NOT NULL CHECK(amount>0),
  account_id INTEGER NOT NULL REFERENCES account(id), category_id INTEGER REFERENCES category(id),
  day INTEGER NOT NULL, month_mask INTEGER NOT NULL DEFAULT 4095,
  start_ym INTEGER NOT NULL, end_ym INTEGER NOT NULL DEFAULT 0, active INTEGER NOT NULL DEFAULT 1);
CREATE TABLE planned(
  id INTEGER PRIMARY KEY, name TEXT NOT NULL, amount INTEGER NOT NULL CHECK(amount>0),
  target_ym INTEGER NOT NULL, mode INTEGER NOT NULL, installments INTEGER NOT NULL DEFAULT 1,
  created_ym INTEGER NOT NULL, account_id INTEGER REFERENCES account(id),
  category_id INTEGER REFERENCES category(id), done INTEGER NOT NULL DEFAULT 0);
CREATE TABLE txn(
  id INTEGER PRIMARY KEY, date INTEGER NOT NULL, kind INTEGER NOT NULL,
  amount INTEGER NOT NULL CHECK(amount>0),
  account_id INTEGER NOT NULL REFERENCES account(id),
  to_account_id INTEGER REFERENCES account(id),
  category_id INTEGER REFERENCES category(id),
  installments INTEGER NOT NULL DEFAULT 1 CHECK(installments BETWEEN 1 AND 60),
  recurring_id INTEGER REFERENCES recurring(id) ON DELETE SET NULL,
  planned_id INTEGER REFERENCES planned(id) ON DELETE SET NULL,
  note TEXT NOT NULL DEFAULT '');
CREATE INDEX txn_date ON txn(date DESC, id DESC);
PRAGMA user_version=1;
COMMIT;)SQL");
        seed();
    }
    if (version < 2) {
        // Bases creadas con la v1 no tenían auto_vacuum: se activa y se compacta una sola vez.
        execSql(db_, "PRAGMA auto_vacuum=INCREMENTAL;");
        execSql(db_, "VACUUM;");
        execSql(db_, "PRAGMA user_version=2;");
    }
    if (version < 3) {
        // Préstamos: tabla propia + enlace opcional desde cada movimiento.
        execSql(db_, R"SQL(BEGIN;
CREATE TABLE loan(
  id INTEGER PRIMARY KEY, person TEXT NOT NULL, lent INTEGER NOT NULL,
  opening INTEGER NOT NULL DEFAULT 0 CHECK(opening>=0), date INTEGER NOT NULL,
  due INTEGER NOT NULL DEFAULT 0, note TEXT NOT NULL DEFAULT '', closed INTEGER NOT NULL DEFAULT 0);
ALTER TABLE txn ADD COLUMN loan_id INTEGER REFERENCES loan(id) ON DELETE CASCADE;
CREATE INDEX txn_loan ON txn(loan_id) WHERE loan_id IS NOT NULL;
PRAGMA user_version=3;
COMMIT;)SQL");
    }
    if (version < 4) {
        // Diseño nuevo: los colores por defecto antiguos (apagados) pasan a la paleta nueva.
        // Solo cambia cuentas que aún tienen exactamente un color por defecto viejo.
        execSql(db_, "BEGIN;"
            "UPDATE account SET color=3103722  WHERE color=7316876;"   // 6FA58C → 2F5BEA
            "UPDATE account SET color=8176882  WHERE color=7245752;"   // 6E8FB8 → 7CC4F2
            "UPDATE account SET color=13220085 WHERE color=9080716;"   // 8A8F8C → C9B8F5
            "UPDATE account SET color=15222060 WHERE color=12086910;"  // B86E7E → E8452C
            "UPDATE account SET color=16041265 WHERE color=12757084;"  // C2A85C → F4C531
            "UPDATE account SET color=16739116 WHERE color=12094062;"  // B88A6E → FF6B2C
            "UPDATE account SET color=13220085 WHERE color=10517688;"  // A07CB8 → C9B8F5
            "UPDATE account SET color=2270873  WHERE color=6267811;"   // 5FA3A3 → 22A699
            "PRAGMA user_version=4; COMMIT;");
    }
    if (version < 5) {
        // Colores por defecto de la primera versión (paleta morada) → paleta nueva.
        execSql(db_, "BEGIN;"
            "UPDATE account SET color=3103722 WHERE color=8150271;"   // 7C5CFF → 2F5BEA
            "UPDATE account SET color=8176882 WHERE color=6000111;"   // 5B8DEF → 7CC4F2
            "UPDATE account SET color=13220085 WHERE color=10133684;"   // 9AA0B4 → C9B8F5
            "UPDATE account SET color=15222060 WHERE color=14702235;"   // E0569B → E8452C
            "UPDATE account SET color=16041265 WHERE color=3129231;"   // 2FBF8F → F4C531
            "PRAGMA user_version=5; COMMIT;");
    }
    // Futuras versiones: if (version < 6) { ...; PRAGMA user_version=6; }
}

void Store::seed() {
    begin();
    struct A { const char* n; AccountKind k; bool sp; std::uint32_t col; std::uint8_t cd, dd; };
    const A accs[] = {
        {"Cuenta principal", AccountKind::Debit, true, 0x2F5BEA, 0, 0},
        {"Cuenta sueldo", AccountKind::Debit, true, 0x7CC4F2, 0, 0},
        {"CTS", AccountKind::Restricted, false, 0xC9B8F5, 0, 0},
        {"Tarjeta de crédito", AccountKind::Credit, false, 0xE8452C, 20, 15},
        {"Efectivo", AccountKind::Cash, true, 0xF4C531, 0, 0},
    };
    for (const auto& a : accs) {
        Account x; x.name = a.n; x.kind = a.k; x.spendable = a.sp; x.color = a.col;
        x.closeDay = a.cd; x.dueDay = a.dd;
        save(x);
    }
    const char* gastos[] = {"Comida", "Transporte", "Vivienda", "Servicios", "Salud", "Educación",
                            "Ocio", "Ropa", "Suscripciones", "Deudas y comisiones", "Regalos", "Otros"};
    const char* ingresos[] = {"Sueldo", "Gratificación", "CTS", "Intereses", "Freelance", "Otros ingresos"};
    for (auto n : gastos)   { Category c; c.name = n; save(c); }
    for (auto n : ingresos) { Category c; c.name = n; c.income = true; save(c); }
    commit();
}

void Store::loadAll() {
    accounts.clear(); categories.clear(); txns.clear(); recurrings.clear(); planned.clear(); loans.clear();
    {
        Stmt s(db_, "SELECT id,person,lent,opening,date,due,note,closed FROM loan ORDER BY date DESC, id DESC");
        while (s.step()) {
            Loan l;
            l.id = s.i64(0); l.person = s.text(1); l.lent = s.i64(2); l.opening = s.i64(3);
            l.date = Day(s.i64(4)); l.due = Day(s.i64(5)); l.note = s.text(6); l.closed = s.i64(7);
            loans.push_back(std::move(l));
        }
    }
    {
        Stmt s(db_, "SELECT id,name,kind,currency,opening,credit_limit,close_day,due_day,spendable,"
                    "archived,color FROM account ORDER BY id");
        while (s.step()) {
            Account a;
            a.id = s.i64(0); a.name = s.text(1); a.kind = AccountKind(s.i64(2)); a.currency = s.text(3);
            a.opening = s.i64(4); a.creditLimit = s.i64(5); a.closeDay = std::uint8_t(s.i64(6));
            a.dueDay = std::uint8_t(s.i64(7)); a.spendable = s.i64(8); a.archived = s.i64(9);
            a.color = std::uint32_t(s.i64(10));
            accounts.push_back(std::move(a));
        }
    }
    {
        Stmt s(db_, "SELECT id,name,income,budget,archived FROM category ORDER BY income,id");
        while (s.step()) {
            Category c; c.id = s.i64(0); c.name = s.text(1); c.income = s.i64(2);
            c.budget = s.i64(3); c.archived = s.i64(4);
            categories.push_back(std::move(c));
        }
    }
    {
        Stmt s(db_, "SELECT id,date,kind,amount,account_id,IFNULL(to_account_id,0),IFNULL(category_id,0),"
                    "installments,IFNULL(recurring_id,0),IFNULL(planned_id,0),note,IFNULL(loan_id,0) FROM txn "
                    "ORDER BY date DESC, id DESC");
        while (s.step()) {
            Txn t;
            t.id = s.i64(0); t.date = Day(s.i64(1)); t.kind = TxnKind(s.i64(2)); t.amount = s.i64(3);
            t.account = s.i64(4); t.toAccount = s.i64(5); t.category = s.i64(6);
            t.installments = std::uint16_t(s.i64(7)); t.recurring = s.i64(8); t.planned = s.i64(9);
            t.note = s.text(10); t.loan = s.i64(11);
            txns.push_back(std::move(t));
        }
    }
    {
        Stmt s(db_, "SELECT id,name,income,passive,amount,account_id,IFNULL(category_id,0),day,month_mask,"
                    "start_ym,end_ym,active FROM recurring ORDER BY income DESC, day");
        while (s.step()) {
            Recurring r;
            r.id = s.i64(0); r.name = s.text(1); r.income = s.i64(2); r.passive = s.i64(3);
            r.amount = s.i64(4); r.account = s.i64(5); r.category = s.i64(6);
            r.day = std::uint8_t(s.i64(7)); r.monthMask = std::uint16_t(s.i64(8));
            r.startYM = YM(s.i64(9)); r.endYM = YM(s.i64(10)); r.active = s.i64(11);
            recurrings.push_back(std::move(r));
        }
    }
    {
        Stmt s(db_, "SELECT id,name,amount,target_ym,mode,installments,created_ym,IFNULL(account_id,0),"
                    "IFNULL(category_id,0),done FROM planned ORDER BY target_ym");
        while (s.step()) {
            Planned p;
            p.id = s.i64(0); p.name = s.text(1); p.amount = s.i64(2); p.targetYM = YM(s.i64(3));
            p.mode = PlanMode(s.i64(4)); p.installments = std::uint16_t(s.i64(5));
            p.createdYM = YM(s.i64(6)); p.account = s.i64(7); p.category = s.i64(8); p.done = s.i64(9);
            planned.push_back(std::move(p));
        }
    }
    savingsGoal_ = std::stoll(meta("savings_goal", "0"));
    recomputeBalances();
}

std::string Store::meta(std::string_view key, std::string_view def) const {
    Stmt s(db_, "SELECT value FROM meta WHERE key=?");
    s.bind(1, key);
    return s.step() ? s.text(0) : std::string(def);
}
void Store::setMeta(std::string_view key, std::string_view value) {
    Stmt s(db_, "INSERT INTO meta(key,value) VALUES(?,?) ON CONFLICT(key) DO UPDATE SET value=excluded.value");
    s.bind(1, key).bind(2, value).exec();
}
void Store::setSavingsGoal(Money m) { savingsGoal_ = m; setMeta("savings_goal", std::to_string(m)); }

std::int64_t Store::save(Account& a) {
    Stmt s(db_, a.id
        ? "UPDATE account SET name=?1,kind=?2,currency=?3,opening=?4,credit_limit=?5,close_day=?6,"
          "due_day=?7,spendable=?8,archived=?9,color=?10 WHERE id=?11"
        : "INSERT INTO account(name,kind,currency,opening,credit_limit,close_day,due_day,spendable,"
          "archived,color) VALUES(?1,?2,?3,?4,?5,?6,?7,?8,?9,?10)");
    s.bind(1, a.name).bind(2, int(a.kind)).bind(3, a.currency).bind(4, a.opening).bind(5, a.creditLimit)
     .bind(6, a.closeDay).bind(7, a.dueDay).bind(8, a.spendable).bind(9, a.archived).bind(10, a.color);
    if (a.id) s.bind(11, a.id);
    s.exec();
    if (!a.id) { a.id = sqlite3_last_insert_rowid(db_); accounts.push_back(a); }
    else if (auto it = std::ranges::find(accounts, a.id, &Account::id); it != accounts.end()) *it = a;
    recomputeBalances();
    return a.id;
}

std::int64_t Store::save(Category& c) {
    Stmt s(db_, c.id ? "UPDATE category SET name=?1,income=?2,budget=?3,archived=?4 WHERE id=?5"
                     : "INSERT INTO category(name,income,budget,archived) VALUES(?1,?2,?3,?4)");
    s.bind(1, c.name).bind(2, c.income).bind(3, c.budget).bind(4, c.archived);
    if (c.id) s.bind(5, c.id);
    s.exec();
    if (!c.id) { c.id = sqlite3_last_insert_rowid(db_); categories.push_back(c); }
    else if (auto it = std::ranges::find(categories, c.id, &Category::id); it != categories.end()) *it = c;
    return c.id;
}

void Store::insertSortedTxn(const Txn& t) {
    // Orden descendente por (fecha, id): búsqueda binaria + insert, O(log n + n) sin re-ordenar todo.
    auto it = std::ranges::lower_bound(txns, t, [](const Txn& a, const Txn& b) {
        return a.date != b.date ? a.date > b.date : a.id > b.id;
    });
    txns.insert(it, t);
}

std::int64_t Store::save(Txn& t) {
    Stmt& s = t.id ? updTxn_ : insTxn_;
    s.bind(1, t.date).bind(2, int(t.kind)).bind(3, t.amount).bind(4, t.account).bindOpt(5, t.toAccount)
     .bindOpt(6, t.category).bind(7, t.installments).bindOpt(8, t.recurring).bindOpt(9, t.planned)
     .bind(10, t.note).bindOpt(11, t.loan);
    if (t.id) {
        s.bind(12, t.id);
        s.exec();
        std::erase_if(txns, [&](const Txn& x) { return x.id == t.id; });
    } else {
        s.exec();
        t.id = sqlite3_last_insert_rowid(db_);
    }
    insertSortedTxn(t);
    recomputeBalances();
    return t.id;
}

void Store::removeTxn(std::int64_t id) {
    delTxn_.bind(1, id).exec();
    std::erase_if(txns, [&](const Txn& x) { return x.id == id; });
    recomputeBalances();
}

std::int64_t Store::save(Recurring& r) {
    Stmt s(db_, r.id
        ? "UPDATE recurring SET name=?1,income=?2,passive=?3,amount=?4,account_id=?5,category_id=?6,day=?7,"
          "month_mask=?8,start_ym=?9,end_ym=?10,active=?11 WHERE id=?12"
        : "INSERT INTO recurring(name,income,passive,amount,account_id,category_id,day,month_mask,start_ym,"
          "end_ym,active) VALUES(?1,?2,?3,?4,?5,?6,?7,?8,?9,?10,?11)");
    s.bind(1, r.name).bind(2, r.income).bind(3, r.passive).bind(4, r.amount).bind(5, r.account)
     .bindOpt(6, r.category).bind(7, r.day).bind(8, r.monthMask).bind(9, r.startYM).bind(10, r.endYM)
     .bind(11, r.active);
    if (r.id) s.bind(12, r.id);
    s.exec();
    if (!r.id) { r.id = sqlite3_last_insert_rowid(db_); recurrings.push_back(r); }
    else if (auto it = std::ranges::find(recurrings, r.id, &Recurring::id); it != recurrings.end()) *it = r;
    return r.id;
}

void Store::removeRecurring(std::int64_t id) {
    Stmt(db_, "DELETE FROM recurring WHERE id=?").bind(1, id).exec();
    std::erase_if(recurrings, [&](const Recurring& x) { return x.id == id; });
    for (auto& t : txns) if (t.recurring == id) t.recurring = 0;  // espejo de ON DELETE SET NULL
}

std::int64_t Store::save(Planned& p) {
    Stmt s(db_, p.id
        ? "UPDATE planned SET name=?1,amount=?2,target_ym=?3,mode=?4,installments=?5,created_ym=?6,"
          "account_id=?7,category_id=?8,done=?9 WHERE id=?10"
        : "INSERT INTO planned(name,amount,target_ym,mode,installments,created_ym,account_id,category_id,done)"
          " VALUES(?1,?2,?3,?4,?5,?6,?7,?8,?9)");
    s.bind(1, p.name).bind(2, p.amount).bind(3, p.targetYM).bind(4, int(p.mode)).bind(5, p.installments)
     .bind(6, p.createdYM).bindOpt(7, p.account).bindOpt(8, p.category).bind(9, p.done);
    if (p.id) s.bind(10, p.id);
    s.exec();
    if (!p.id) { p.id = sqlite3_last_insert_rowid(db_); planned.push_back(p); }
    else if (auto it = std::ranges::find(planned, p.id, &Planned::id); it != planned.end()) *it = p;
    std::ranges::sort(planned, {}, &Planned::targetYM);
    return p.id;
}

void Store::removePlanned(std::int64_t id) {
    Stmt(db_, "DELETE FROM planned WHERE id=?").bind(1, id).exec();
    std::erase_if(planned, [&](const Planned& x) { return x.id == id; });
    for (auto& t : txns) if (t.planned == id) t.planned = 0;
}

std::int64_t Store::save(Loan& l) {
    Stmt s(db_, l.id
        ? "UPDATE loan SET person=?1,lent=?2,opening=?3,date=?4,due=?5,note=?6,closed=?7 WHERE id=?8"
        : "INSERT INTO loan(person,lent,opening,date,due,note,closed) VALUES(?1,?2,?3,?4,?5,?6,?7)");
    s.bind(1, l.person).bind(2, l.lent).bind(3, l.opening).bind(4, l.date).bind(5, l.due)
     .bind(6, l.note).bind(7, l.closed);
    if (l.id) s.bind(8, l.id);
    s.exec();
    if (!l.id) { l.id = sqlite3_last_insert_rowid(db_); loans.push_back(l); }
    else if (auto it = std::ranges::find(loans, l.id, &Loan::id); it != loans.end()) *it = l;
    std::ranges::sort(loans, [](const Loan& a, const Loan& b) { return a.date != b.date ? a.date > b.date : a.id > b.id; });
    return l.id;
}

void Store::removeLoan(std::int64_t id) {
    begin();
    Stmt(db_, "DELETE FROM txn WHERE loan_id=?").bind(1, id).exec();
    Stmt(db_, "DELETE FROM loan WHERE id=?").bind(1, id).exec();
    commit();
    std::erase_if(loans, [&](const Loan& x) { return x.id == id; });
    std::erase_if(txns, [&](const Txn& x) { return x.loan == id; });
    recomputeBalances();
}

void Store::archiveAccount(std::int64_t id, bool archived) {
    Stmt(db_, "UPDATE account SET archived=? WHERE id=?").bind(1, archived).bind(2, id).exec();
    for (auto& a : accounts) if (a.id == id) a.archived = archived;
}

void Store::recomputeBalances() {
    // Pocas cuentas: índice id->posición en un mapa pequeño; una pasada por los movimientos.
    std::unordered_map<std::int64_t, Money*> bal;
    bal.reserve(accounts.size());
    for (auto& a : accounts) { a.balance = a.opening; bal[a.id] = &a.balance; }
    auto add = [&](std::int64_t id, Money m) { if (auto it = bal.find(id); it != bal.end()) *it->second += m; };
    for (const auto& t : txns) {
        switch (t.kind) {
            case TxnKind::Expense:  add(t.account, -t.amount); break;
            case TxnKind::Income:   add(t.account, t.amount); break;
            case TxnKind::Transfer: add(t.account, -t.amount); add(t.toAccount, t.amount); break;
        }
    }
}

bool Store::backupTo(const std::string& file) {
    sqlite3* dst = nullptr;
    if (sqlite3_open(file.c_str(), &dst) != SQLITE_OK) { sqlite3_close(dst); return false; }
    auto* b = sqlite3_backup_init(dst, "main", db_, "main");
    bool ok = b && sqlite3_backup_step(b, -1) == SQLITE_DONE;
    if (b) sqlite3_backup_finish(b);
    ok = ok && sqlite3_errcode(dst) == SQLITE_OK;
    sqlite3_close(dst);
    return ok;
}

const Account* Store::account(std::int64_t id) const noexcept {
    auto it = std::ranges::find(accounts, id, &Account::id);
    return it == accounts.end() ? nullptr : &*it;
}
const Category* Store::category(std::int64_t id) const noexcept {
    auto it = std::ranges::find(categories, id, &Category::id);
    return it == categories.end() ? nullptr : &*it;
}
const Planned* Store::plan(std::int64_t id) const noexcept {
    auto it = std::ranges::find(planned, id, &Planned::id);
    return it == planned.end() ? nullptr : &*it;
}

const Loan* Store::loan(std::int64_t id) const noexcept {
    auto it = std::ranges::find(loans, id, &Loan::id);
    return it == loans.end() ? nullptr : &*it;
}

} // namespace fin
