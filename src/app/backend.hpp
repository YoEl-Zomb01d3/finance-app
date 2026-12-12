// Puente entre el núcleo C++ y la interfaz QML. La UI nunca toca SQLite: llama a estos
// métodos, el núcleo recalcula (microsegundos) y solo se avisa a QML de los datos que cambiaron.
#pragma once
#include <QObject>
#include <QAbstractListModel>
#include <QVariantList>
#include <QVariantMap>
#include <QQmlEngine>
#include <memory>
#include <optional>
#include "core/engine.hpp"
#include "format.hpp"
#include "txnmodel.hpp"

class Backend : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(int month READ month WRITE setMonth NOTIFY monthChanged)
    Q_PROPERTY(int currentMonth READ currentMonth NOTIFY monthChanged)
    Q_PROPERTY(QString monthLabel READ monthLabel NOTIFY monthChanged)
    Q_PROPERTY(QVariantMap summary READ summary NOTIFY summaryChanged)
    Q_PROPERTY(QVariantList lines READ lines NOTIFY linesChanged)
    Q_PROPERTY(QVariantList projection READ projection NOTIFY projectionChanged)
    Q_PROPERTY(QVariantList accounts READ accounts NOTIFY accountsChanged)
    Q_PROPERTY(QVariantList categories READ categories NOTIFY categoriesChanged)
    Q_PROPERTY(QVariantList recurrings READ recurrings NOTIFY recurringsChanged)
    Q_PROPERTY(QVariantList planned READ planned NOTIFY plannedChanged)
    Q_PROPERTY(QVariantList cards READ cards NOTIFY cardsChanged)
    Q_PROPERTY(QVariantList categorySpend READ categorySpend NOTIFY categorySpendChanged)
    Q_PROPERTY(QVariantList pending READ pending NOTIFY pendingChanged)
    Q_PROPERTY(QVariantMap totals READ totals NOTIFY accountsChanged)
    Q_PROPERTY(QVariantList loans READ loans NOTIFY loansChanged)
    Q_PROPERTY(QVariantMap loanTotals READ loanTotals NOTIFY loansChanged)
    Q_PROPERTY(QVariantList people READ people NOTIFY loansChanged)
    Q_PROPERTY(QVariantList frequents READ frequents NOTIFY frequentsChanged)
    Q_PROPERTY(QStringList quickPins READ quickPins NOTIFY frequentsChanged)
    Q_PROPERTY(QString savingsGoal READ savingsGoal NOTIFY savingsGoalChanged)
    Q_PROPERTY(bool dark READ dark WRITE setDark NOTIFY darkChanged)
    Q_PROPERTY(QString dbPath READ dbPath CONSTANT)
    Q_PROPERTY(TxnModel* txns READ txns CONSTANT)
    Q_PROPERTY(qint64 txnAccount READ txnAccount WRITE setTxnAccount NOTIFY filterChanged)
    Q_PROPERTY(QString txnQuery READ txnQuery WRITE setTxnQuery NOTIFY filterChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY errorChanged)

