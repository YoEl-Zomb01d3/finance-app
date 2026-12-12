#include "txnmodel.hpp"
#include "format.hpp"
#include <algorithm>
#include <unordered_set>

using namespace fin;
using namespace ui;

QHash<int, QByteArray> TxnModel::roleNames() const {
    return {{IdRole, "tid"}, {DateRole, "date"}, {DayLabelRole, "dayLabel"}, {KindRole, "kind"},
            {AmountRole, "amount"}, {AmountTextRole, "amountText"}, {TitleRole, "title"},
            {SubtitleRole, "subtitle"}, {AccountRole, "account"}, {ToAccountRole, "toAccount"},
            {CategoryRole, "category"}, {InstallmentsRole, "installments"}, {NoteRole, "note"},
            {ColorRole, "accent"}};
}

QVariant TxnModel::data(const QModelIndex& idx, int role) const {
    if (!idx.isValid() || idx.row() >= int(rows_.size())) return {};
    const Txn& t = s_.txns[rows_[size_t(idx.row())]];
    auto accName = [&](std::int64_t id) { auto* a = s_.account(id); return a ? qs(a->name) : QString("—"); };
    switch (role) {
        case IdRole: return qint64(t.id);
        case DateRole: return t.date;
        case DayLabelRole: return prettyDate(t.date);
        case KindRole: return int(t.kind);
        case AmountRole: return qint64(t.amount);
        case AmountTextRole:
            return t.kind == TxnKind::Expense ? "−" + money(t.amount)
                 : t.kind == TxnKind::Income ? "+" + money(t.amount) : money(t.amount);
        case TitleRole: {
            if (t.loan && t.note.empty())
                if (const auto* l = s_.loan(t.loan)) {
                    const QString who = qs(l->person);
                    const bool out = t.kind == TxnKind::Expense;
                    return l->lent ? (out ? QStringLiteral("Préstamo a ") + who : who + QStringLiteral(" te devolvió"))
                                   : (out ? QStringLiteral("Le devolviste a ") + who : QStringLiteral("Préstamo de ") + who);
                }
            if (t.kind == TxnKind::Transfer) return t.note.empty() ? QStringLiteral("Transferencia") : qs(t.note);
            const auto* c = s_.category(t.category);
            if (!t.note.empty()) return qs(t.note);
            return c ? qs(c->name) : QStringLiteral("Sin categoría");
        }
        case SubtitleRole: {
            QString s = accName(t.account);
            if (t.kind == TxnKind::Transfer) s += QStringLiteral("  →  ") + accName(t.toAccount);
            else if (!t.note.empty()) if (const auto* c = s_.category(t.category)) s += QStringLiteral(" · ") + qs(c->name);
            if (t.installments > 1) s += QStringLiteral(" · %1 cuotas").arg(t.installments);
            if (t.recurring) s += QStringLiteral(" · fijo");
            if (t.loan) s += QStringLiteral(" · préstamo");
            return s;
        }
        case AccountRole: return qint64(t.account);
        case ToAccountRole: return qint64(t.toAccount);
        case CategoryRole: return qint64(t.category);
        case InstallmentsRole: return int(t.installments);
        case NoteRole: return qs(t.note);
        case ColorRole: { auto* a = s_.account(t.account); return colorHex(a ? a->color : 0x2F5BEA); }
    }
    return {};
}

void TxnModel::refresh(YM ym, qint64 account, const QString& query) {
    const auto& v = s_.txns;
    size_t lo = 0, hi = v.size();
    if (query.isEmpty()) {  // búsqueda binaria del rango del mes (vector ordenado desc por fecha)
        const Day a = firstDay(ym), b = lastDay(ym);
        lo = size_t(std::ranges::partition_point(v, [&](const Txn& t) { return t.date > b; }) - v.begin());
        hi = size_t(std::ranges::partition_point(v, [&](const Txn& t) { return t.date >= a; }) - v.begin());
    }
    const QString q = query.toLower();
    std::vector<std::uint32_t> rows;
    std::vector<std::int64_t> ids;
    for (size_t i = lo; i < hi; ++i) {
        const Txn& t = v[i];
        if (account && t.account != account && t.toAccount != account) continue;
        if (!q.isEmpty()) {
            QString hay = QString::fromStdString(t.note);
            if (auto* c = s_.category(t.category)) hay += ' ' + QString::fromStdString(c->name);
            if (!hay.contains(q, Qt::CaseInsensitive)) continue;
        }
        rows.push_back(std::uint32_t(i));
        ids.push_back(t.id);
    }

    const QString key = QStringLiteral("%1|%2|%3").arg(ym).arg(account).arg(query);
    if (key != key_) {  // otro mes/filtro: reinicio completo
        key_ = key;
        beginResetModel();
        rows_ = std::move(rows); ids_ = std::move(ids);
        endResetModel();
        return;
    }
    // Mismo filtro: borrar las que ya no están, insertar las nuevas (ambas listas tienen el mismo orden).
    std::unordered_set<std::int64_t> keep(ids.begin(), ids.end());
    for (int i = int(ids_.size()) - 1; i >= 0; --i) {
        if (keep.contains(ids_[size_t(i)])) continue;
        beginRemoveRows({}, i, i);
        ids_.erase(ids_.begin() + i); rows_.erase(rows_.begin() + i);
        endRemoveRows();
    }
    rows_ = rows;  // índices válidos para el vector actual (las filas que quedan conservan su id)
    std::unordered_set<std::int64_t> have(ids_.begin(), ids_.end());
    for (size_t i = 0; i < ids.size(); ++i) {
        if (have.contains(ids[i])) continue;
        beginInsertRows({}, int(i), int(i));
        ids_.insert(ids_.begin() + long(i), ids[i]);
        endInsertRows();
    }
    if (ids_ != ids) {  // cambió el orden (p. ej. se editó la fecha): reinicio
        beginResetModel();
        ids_ = std::move(ids);
        endResetModel();
    } else if (!rows_.empty()) {
        emit dataChanged(index(0), index(int(rows_.size()) - 1));
    }
}
