#include "engine.hpp"
#include <algorithm>
#include <unordered_map>

namespace fin {

Pace paceFor(const MonthPlan& m, Day today) noexcept {
    Pace p;
    if (ymOfDay(today) != m.ym) return p;
    const int elapsed = int(today - firstDay(m.ym)) + 1;
    if (elapsed < 3) return p;
    p.valid = true;
    p.projectedSpent = m.variableSpent * Money(daysInYM(m.ym)) / elapsed;
    p.projectedEnd = m.free() - p.projectedSpent;
    return p;
}

Day Engine::addMonths(Day d, int k) noexcept {
    const auto c = civilFromDays(d);
    return dayInYM(ymOf(c.y, c.m) + k, c.d);
}

Day Engine::nextDayOfMonth(Day from, unsigned dom) noexcept {
    const YM ym = ymOfDay(from);
    const Day d = dayInYM(ym, dom);
    return d >= from ? d : dayInYM(ym + 1, dom);
}

static std::string withCuota(std::string base, int k, int n) {
    base += " · cuota ";
    base += std::to_string(k);
    base += '/';
    base += std::to_string(n);
    return base;
}

std::vector<MonthPlan> Engine::plan(YM from, int n, Day today, YM detailYM, std::vector<Line>* lines) const {
    const YM cur = ymOfDay(today), to = from + n;
    std::vector<MonthPlan> out(static_cast<size_t>(n));
    for (int i = 0; i < n; ++i) { out[i].ym = from + i; out[i].savings = s_.savingsGoal(); }
    auto in = [&](YM m) { return m >= from && m < to; };
    auto at = [&](YM m) -> MonthPlan& { return out[static_cast<size_t>(m - from)]; };
    const bool wantLines = lines && in(detailYM);
    auto line = [&](YM m, Line&& l) { if (wantLines && m == detailYM) lines->push_back(std::move(l)); };
    auto catName = [&](std::int64_t id, const std::string& note) -> std::string {
        if (!note.empty()) return note;
        const auto* c = s_.category(id);
        return c ? c->name : "Compra";
    };

    // Índices pequeños (pocas decenas de fijos/planes).
    std::unordered_map<std::int64_t, size_t> recIdx;
    recIdx.reserve(s_.recurrings.size());
    for (size_t i = 0; i < s_.recurrings.size(); ++i) recIdx[s_.recurrings[i].id] = i;
    std::vector<Money> recAct(s_.recurrings.size() * n, 0);
    std::vector<std::uint8_t> recHas(s_.recurrings.size() * n, 0);
    std::unordered_map<std::int64_t, YM> purchaseYM;

    // ---- Una sola pasada por movimientos (orden desc: cortamos al pasar la ventana) ----
    const Day cutoff = firstDay(from - 60);  // una compra en 60 cuotas aún alcanza "from"
    const Day upper = lastDay(to - 1);
    for (const Txn& t : s_.txns) {
        if (t.date < cutoff) break;
        if (t.kind == TxnKind::Transfer || t.loan || t.date > upper + 0) {
            if (t.kind != TxnKind::Transfer && t.planned) purchaseYM[t.planned] = ymOfDay(t.date);
            continue;
        }
        const YM m = ymOfDay(t.date);
        if (t.recurring) {
            if (auto it = recIdx.find(t.recurring); it != recIdx.end()) {
                if (in(m)) {
                    const size_t k = it->second * n + static_cast<size_t>(m - from);
                    recAct[k] += t.amount; recHas[k] = 1;
                }
                continue;
            }
        }
        if (t.kind == TxnKind::Income) { if (in(m)) at(m).incomeOther += t.amount; continue; }

        // Gasto
        if (t.planned) {
            purchaseYM[t.planned] = m;
            const auto* p = s_.plan(t.planned);
            if (p && p->mode == PlanMode::SaveUp) {      // pagado con lo reservado
                line(m, {p->name + " (pagado con tu reserva)", 0, LineType::Reserve, true, t.date, t.id});
                continue;
            }
        }
        if (t.installments > 1) {
            const int N = t.installments;
            for (int k = 0; k < N; ++k) {
                const YM mk = m + k;
                if (!in(mk)) continue;
                const Money part = splitPart(t.amount, N, k);
                at(mk).installments += part;
                line(mk, {withCuota(catName(t.category, t.note), k + 1, N), part, LineType::Installment,
                          mk < cur || (mk == cur), 0, t.id});
            }
            continue;
        }
        if (!in(m)) continue;
        if (t.planned) {
            at(m).planned += t.amount;
            const auto* p = s_.plan(t.planned);
            line(m, {p ? p->name : catName(t.category, t.note), t.amount, LineType::Planned, true, t.date, t.id});
            continue;
        }
        at(m).variableSpent += t.amount;
    }

    // ---- Fijos (ingresos y gastos recurrentes) ----
    for (size_t i = 0; i < s_.recurrings.size(); ++i) {
        const Recurring& r = s_.recurrings[i];
        for (YM m = from; m < to; ++m) {
            const size_t k = i * n + static_cast<size_t>(m - from);
            Money amt; bool done = recHas[k];
            if (done) amt = recAct[k];
            else if (m >= cur && r.appliesTo(m)) amt = r.amount;
            else continue;
            auto& mp = at(m);
            const LineType lt = !r.income ? LineType::Fixed : r.passive ? LineType::IncomePassive : LineType::IncomeFixed;
            if (!r.income) mp.fixedExpenses += amt;
            else if (r.passive) mp.incomePassive += amt;
            else mp.incomeFixed += amt;
            line(m, {r.name, amt, lt, done, dayInYM(m, r.day), r.id});
        }
    }

    // ---- Compras planificadas ----
    for (const Planned& p : s_.planned) {
        const auto pit = purchaseYM.find(p.id);
        if (p.mode == PlanMode::SaveUp) {
            YM end = p.targetYM;
            if (p.done && pit != purchaseYM.end()) end = std::min(end, pit->second);
            const YM start = std::min(p.createdYM, end);
            const int cnt = end - start + 1;
            for (YM m = std::max(start, from); m <= end && m < to; ++m) {
                const Money part = splitPart(p.amount, cnt, m - start);
                at(m).reserve += part;
                line(m, {"Ahorro para: " + p.name, part, LineType::Reserve, m < cur, 0, p.id});
            }
            continue;
        }
        if (p.done) continue;  // ya se registró la compra: la cuenta su movimiento
        const YM start = std::max(p.targetYM, cur);  // si se atrasó, cae en el mes actual
        if (p.mode == PlanMode::OneShot) {
            if (in(start)) { at(start).planned += p.amount; line(start, {p.name, p.amount, LineType::Planned, false, 0, p.id}); }
        } else {
            const int N = std::max<int>(1, p.installments);
            for (int k = 0; k < N; ++k) {
                const YM m = start + k;
                if (!in(m)) continue;
                const Money part = splitPart(p.amount, N, k);
                at(m).installments += part;
                line(m, {withCuota(p.name, k + 1, N), part, LineType::Installment, false, 0, p.id});
            }
        }
    }

    if (wantLines && s_.savingsGoal() > 0)
        lines->push_back({"Meta de ahorro", s_.savingsGoal(), LineType::Savings, detailYM < cur, 0, 0});
    if (wantLines)
        std::ranges::stable_sort(*lines, {}, [](const Line& l) { return int(l.type); });
    return out;
}

std::vector<CategorySpend> Engine::spendByCategory(YM ym) const {
    std::unordered_map<std::int64_t, Money> spent;
    const Day lo = firstDay(ym - 60), hi = lastDay(ym);
    for (const Txn& t : s_.txns) {
        if (t.date < lo) break;
        if (t.kind != TxnKind::Expense || t.loan || t.date > hi) continue;
        if (t.planned) if (auto* p = s_.plan(t.planned); p && p->mode == PlanMode::SaveUp) continue;
        const YM m = ymOfDay(t.date);
        if (t.installments > 1) {
            const int k = ym - m;
            if (k >= 0 && k < t.installments) spent[t.category] += splitPart(t.amount, t.installments, k);
        } else if (m == ym) spent[t.category] += t.amount;
    }
    std::vector<CategorySpend> out;
    for (const auto& c : s_.categories) {
        if (c.income || c.archived) continue;
        const Money s = spent.contains(c.id) ? spent[c.id] : 0;
        if (s > 0 || c.budget > 0) out.push_back({c.id, s, c.budget});
    }
    if (spent.contains(0) && spent[0] > 0) out.push_back({0, spent[0], 0});
    std::ranges::sort(out, std::greater{}, &CategorySpend::spent);
    return out;
}

std::vector<CardStatus> Engine::cards(Day today) const {
    std::vector<CardStatus> out;
    for (const auto& a : s_.accounts) {
        if (a.kind != AccountKind::Credit || a.archived) continue;
        CardStatus cs;
        cs.account = a.id;
        cs.debt = std::max<Money>(0, -a.balance);
        cs.limit = a.creditLimit;
        cs.available = a.creditLimit ? a.creditLimit - cs.debt : 0;
        if (a.closeDay && a.dueDay) {
            const Day nextClose = nextDayOfMonth(today, a.closeDay);
            const Day lastClose = dayInYM(ymOfDay(nextClose) - 1, a.closeDay);
            const Day prevClose = dayInYM(ymOfDay(lastClose) - 1, a.closeDay);
            auto dueAfter = [&](Day close) { return nextDayOfMonth(close + 1, a.dueDay); };
            const Day lastDue = dueAfter(lastClose);
            Day cStart, cEnd, payFrom;
            if (today <= lastDue) { cStart = prevClose; cEnd = lastClose; cs.nextDue = lastDue; payFrom = lastClose + 1; }
            else { cStart = lastClose; cEnd = nextClose; cs.nextDue = dueAfter(nextClose); payFrom = lastDue + 1; }
            cs.nextClose = nextClose;
            Money charges = 0, paid = 0;
            const Day cutoff = addMonths(cStart, -60);
            for (const Txn& t : s_.txns) {
                if (t.date < cutoff) break;
                if (t.kind == TxnKind::Expense && t.account == a.id) {
                    if (t.date > lastClose && t.date <= today) cs.cycleSpent += t.amount;
                    for (int k = 0; k < t.installments; ++k) {
                        const Day dk = k ? addMonths(t.date, k) : t.date;
                        if (dk > cStart && dk <= cEnd) charges += splitPart(t.amount, t.installments, k);
                    }
                } else if (t.date >= payFrom &&
                           ((t.kind == TxnKind::Transfer && t.toAccount == a.id) ||
                            (t.kind == TxnKind::Income && t.account == a.id))) {
                    paid += t.amount;
                }
            }
            cs.statement = std::clamp<Money>(charges - paid, 0, cs.debt);
        }
        out.push_back(cs);
    }
    return out;
}

Simulation Engine::simulate(Money amount, YM target, Day today) const {
    Simulation r;
    const YM cur = ymOfDay(today);
    if (target < cur) target = cur;
    r.months = target - cur + 1;
    const auto p = plan(cur, r.months + 12, today);
    auto freeAt = [&](YM m) { return p[static_cast<size_t>(m - cur)].free(); };
    r.oneShotLeft = freeAt(target) - amount;
    r.saveUpPerMonth = (amount + r.months - 1) / r.months;
    r.saveUpWorstLeft = INT64_MAX;
    for (int k = 0; k < r.months; ++k)
        r.saveUpWorstLeft = std::min(r.saveUpWorstLeft, freeAt(cur + k) - splitPart(amount, r.months, k));
    r.cuota3 = (amount + 2) / 3; r.cuota6 = (amount + 5) / 6; r.cuota12 = (amount + 11) / 12;
    r.cuotaWorstLeft6 = INT64_MAX;
    for (int k = 0; k < 6; ++k)
        r.cuotaWorstLeft6 = std::min(r.cuotaWorstLeft6, freeAt(target + k) - splitPart(amount, 6, k));
    return r;
}

} // namespace fin
