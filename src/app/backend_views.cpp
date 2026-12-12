// Conversión de datos del núcleo a listas/mapas para QML.
#include "backend.hpp"
#include "core/loans.hpp"
#include "core/quick.hpp"
#include <QHash>
#include <algorithm>

using namespace fin;
using namespace ui;

// ---------- Listas ----------
QVariantMap Backend::accountMap(const Account& a) const {
    return {{"id", qint64(a.id)}, {"name", qs(a.name)}, {"kind", int(a.kind)}, {"balance", qint64(a.balance)},
            {"opening", qint64(a.opening)}, {"spendable", a.spendable}, {"limit", qint64(a.creditLimit)},
            {"closeDay", a.closeDay}, {"dueDay", a.dueDay}, {"archived", a.archived},
            {"color", colorHex(a.color)}, {"currency", qs(a.currency)}};
}
QVariantList Backend::buildAccounts() const {
    QVariantList l;
    for (const auto& a : store_->accounts) if (!a.archived) l.push_back(accountMap(a));
    for (const auto& a : store_->accounts) if (a.archived) l.push_back(accountMap(a));
    return l;
}
QVariantList Backend::buildCategories() const {
    QVariantList l;
    for (const auto& c : store_->categories)
        l.push_back(QVariantMap{{"id", qint64(c.id)}, {"name", qs(c.name)}, {"income", c.income},
                                {"budget", qint64(c.budget)}, {"archived", c.archived}});
    return l;
}
QVariantList Backend::buildRecurrings() const {
    QVariantList l;
    for (const auto& r : store_->recurrings) {
        const auto* a = store_->account(r.account);
        const auto* c = store_->category(r.category);
        l.push_back(QVariantMap{
            {"id", qint64(r.id)}, {"name", qs(r.name)}, {"income", r.income}, {"passive", r.passive},
            {"type", r.income ? (r.passive ? 1 : 0) : 2}, {"amount", qint64(r.amount)},
            {"account", qint64(r.account)}, {"accountName", a ? qs(a->name) : QString()},
            {"category", qint64(r.category)}, {"categoryName", c ? qs(c->name) : QString()},
            {"day", r.day}, {"monthMask", r.monthMask}, {"startYM", r.startYM}, {"endYM", r.endYM},
            {"active", r.active},
            {"schedule", monthsText(r.monthMask) + (r.day >= 31 ? QStringLiteral(" · último día") : QStringLiteral(" · día %1").arg(r.day)) +
                         (r.endYM ? QStringLiteral(" · hasta ") + monthName(r.endYM, true) + " " + QString::number(ymYear(r.endYM)) : QString())}});
    }
    return l;
}
QVariantList Backend::buildPlanned() const {
    QVariantList l;
    for (const auto& p : store_->planned) {
        Money per = 0; QString detail;
        if (p.mode == PlanMode::SaveUp) {
            const int cnt = std::max(1, p.targetYM - p.createdYM + 1);
            per = (p.amount + cnt - 1) / cnt;
            detail = QStringLiteral("Ahorras %1/mes durante %2 meses").arg(money(per)).arg(cnt);
        } else if (p.mode == PlanMode::Installments) {
            per = (p.amount + p.installments - 1) / std::max<int>(1, p.installments);
            detail = QStringLiteral("%1 cuotas de %2").arg(p.installments).arg(money(per));
        } else {
            per = p.amount;
            detail = QStringLiteral("Pago único");
        }
        l.push_back(QVariantMap{
            {"id", qint64(p.id)}, {"name", qs(p.name)}, {"amount", qint64(p.amount)}, {"targetYM", p.targetYM},
            {"targetLabel", monthName(p.targetYM)}, {"mode", int(p.mode)}, {"installments", p.installments},
            {"account", qint64(p.account)}, {"category", qint64(p.category)}, {"done", p.done},
            {"perMonth", qint64(per)}, {"detail", detail}});
    }
    return l;
}
QVariantMap Backend::buildTotals() const {
    Money liquid = 0, restricted = 0, debt = 0;
    for (const auto& a : store_->accounts) {
        if (a.archived) continue;
        if (a.kind == AccountKind::Credit) debt += std::max<Money>(0, -a.balance);
        else if (a.spendable) liquid += a.balance;
        else restricted += a.balance;
    }
    const auto lt = fin::loanTotals(loanStatuses(*store_, fin::today()));
    return {{"liquid", qint64(liquid)}, {"restricted", qint64(restricted)}, {"debt", qint64(debt)},
            {"owedToMe", qint64(lt.owedToMe)}, {"iOwe", qint64(lt.iOwe)},
            // Patrimonio: lo que tienes + lo que te deben − lo que debes (tarjetas y préstamos)
            {"net", qint64(liquid + restricted - debt + lt.owedToMe - lt.iOwe)}};
}

