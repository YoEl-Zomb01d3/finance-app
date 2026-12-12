// Persistencia: un archivo SQLite (sin servidor). Todo se carga en memoria al abrir
// (miles de movimientos = pocos MB) y cada cambio se escribe al disco con sentencias
// preparadas en caché. Leer = acceso a vector; escribir = 1 INSERT/UPDATE.
#pragma once
#include "types.hpp"
#include <memory>
#include <string_view>
#include <span>

struct sqlite3;
struct sqlite3_stmt;

namespace fin {

class Stmt {
public:
    Stmt() = default;
    Stmt(sqlite3* db, std::string_view sql);
    ~Stmt();
    Stmt(Stmt&& o) noexcept : s_(o.s_) { o.s_ = nullptr; }
    Stmt& operator=(Stmt&& o) noexcept;
    Stmt(const Stmt&) = delete;
    Stmt& operator=(const Stmt&) = delete;

    Stmt& bind(int i, std::int64_t v);
    Stmt& bind(int i, std::string_view v);
    Stmt& bindNull(int i);
    Stmt& bindOpt(int i, std::int64_t v) { return v ? bind(i, v) : bindNull(i); }
    bool  step();            // true = hay fila
    void  exec();            // step + reset
    void  reset();
    std::int64_t i64(int c) const;
    std::string  text(int c) const;
private:
    sqlite3_stmt* s_ = nullptr;
};

class Store {
public:
    explicit Store(const std::string& path);
    ~Store();

    // Datos en memoria (ordenados: txns por fecha desc, id desc).
    std::vector<Account>   accounts;
    std::vector<Category>  categories;
    std::vector<Txn>       txns;
    std::vector<Recurring> recurrings;
    std::vector<Planned>   planned;
    std::vector<Loan>      loans;     // por fecha desc

    Money savingsGoal() const noexcept { return savingsGoal_; }
    void  setSavingsGoal(Money m);
    std::string meta(std::string_view key, std::string_view def = {}) const;
    void  setMeta(std::string_view key, std::string_view value);

    std::int64_t save(Account& a);
    std::int64_t save(Category& c);
    std::int64_t save(Txn& t);
    std::int64_t save(Recurring& r);
    std::int64_t save(Planned& p);
    std::int64_t save(Loan& l);
    void removeLoan(std::int64_t id);  // borra también sus movimientos
    void removeTxn(std::int64_t id);
    void removeRecurring(std::int64_t id);
    void removePlanned(std::int64_t id);
    void archiveAccount(std::int64_t id, bool archived);

    void recomputeBalances();         // O(n) sobre movimientos
    bool backupTo(const std::string& file);  // copia en caliente (API backup de SQLite)

    const Account*  account(std::int64_t id) const noexcept;
    const Category* category(std::int64_t id) const noexcept;
    const Planned*  plan(std::int64_t id) const noexcept;
    const Loan*     loan(std::int64_t id) const noexcept;

    void begin();
    void commit();

private:
    void migrate();
    void seed();
    void loadAll();
    void insertSortedTxn(const Txn& t);

    sqlite3* db_ = nullptr;
    Money savingsGoal_ = 0;
    Stmt insTxn_, updTxn_, delTxn_;
};

} // namespace fin
