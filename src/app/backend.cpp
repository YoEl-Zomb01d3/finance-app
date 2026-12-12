// Estado de la app (mes, filtros, tema) y recálculo de todo lo que ve la interfaz.
#include "backend.hpp"
#include <algorithm>
#include <unordered_set>

using namespace fin;
using namespace ui;

// =================== Backend ===================
Backend::Backend(const QString& dbPath, QObject* parent)
    : QObject(parent), store_(std::make_unique<Store>(dbPath.toStdString())),
      engine_(std::make_unique<Engine>(*store_)), dbPath_(dbPath) {
    instance = this;
    txnModel_ = new TxnModel(*store_, this);
    dark_ = store_->meta("dark", "1") == "1";
    month_ = currentMonth();
    recompute();
}

Backend::~Backend() { instance = nullptr; }

Backend* Backend::create(QQmlEngine*, QJSEngine*) {
    QJSEngine::setObjectOwnership(instance, QJSEngine::CppOwnership);
    return instance;
}

int Backend::today() const { return fin::today(); }
int Backend::currentMonth() const { return ymOfDay(fin::today()); }

void Backend::setMonth(int ym) { if (ym != month_) { month_ = ym; recompute(); } }
void Backend::setDark(bool d) {
    if (d == dark_) return;
    dark_ = d;
    store_->setMeta("dark", d ? "1" : "0");
    emit darkChanged();
}
void Backend::setTxnAccount(qint64 id) {
    if (id == txnAccount_) return;
    txnAccount_ = id;
    txnModel_->refresh(month_, txnAccount_, txnQuery_);
    emit filterChanged();
}
void Backend::setTxnQuery(const QString& q) {
    if (q == txnQuery_) return;
    txnQuery_ = q.trimmed();
    txnModel_->refresh(month_, txnAccount_, txnQuery_);
    emit filterChanged();
}

bool Backend::fail(const QString& msg) {
    lastError_ = msg;
    emit errorChanged();
    emit toast(msg);
    return false;
}