// ---------- Préstamos ----------
void Backend::buildLoans(QVariantList& out, QVariantMap& totals, QVariantList& people) const {
    const Day td = fin::today();
    const auto st = loanStatuses(*store_, td);
    out.reserve(qsizetype(st.size()));
    struct P { Money net = 0; int open = 0; bool overdue = false; };
    QHash<QString, P> byPerson;
    QStringList order;
    for (const auto& x : st) {
        const Loan& l = *x.loan;
        QString dueText;
        if (l.due && !x.settled) {
            const int d = x.daysToDue;
            dueText = d < 0 ? QStringLiteral("venció hace %1 %2").arg(-d).arg(-d == 1 ? "día" : "días")
                    : d == 0 ? QStringLiteral("vence hoy")
                    : d == 1 ? QStringLiteral("vence mañana")
                    : QStringLiteral("vence %1 · en %2 días").arg(prettyDate(l.due, true)).arg(d);
        }
        out.push_back(QVariantMap{
            {"id", qint64(l.id)}, {"person", qs(l.person)}, {"lent", l.lent},
            {"date", dateText(l.date)}, {"dateLabel", prettyDate(l.date, true)},
            {"due", l.due ? dateText(l.due) : QString()}, {"dueText", dueText}, {"daysToDue", x.daysToDue},
            {"note", qs(l.note)}, {"closed", l.closed}, {"settled", x.settled}, {"overdue", x.overdue},
            {"principal", qint64(x.principal)}, {"returned", qint64(x.returned)}, {"pending", qint64(x.pending)},
            {"progress", x.principal > 0 ? double(x.returned) / double(x.principal) : 0.0},
            {"moves", x.moves}, {"opening", qint64(l.opening)}});
        const QString key = qs(l.person).trimmed();
        if (!byPerson.contains(key)) order << key;
        P& p = byPerson[key];
        if (!x.settled) { p.net += l.lent ? x.pending : -x.pending; ++p.open; p.overdue |= x.overdue; }
    }
    const auto t = fin::loanTotals(st);
    totals = {{"owedToMe", qint64(t.owedToMe)}, {"iOwe", qint64(t.iOwe)}, {"net", qint64(t.owedToMe - t.iOwe)},
              {"overdue", t.overdue}, {"open", t.open}};
    for (const auto& name : order) {
        const P& p = byPerson[name];
        if (!p.open) continue;
        people.push_back(QVariantMap{{"person", name}, {"net", qint64(p.net)}, {"open", p.open}, {"overdue", p.overdue}});
    }
    std::ranges::sort(people, [](const QVariant& a, const QVariant& b) {
        return std::abs(a.toMap().value("net").toLongLong()) > std::abs(b.toMap().value("net").toLongLong());
    });
}

QVariantList Backend::loanHistory(qint64 id) const {
    QVariantList out;
    const auto* l = store_->loan(id);
    if (!l) return out;
    if (l->opening > 0)
        out.push_back(QVariantMap{{"id", 0}, {"repay", false}, {"amount", qint64(l->opening)},
                                  {"date", prettyDate(l->date, true)}, {"account", QStringLiteral("sin cuenta")}, {"note", QString()}});
    for (auto it = store_->txns.rbegin(); it != store_->txns.rend(); ++it) {   // del más antiguo al más nuevo
        if (it->loan != id) continue;
        const auto* a = store_->account(it->account);
        out.push_back(QVariantMap{{"id", qint64(it->id)}, {"repay", it->kind == repayKind(*l)},
                                  {"amount", qint64(it->amount)}, {"date", prettyDate(it->date, true)},
                                  {"account", a ? qs(a->name) : QString()}, {"accountId", qint64(it->account)},
                                  {"note", qs(it->note)}});
    }
    return out;
}

// ---------- Registro rápido: frecuentes ----------
QVariantList Backend::buildFrequents() const {
    QVariantList out;
    for (const auto& f : frequentEntries(*store_, fin::today())) {
        const auto* c = store_->category(f.txn.category);
        out.push_back(QVariantMap{{"text", qs(f.text)}, {"count", f.count}, {"note", qs(f.txn.note)},
                                  {"amount", money(f.txn.amount)}, {"income", f.txn.kind == TxnKind::Income},
                                  {"category", c ? qs(c->name) : QString()}});
    }
    return out;
}
