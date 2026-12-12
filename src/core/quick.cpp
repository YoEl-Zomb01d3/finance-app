#include "quick.hpp"
#include "text.hpp"
#include <algorithm>

namespace fin {

namespace {
// Palabras de un nombre de cuenta, sin paréntesis: "Tarjeta (crédito)" → {tarjeta, credito}
std::vector<std::string> nameWords(const std::string& name) {
    std::string f = fold(name);
    for (auto& c : f) if (c == '(' || c == ')' || c == '/' || c == '-') c = ' ';
    std::vector<std::string> out;
    for (auto w : words(f)) out.emplace_back(w);
    return out;
}
bool isInt(std::string_view w) { return !w.empty() && std::ranges::all_of(w, [](char c) { return c >= '0' && c <= '9'; }); }
} // namespace

QuickResult parseQuick(const Store& s, std::string_view text, Day today) {
    QuickResult r;
    Txn& t = r.txn;
    t.date = today;
    t.kind = TxnKind::Expense;

    const auto ws = words(text);
    std::vector<bool> used(ws.size(), false);

    // 1) Monto (el primer número) y signo de ingreso
    for (size_t i = 0; i < ws.size(); ++i) {
        std::string_view w = ws[i];
        bool plus = false;
        if (w.starts_with('+')) { plus = true; w.remove_prefix(1); }
        const Money m = parseMoney(w);
        if (m > 0) { t.amount = m; used[i] = true; if (plus) t.kind = TxnKind::Income; break; }
    }
    if (t.amount <= 0) return r;

    // 2) Palabras clave
    for (size_t i = 0; i < ws.size(); ++i) {
        if (used[i]) continue;
        const std::string f = fold(ws[i]);
        if (f == "hoy") { used[i] = true; }
        else if (f == "ayer") { t.date = today - 1; used[i] = true; }
        else if (f == "anteayer") { t.date = today - 2; used[i] = true; }
        else if (f == "ingreso" || f == "cobre" || f == "recibi") { t.kind = TxnKind::Income; used[i] = true; }
        else if (isInt(ws[i]) && i + 1 < ws.size() && fold(ws[i + 1]).starts_with("cuota")) {
            t.installments = std::uint16_t(std::clamp(std::stoi(std::string(ws[i])), 1, 60));
            used[i] = used[i + 1] = true;
        }
    }

    // 3) Cuenta: palabra que identifique a UNA sola cuenta ("efectivo", "io", "sueldo")
    for (size_t i = 0; i < ws.size() && !t.account; ++i) {
        if (used[i]) continue;
        const std::string f = fold(ws[i]);
        if (f.size() < 2) continue;
        std::int64_t hit = 0; int n = 0;
        for (const auto& a : s.accounts) {
            if (a.archived) continue;
            const auto nw = nameWords(a.name);
            if (std::ranges::find(nw, f) != nw.end()) { hit = a.id; ++n; }
        }
        if (n == 1) { t.account = hit; used[i] = true; }
    }

    // 4) Categoría por nombre ("comida", "transporte")
    const bool income = t.kind == TxnKind::Income;
    for (size_t i = 0; i < ws.size() && !t.category; ++i) {
        if (used[i]) continue;
        const std::string f = fold(ws[i]);
        for (const auto& c : s.categories) {
            if (c.archived || c.income != income) continue;
            const auto nw = nameWords(c.name);
            if (!nw.empty() && nw.front() == f) { t.category = c.id; used[i] = true; break; }
        }
    }

    // 5) Descripción: lo que sobra
    for (size_t i = 0; i < ws.size(); ++i) {
        if (used[i]) continue;
        if (!t.note.empty()) t.note += ' ';
        t.note += ws[i];
    }

    // 6) Aprender del historial: misma descripción → misma categoría y cuenta
    if (!t.note.empty() && (!t.category || !t.account)) {
        const std::string fn = fold(t.note);
        const std::string first(words(fn).front());
        const Txn* exact = nullptr; const Txn* similar = nullptr;
        for (const auto& x : s.txns) {           // del más reciente al más antiguo
            if (x.kind != t.kind || x.note.empty()) continue;
            const std::string fx = fold(x.note);
            if (fx == fn) { exact = &x; break; }
            if (!similar && words(fx).front() == first) similar = &x;
        }
        if (const Txn* src = exact ? exact : similar) {
            if (!t.category) t.category = src->category;
            if (!t.account) t.account = src->account;
            r.learned = true;
        }
    }

    // 7) Cuenta por defecto: la última usada para este tipo; si no, la primera disponible
    if (!t.account) {
        for (const auto& x : s.txns) if (x.kind == t.kind) { t.account = x.account; break; }
        if (!t.account)
            for (const auto& a : s.accounts) if (!a.archived && a.spendable) { t.account = a.id; break; }
        if (!t.account && !s.accounts.empty()) t.account = s.accounts.front().id;
    }
    // Categoría por defecto: "Otros"
    if (!t.category)
        for (const auto& c : s.categories)
            if (!c.archived && c.income == income && fold(c.name).starts_with("otros")) { t.category = c.id; break; }

    // Cuotas solo con tarjeta de crédito
    const auto* acc = s.account(t.account);
    if (t.kind != TxnKind::Expense || !acc || acc->kind != AccountKind::Credit) t.installments = 1;

    r.ok = t.account != 0;
    return r;
}

std::string accountKeyword(const Store& s, std::int64_t account) {
    const auto* acc = s.account(account);
    if (!acc) return {};
    for (const auto& w : nameWords(acc->name)) {
        if (w.size() < 2) continue;
        int n = 0;
        for (const auto& a : s.accounts) {
            if (a.archived) continue;
            const auto nw = nameWords(a.name);
            n += std::ranges::find(nw, w) != nw.end();
        }
        if (n == 1) return w;
    }
    return {};
}

std::vector<Frequent> frequentEntries(const Store& s, Day today, size_t limit, int days) {
    struct Key {
        TxnKind kind; Money amount; std::int64_t account, category; std::string note;
        bool operator==(const Key&) const = default;
    };
    std::vector<Frequent> groups;
    std::vector<Key> keys;
    const Day from = today - days;
    for (const Txn& t : s.txns) {                       // desc: el primero de cada grupo es el más reciente
        if (t.date < from) break;
        if (t.date > today || t.kind == TxnKind::Transfer || t.loan || t.recurring || t.planned
            || t.installments > 1 || t.note.empty()) continue;
        Key k{t.kind, t.amount, t.account, t.category, fold(t.note)};
        auto it = std::ranges::find(keys, k);
        if (it == keys.end()) {
            keys.push_back(std::move(k));
            groups.push_back({{}, t, 1, t.date});
        } else ++groups[size_t(it - keys.begin())].count;
    }
    std::erase_if(groups, [](const Frequent& f) { return f.count < 2; });
    std::ranges::stable_sort(groups, [](const Frequent& a, const Frequent& b) {
        return a.count != b.count ? a.count > b.count : a.last > b.last;
    });
    if (groups.size() > limit) groups.resize(limit);

    for (auto& f : groups) {
        const Money m = f.txn.amount;
        std::string amt = std::to_string(m / 100);
        if (m % 100) { amt += '.'; amt += char('0' + m % 100 / 10); amt += char('0' + m % 10); }
        f.text = (f.txn.kind == TxnKind::Income ? "+" : "") + amt + " " + f.txn.note;
        if (auto w = accountKeyword(s, f.txn.account); !w.empty()) f.text += " " + w;
        f.txn.id = 0;
        f.txn.date = today;
    }
    return groups;
}

} // namespace fin
