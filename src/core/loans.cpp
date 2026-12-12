#include "loans.hpp"
#include <algorithm>
#include <unordered_map>

namespace fin {

std::vector<LoanStatus> loanStatuses(const Store& s, Day today) {
    std::unordered_map<std::int64_t, size_t> idx;
    idx.reserve(s.loans.size());
    std::vector<LoanStatus> out(s.loans.size());
    for (size_t i = 0; i < s.loans.size(); ++i) {
        const Loan& l = s.loans[i];
        out[i].loan = &l;
        out[i].principal = l.opening;
        out[i].lastMove = l.date;
        idx[l.id] = i;
    }
    if (!out.empty())
        for (const Txn& t : s.txns) {
            if (!t.loan) continue;
            auto it = idx.find(t.loan);
            if (it == idx.end()) continue;
            LoanStatus& st = out[it->second];
            (t.kind == disburseKind(*st.loan) ? st.principal : st.returned) += t.amount;
            st.lastMove = std::max(st.lastMove, t.date);
            ++st.moves;
        }
    for (auto& st : out) {
        const Money left = st.principal - st.returned;
        st.settled = st.loan->closed || left <= 0;
        st.pending = st.settled ? 0 : left;
        if (st.loan->due) {
            st.daysToDue = int(st.loan->due - today);
            st.overdue = !st.settled && st.daysToDue < 0;
        }
    }
    // Primero lo urgente: vencidos, luego por fecha de pago más cercana, luego sin fecha; saldados al final.
    std::ranges::stable_sort(out, [](const LoanStatus& a, const LoanStatus& b) {
        if (a.settled != b.settled) return !a.settled;
        const bool ad = a.loan->due != 0, bd = b.loan->due != 0;
        if (ad != bd) return ad;
        if (ad && a.loan->due != b.loan->due) return a.loan->due < b.loan->due;
        return a.lastMove > b.lastMove;
    });
    return out;
}

LoanTotals loanTotals(const std::vector<LoanStatus>& v) noexcept {
    LoanTotals t;
    for (const auto& st : v) {
        if (st.settled) continue;
        (st.loan->lent ? t.owedToMe : t.iOwe) += st.pending;
        ++t.open;
        t.overdue += st.overdue;
    }
    return t;
}

} // namespace fin