public:
    explicit Backend(const QString& dbPath, QObject* parent = nullptr);
    ~Backend() override;
    static Backend* create(QQmlEngine*, QJSEngine*);
    static inline Backend* instance = nullptr;

    int month() const { return month_; }
    void setMonth(int ym);
    int currentMonth() const;
    QString monthLabel() const { return monthName(month_); }
    QVariantMap summary() const { return summary_; }
    QVariantList lines() const { return lines_; }
    QVariantList projection() const { return projection_; }
    QVariantList accounts() const { return accounts_; }
    QVariantList categories() const { return categories_; }
    QVariantList recurrings() const { return recurrings_; }
    QVariantList planned() const { return planned_; }
    QVariantList cards() const { return cards_; }
    QVariantList categorySpend() const { return categorySpend_; }
    QVariantList pending() const { return pending_; }
    QVariantMap totals() const { return totals_; }
    QVariantList loans() const { return loans_; }
    QVariantMap loanTotals() const { return loanTotals_; }
    QVariantList people() const { return people_; }
    QVariantList frequents() const { return frequents_; }
    QStringList quickPins() const { return quickPins_; }
    QString savingsGoal() const { return savingsGoal_; }
    bool dark() const { return dark_; }
    void setDark(bool d);
    QString dbPath() const { return dbPath_; }
    TxnModel* txns() const { return txnModel_; }
    qint64 txnAccount() const { return txnAccount_; }
    void setTxnAccount(qint64 id);
    QString txnQuery() const { return txnQuery_; }
    void setTxnQuery(const QString& q);
    QString lastError() const { return lastError_; }

    // Utilidades para la UI
    Q_INVOKABLE static QString money(qint64 cents, bool sign = false) { return ui::money(cents, sign); }
    Q_INVOKABLE static qint64 parseMoney(const QString& text) { return ui::parseMoney(text); }
    Q_INVOKABLE static QString monthName(int ym, bool shortName = false) { return ui::monthName(ym, shortName); }
    Q_INVOKABLE static QString dateText(int day) { return ui::dateText(day); }
    Q_INVOKABLE static int parseDate(const QString& text) { return ui::parseDate(text); }
    Q_INVOKABLE static QString prettyDate(int day, bool withYear = false) { return ui::prettyDate(day, withYear); }
    Q_INVOKABLE static int ymOf(int day) { return fin::ymOfDay(day); }
    Q_INVOKABLE static int dayOf(int ym, int d) { return fin::dayInYM(ym, unsigned(d)); }
    Q_INVOKABLE static int daysIn(int ym) { return int(fin::daysInYM(ym)); }
    Q_INVOKABLE static int weekday(int day) { return ((day % 7) + 7 + 4) % 7; }  // 0 = domingo
    Q_INVOKABLE int today() const;

    // Acciones (devuelven true si se guardó; si no, lastError explica)
    Q_INVOKABLE bool saveTxn(const QVariantMap& m);
    Q_INVOKABLE void removeTxn(qint64 id);
    Q_INVOKABLE void undo();
    Q_INVOKABLE QVariantMap txn(qint64 id) const;
    Q_INVOKABLE bool saveAccount(const QVariantMap& m);
    Q_INVOKABLE void archiveAccount(qint64 id, bool archived);
    Q_INVOKABLE bool saveCategory(const QVariantMap& m);
    Q_INVOKABLE bool saveRecurring(const QVariantMap& m);
    Q_INVOKABLE void removeRecurring(qint64 id);
    Q_INVOKABLE bool registerRecurring(qint64 id, const QString& amountText);
    Q_INVOKABLE bool savePlanned(const QVariantMap& m);
    Q_INVOKABLE void removePlanned(qint64 id);
    Q_INVOKABLE bool buyPlanned(qint64 id);
    Q_INVOKABLE QVariantMap simulate(const QString& amountText, int ym) const;
    Q_INVOKABLE bool setSavingsGoal(const QString& text);
    Q_INVOKABLE bool backup(const QUrl& file);
    // Registro rápido: "35.50 almuerzo efectivo ayer"
    Q_INVOKABLE QVariantMap quickPreview(const QString& text) const;
    Q_INVOKABLE bool quickAdd(const QString& text);
    Q_INVOKABLE bool pinQuick(const QString& text);       // guardar frase como atajo fijo
    Q_INVOKABLE void unpinQuick(const QString& text);
    // Préstamos
    Q_INVOKABLE bool saveLoan(const QVariantMap& m);      // nuevo o editar datos (persona, fecha, nota…)
    Q_INVOKABLE bool loanMove(const QVariantMap& m);      // {loan, repay:bool, amount, account, date, note}
    Q_INVOKABLE void closeLoan(qint64 id, bool closed);
    Q_INVOKABLE void removeLoan(qint64 id);
    Q_INVOKABLE QVariantList loanHistory(qint64 id) const;
    // Exportar los movimientos del mes visible a CSV (Excel / Sheets)
    Q_INVOKABLE bool exportCsv(const QUrl& file);
    Q_INVOKABLE void prevMonth() { setMonth(month_ - 1); }
    Q_INVOKABLE void nextMonth() { setMonth(month_ + 1); }
    Q_INVOKABLE void goToday() { setMonth(currentMonth()); }

signals:
    // Una señal por dato: QML solo re-evalúa lo que de verdad cambió.
    void monthChanged();
    void summaryChanged();
    void linesChanged();
    void projectionChanged();
    void accountsChanged();
    void categoriesChanged();
    void recurringsChanged();
    void plannedChanged();
    void loansChanged();
    void frequentsChanged();
    void cardsChanged();
    void categorySpendChanged();
    void pendingChanged();
    void savingsGoalChanged();
    void filterChanged();
    void darkChanged();
    void errorChanged();
    void toast(const QString& text);
    void undoable(const QString& text);

private:
    void recompute();
    bool fail(const QString& msg);
    // Ejecuta una acción; si sale bien recalcula, si lanza error lo muestra (nunca cae la app).
    template <class F> bool guarded(F&& f) {
        try {
            if (!f()) return false;
            if (!lastError_.isEmpty()) { lastError_.clear(); emit errorChanged(); }
            recompute();
            return true;
        } catch (const std::exception& e) {
            return fail(QString::fromUtf8(e.what()));
        }
    }
    QVariantMap accountMap(const fin::Account& a) const;
    QVariantList buildAccounts() const;
    QVariantList buildCategories() const;
    QVariantList buildRecurrings() const;
    QVariantList buildPlanned() const;
    QVariantMap buildTotals() const;
    void buildLoans(QVariantList& loans, QVariantMap& totals, QVariantList& people) const;
    QVariantList buildFrequents() const;

    std::unique_ptr<fin::Store> store_;
    std::unique_ptr<fin::Engine> engine_;
    TxnModel* txnModel_ = nullptr;
    QString dbPath_, lastError_, txnQuery_;
    int month_ = 0;
    qint64 txnAccount_ = 0;
    bool dark_ = true;
    QVariantMap summary_, totals_;
    QVariantList accounts_, categories_, recurrings_, planned_, loans_, people_, frequents_;
    QVariantMap loanTotals_;
    QStringList quickPins_;
    QString savingsGoal_;
    int lastMonth_ = -1;
    QVariantList lines_, projection_, cards_, categorySpend_, pending_;
    std::optional<fin::Txn> lastDeleted_;
};