// ---------- Recalcular ----------
void Backend::recompute() {
    const Day td = fin::today();
    const YM cur = ymOfDay(td);
    const YM from = std::min<YM>(month_, cur), to = std::max<YM>(month_ + 1, cur + 12);
    std::vector<Line> ls;
    const auto plans = engine_->plan(from, to - from, td, month_, &ls);
    const MonthPlan& mp = plans[size_t(month_ - from)];

    int daysLeft = 0;
    if (month_ == cur) daysLeft = int(lastDay(cur) - td + 1);
    else if (month_ > cur) daysLeft = int(daysInYM(month_));
    const Money remaining = mp.remaining();
    const Money freeAmt = mp.free();
    const Pace pace = paceFor(mp, td);
    QString status = remaining < 0 ? "over" : (freeAmt > 0 && remaining * 100 < freeAmt * 15) ? "tight" : "ok";
    // Gasto del día a día por fecha (para el mapa de puntos): sin préstamos, fijos ni reservas.
    QVariantList daily;
    {
        const Day lo = firstDay(month_), hi = lastDay(month_);
        std::vector<qint64> d(size_t(hi - lo + 1), 0);
        for (const Txn& t : store_->txns) {
            if (t.date > hi) continue;
            if (t.date < lo) break;                          // orden descendente
            if (t.kind != TxnKind::Expense || t.loan || t.recurring || t.planned) continue;
            d[size_t(t.date - lo)] += t.installments > 1 ? splitPart(t.amount, t.installments, 0) : t.amount;
        }
        daily.reserve(qsizetype(d.size()));
        for (auto v : d) daily.push_back(v);
    }
    QVariantMap summary{
        {"daily", daily}, {"firstWeekday", ((firstDay(month_) % 7) + 7 + 4) % 7},
        {"todayIndex", month_ == cur ? int(td - firstDay(cur)) : month_ < cur ? 99 : -1},
        {"income", qint64(mp.income())}, {"incomeFixed", qint64(mp.incomeFixed)},
        {"incomePassive", qint64(mp.incomePassive)}, {"incomeOther", qint64(mp.incomeOther)},
        {"fixed", qint64(mp.fixedExpenses)}, {"installments", qint64(mp.installments)},
        {"planned", qint64(mp.planned)}, {"reserve", qint64(mp.reserve)}, {"savings", qint64(mp.savings)},
        {"commitments", qint64(mp.commitments())}, {"free", qint64(freeAmt)},
        {"spent", qint64(mp.variableSpent)}, {"remaining", qint64(remaining)},
        {"perDay", qint64(daysLeft > 0 ? std::max<Money>(0, remaining) / daysLeft : 0)},
        {"daysLeft", daysLeft}, {"status", status}, {"isCurrent", month_ == cur},
        {"isPast", month_ < cur},
        {"paceValid", pace.valid}, {"paceEnd", qint64(pace.projectedEnd)}, {"paceSpent", qint64(pace.projectedSpent)},
        {"spentRatio", freeAmt > 0 ? std::clamp(double(mp.variableSpent) / double(freeAmt), 0.0, 1.0) : (mp.variableSpent > 0 ? 1.0 : 0.0)},
    };

    QVariantList lines;
    for (const auto& l : ls)
        lines.push_back(QVariantMap{{"name", qs(l.name)}, {"amount", qint64(l.amount)}, {"type", int(l.type)},
                                     {"done", l.done}, {"date", l.date ? prettyDate(l.date) : QString()}});

    QVariantList projection;
    Money maxAbs = 1;
    for (YM m = cur; m < cur + 12; ++m) maxAbs = std::max<Money>(maxAbs, std::abs(plans[size_t(m - from)].free()));
    for (YM m = cur; m < cur + 12; ++m) {
        const auto& p = plans[size_t(m - from)];
        projection.push_back(QVariantMap{{"ym", m}, {"label", monthName(m, true)}, {"free", qint64(p.free())},
                                          {"income", qint64(p.income())}, {"commitments", qint64(p.commitments())},
                                          {"ratio", double(p.free()) / double(maxAbs)}, {"selected", m == month_}});
    }

    QVariantList cards;
    for (const auto& c : engine_->cards(td)) {
        const auto* a = store_->account(c.account);
        cards.push_back(QVariantMap{
            {"account", qint64(c.account)}, {"name", qs(a->name)}, {"color", colorHex(a->color)},
            {"debt", qint64(c.debt)}, {"available", qint64(c.available)}, {"limit", qint64(c.limit)},
            {"statement", qint64(c.statement)}, {"cycleSpent", qint64(c.cycleSpent)},
            {"nextClose", c.nextClose ? prettyDate(c.nextClose) : QString()},
            {"nextDue", c.nextDue ? prettyDate(c.nextDue) : QString()},
            {"dueInDays", c.nextDue ? int(c.nextDue - td) : -1},
            {"usage", c.limit > 0 ? std::clamp(double(c.debt) / double(c.limit), 0.0, 1.0) : 0.0}});
    }

    QVariantList categorySpend;
    for (const auto& cs : engine_->spendByCategory(month_)) {
        const auto* c = store_->category(cs.category);
        categorySpend.push_back(QVariantMap{
            {"id", qint64(cs.category)}, {"name", c ? qs(c->name) : QStringLiteral("Sin categoría")},
            {"spent", qint64(cs.spent)}, {"budget", qint64(cs.budget)},
            {"ratio", cs.budget > 0 ? double(cs.spent) / double(cs.budget) : 0.0}});
    }

    // Pendientes: fijos de este mes sin registrar + compras planificadas que ya tocan.
    QVariantList pending;
    if (month_ <= cur) {
        std::unordered_set<std::int64_t> registered;
        const Day a = firstDay(month_), b = lastDay(month_);
        for (const auto& t : store_->txns) {
            if (t.date < a) break;
            if (t.date <= b && t.recurring) registered.insert(t.recurring);
        }
        for (const auto& r : store_->recurrings) {
            if (!r.appliesTo(month_) || registered.contains(r.id)) continue;
            const Day d = dayInYM(month_, r.day);
            pending.push_back(QVariantMap{{"kind", "recurring"}, {"id", qint64(r.id)}, {"name", qs(r.name)},
                                           {"amount", qint64(r.amount)}, {"income", r.income},
                                           {"date", prettyDate(d)}, {"overdue", d < td}});
        }
    }
    for (const auto& p : store_->planned) {
        if (p.done || p.targetYM > month_ || month_ != cur) continue;
        pending.push_back(QVariantMap{{"kind", "planned"}, {"id", qint64(p.id)}, {"name", qs(p.name)},
                                       {"amount", qint64(p.amount)}, {"income", false},
                                       {"date", monthName(p.targetYM)}, {"overdue", p.targetYM < cur}});
    }

    txnModel_->refresh(month_, txnAccount_, txnQuery_);

    // Emitir solo lo que cambió (comparar listas pequeñas cuesta menos que re-evaluar la UI).
    auto upd = [this](auto& field, auto&& value, void (Backend::*sig)()) {
        if (field != value) { field = std::move(value); emit (this->*sig)(); }
    };
    if (lastMonth_ != month_) { lastMonth_ = month_; emit monthChanged(); }
    upd(summary_, std::move(summary), &Backend::summaryChanged);
    upd(lines_, std::move(lines), &Backend::linesChanged);
    upd(projection_, std::move(projection), &Backend::projectionChanged);
    upd(cards_, std::move(cards), &Backend::cardsChanged);
    upd(categorySpend_, std::move(categorySpend), &Backend::categorySpendChanged);
    upd(pending_, std::move(pending), &Backend::pendingChanged);
    if (QVariantList v = buildAccounts(); v != accounts_) { accounts_ = std::move(v); totals_ = buildTotals(); emit accountsChanged(); }
    else if (QVariantMap t = buildTotals(); t != totals_) { totals_ = std::move(t); emit accountsChanged(); }
    upd(categories_, buildCategories(), &Backend::categoriesChanged);
    upd(recurrings_, buildRecurrings(), &Backend::recurringsChanged);
    upd(planned_, buildPlanned(), &Backend::plannedChanged);
    {
        QVariantList l, people; QVariantMap t;
        buildLoans(l, t, people);
        if (l != loans_ || t != loanTotals_) {
            loans_ = std::move(l); loanTotals_ = std::move(t); people_ = std::move(people);
            emit loansChanged();
        }
    }
    {
        QStringList pins = QString::fromStdString(store_->meta("quick_pins")).split('\n', Qt::SkipEmptyParts);
        QVariantList fr = buildFrequents();
        if (pins != quickPins_ || fr != frequents_) { quickPins_ = std::move(pins); frequents_ = std::move(fr); emit frequentsChanged(); }
    }
    upd(savingsGoal_, money(store_->savingsGoal()), &Backend::savingsGoalChanged);
}
