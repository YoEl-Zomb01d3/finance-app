// Acciones que modifican datos: guardar, borrar, deshacer, registrar, simular.
#include "backend.hpp"
#include "core/quick.hpp"
#include "core/loans.hpp"
#include <QFile>
#include <QTextStream>
#include <QUrl>
#include <algorithm>

using namespace fin;
using namespace ui;

// ---------- Acciones ----------
QVariantMap Backend::txn(qint64 id) const {
    for (const auto& t : store_->txns) {
        if (t.id != id) continue;
        return {{"id", qint64(t.id)}, {"kind", int(t.kind)}, {"amount", money(t.amount).mid(3)},
                {"date", dateText(t.date)}, {"account", qint64(t.account)}, {"toAccount", qint64(t.toAccount)},
                {"category", qint64(t.category)}, {"installments", int(t.installments)}, {"note", qs(t.note)}};
    }
    return {};
}

bool Backend::saveTxn(const QVariantMap& m) {
    return guarded([&] {
        Txn t;
        t.id = m.value("id").toLongLong();
        if (t.id) {  // conservar vínculos al editar
            auto it = std::ranges::find(store_->txns, t.id, &Txn::id);
            if (it == store_->txns.end()) return fail("El movimiento ya no existe.");
            t.recurring = it->recurring; t.planned = it->planned; t.loan = it->loan;
        }
        t.kind = TxnKind(std::clamp(m.value("kind").toInt(), 0, 2));
        t.amount = parseMoney(m.value("amount").toString());
        if (t.amount <= 0) return fail("Escribe un monto válido, por ejemplo 25.90");
        t.date = parseDate(m.value("date").toString());
        if (t.date < 0) return fail("La fecha debe ser AAAA-MM-DD.");
        t.account = m.value("account").toLongLong();
        const auto* acc = store_->account(t.account);
        if (!acc) return fail("Elige una cuenta.");
        if (t.kind == TxnKind::Transfer) {
            t.loan = 0;
            t.toAccount = m.value("toAccount").toLongLong();
            if (!store_->account(t.toAccount) || t.toAccount == t.account) return fail("Elige una cuenta destino distinta.");
        } else {
            t.category = m.value("category").toLongLong();
        }
        t.installments = std::uint16_t(std::clamp(m.value("installments", 1).toInt(), 1, 60));
        if (t.kind != TxnKind::Expense || acc->kind != AccountKind::Credit) t.installments = 1;
        t.note = ss(m.value("note"));
        store_->save(t);
        return true;
    });
}

void Backend::removeTxn(qint64 id) {
    guarded([&] {
        auto it = std::ranges::find(store_->txns, id, &Txn::id);
        if (it == store_->txns.end()) return false;
        const auto planId = it->planned;
        lastDeleted_ = *it;
        store_->begin();
        store_->removeTxn(id);
        if (planId) {  // si borro la compra, el plan vuelve a estar pendiente
            if (auto* p = const_cast<Planned*>(store_->plan(planId))) { p->done = false; store_->save(*p); }
        }
        store_->commit();
        emit undoable(QStringLiteral("Movimiento eliminado"));
        return true;
    });
}

void Backend::undo() {
    if (!lastDeleted_) return;
    guarded([&] {
        Txn t = *lastDeleted_;
        lastDeleted_.reset();
        t.id = 0;
        if (t.recurring && std::ranges::find(store_->recurrings, t.recurring, &Recurring::id) == store_->recurrings.end()) t.recurring = 0;
        const auto* p = t.planned ? store_->plan(t.planned) : nullptr;
        if (t.planned && !p) t.planned = 0;
        store_->begin();
        store_->save(t);
        if (p && !p->done) { Planned c = *p; c.done = true; store_->save(c); }
        store_->commit();
        return true;
    });
}

bool Backend::saveAccount(const QVariantMap& m) {
    return guarded([&] {
        Account a;
        a.id = m.value("id").toLongLong();
        if (a.id) if (const auto* old = store_->account(a.id)) a = *old;
        a.name = ss(m.value("name"));
        if (a.name.empty()) return fail("La cuenta necesita un nombre.");
        a.kind = AccountKind(std::clamp(m.value("kind").toInt(), 0, 3));
        const QString open = m.value("opening").toString().trimmed();
        const bool negOpen = open.startsWith('-') || open.startsWith(QStringLiteral("−"));
        Money ob = open.isEmpty() ? 0 : parseMoney(QString(open).remove('-').remove(QStringLiteral("−")));
        if (ob < 0) return fail("Saldo inicial inválido.");
        // En tarjetas se escribe la deuda como positivo: la guardamos negativa.
        a.opening = a.kind == AccountKind::Credit ? -ob : (negOpen ? -ob : ob);
        const QString lim = m.value("limit").toString().trimmed();
        a.creditLimit = lim.isEmpty() ? 0 : std::max<Money>(0, parseMoney(lim));
        a.closeDay = std::uint8_t(std::clamp(m.value("closeDay").toInt(), 0, 31));
        a.dueDay = std::uint8_t(std::clamp(m.value("dueDay").toInt(), 0, 31));
        a.spendable = a.kind == AccountKind::Debit || a.kind == AccountKind::Cash ? m.value("spendable", true).toBool() : false;
        const QString col = m.value("color").toString();
        if (col.startsWith('#')) a.color = col.mid(1).toUInt(nullptr, 16);
        store_->save(a);
        return true;
    });
}

void Backend::archiveAccount(qint64 id, bool archived) {
    guarded([&] { store_->archiveAccount(id, archived); return true; });
}

bool Backend::saveCategory(const QVariantMap& m) {
    return guarded([&] {
        Category c;
        c.id = m.value("id").toLongLong();
        if (c.id) if (const auto* old = store_->category(c.id)) c = *old;
        if (m.contains("name")) c.name = ss(m.value("name"));
        if (c.name.empty()) return fail("La categoría necesita un nombre.");
        if (m.contains("income")) c.income = m.value("income").toBool();
        if (m.contains("budget")) {
            const QString b = m.value("budget").toString().trimmed();
            c.budget = b.isEmpty() ? 0 : parseMoney(b);
            if (c.budget < 0) return fail("Tope inválido.");
        }
        if (m.contains("archived")) c.archived = m.value("archived").toBool();
        store_->save(c);
        return true;
    });
}

bool Backend::saveRecurring(const QVariantMap& m) {
    return guarded([&] {
        Recurring r;
        r.id = m.value("id").toLongLong();
        r.name = ss(m.value("name"));
        if (r.name.empty()) return fail("Ponle un nombre (ej. Sueldo, Alquiler).");
        const int type = m.value("type").toInt();
        r.income = type != 2; r.passive = type == 1;
        r.amount = parseMoney(m.value("amount").toString());
        if (r.amount <= 0) return fail("Monto inválido.");
        r.account = m.value("account").toLongLong();
        if (!store_->account(r.account)) return fail("Elige una cuenta.");
        r.category = m.value("category").toLongLong();
        r.day = std::uint8_t(std::clamp(m.value("day", 1).toInt(), 1, 31));
        r.monthMask = std::uint16_t(m.value("monthMask", 0xFFF).toInt() & 0xFFF);
        if (!r.monthMask) return fail("Marca al menos un mes.");
        r.startYM = m.value("startYM").toInt();
        if (!r.startYM) r.startYM = currentMonth();
        r.endYM = m.value("endYM").toInt();
        if (r.endYM && r.endYM < r.startYM) return fail("El fin no puede ser antes del inicio.");
        r.active = m.value("active", true).toBool();
        store_->save(r);
        return true;
    });
}

void Backend::removeRecurring(qint64 id) { guarded([&] { store_->removeRecurring(id); return true; }); }

bool Backend::registerRecurring(qint64 id, const QString& amountText) {
    return guarded([&] {
        auto it = std::ranges::find(store_->recurrings, id, &Recurring::id);
        if (it == store_->recurrings.end()) return false;
        Txn t;
        t.kind = it->income ? TxnKind::Income : TxnKind::Expense;
        t.amount = amountText.trimmed().isEmpty() ? it->amount : parseMoney(amountText);
        if (t.amount <= 0) return fail("Monto inválido.");
        t.date = dayInYM(month_, it->day);
        if (t.date > fin::today()) t.date = fin::today();
        t.account = it->account; t.category = it->category; t.recurring = it->id; t.note = it->name;
        store_->save(t);
        emit toast(QStringLiteral("%1 registrado").arg(qs(it->name)));
        return true;
    });
}

bool Backend::savePlanned(const QVariantMap& m) {
    return guarded([&] {
        Planned p;
        p.id = m.value("id").toLongLong();
        if (p.id) if (const auto* old = store_->plan(p.id)) p = *old;
        p.name = ss(m.value("name"));
        if (p.name.empty()) return fail("¿Qué quieres comprar?");
        p.amount = parseMoney(m.value("amount").toString());
        if (p.amount <= 0) return fail("Monto inválido.");
        p.targetYM = m.value("targetYM").toInt();
        if (p.targetYM < currentMonth() && !p.id) return fail("El mes no puede estar en el pasado.");
        p.mode = PlanMode(std::clamp(m.value("mode").toInt(), 0, 2));
        p.installments = std::uint16_t(std::clamp(m.value("installments", 1).toInt(), 1, 60));
        if (p.mode != PlanMode::Installments) p.installments = 1;
        p.account = m.value("account").toLongLong();
        p.category = m.value("category").toLongLong();
        if (p.mode == PlanMode::Installments) {
            const auto* a = store_->account(p.account);
            if (!a || a->kind != AccountKind::Credit) return fail("En cuotas: elige una tarjeta de crédito.");
        }
        if (!p.id) p.createdYM = currentMonth();
        store_->save(p);
        return true;
    });
}

void Backend::removePlanned(qint64 id) { guarded([&] { store_->removePlanned(id); return true; }); }

bool Backend::buyPlanned(qint64 id) {
    return guarded([&] {
        const auto* cp = store_->plan(id);
        if (!cp) return false;
        Planned p = *cp;
        if (!store_->account(p.account)) return fail("Edita el plan y elige con qué cuenta lo pagas.");
        Txn t;
        t.date = fin::today(); t.amount = p.amount; t.account = p.account; t.category = p.category;
        t.installments = p.mode == PlanMode::Installments ? p.installments : 1;
        t.planned = p.id; t.note = p.name;
        store_->begin();
        store_->save(t);
        p.done = true;
        store_->save(p);
        store_->commit();
        emit toast(QStringLiteral("%1: compra registrada").arg(qs(p.name)));
        return true;
    });
}

QVariantMap Backend::simulate(const QString& amountText, int ym) const {
    const Money amt = parseMoney(amountText);
    if (amt <= 0) return {{"valid", false}};
    const auto s = engine_->simulate(amt, ym, fin::today());
    QString verdict, tone;
    if (s.oneShotLeft >= 0) {
        verdict = QStringLiteral("Te alcanza. Te quedan %1 libres en %2.").arg(money(s.oneShotLeft), monthName(ym));
        tone = "ok";
    } else if (s.months > 1 && s.saveUpWorstLeft >= 0) {
        verdict = QStringLiteral("De golpe no alcanza. Ahorrando %1 al mes, sí.").arg(money(s.saveUpPerMonth));
        tone = "tight";
    } else if (s.cuotaWorstLeft6 >= 0) {
        verdict = QStringLiteral("Solo alcanza en 6 cuotas de %1.").arg(money(s.cuota6));
        tone = "tight";
    } else {
        verdict = QStringLiteral("No alcanza en ese mes.");
        tone = "over";
    }
    return {{"valid", true}, {"oneShotLeft", qint64(s.oneShotLeft)}, {"saveUpPerMonth", qint64(s.saveUpPerMonth)},
            {"saveUpWorstLeft", qint64(s.saveUpWorstLeft)}, {"months", s.months}, {"cuota3", qint64(s.cuota3)},
            {"cuota6", qint64(s.cuota6)}, {"cuota12", qint64(s.cuota12)}, {"verdict", verdict}, {"tone", tone}};
}

bool Backend::setSavingsGoal(const QString& text) {
    return guarded([&] {
        const Money v = text.trimmed().isEmpty() ? 0 : parseMoney(text);
        if (v < 0) return fail("Monto inválido.");
        store_->setSavingsGoal(v);
        return true;
    });
}

bool Backend::backup(const QUrl& file) {
    QString path = file.isLocalFile() ? file.toLocalFile() : file.toString();
    if (path.isEmpty()) return false;
    if (!path.endsWith(".db")) path += ".db";
    if (!store_->backupTo(path.toStdString())) return fail("No se pudo crear la copia.");
    emit toast(QStringLiteral("Copia guardada"));
    return true;
}


// ---------- Registro rápido ----------
QVariantMap Backend::quickPreview(const QString& text) const {
    const auto r = parseQuick(*store_, text.toStdString(), fin::today());
    if (!r.ok) return {{"ok", false}};
    const Txn& t = r.txn;
    const auto* a = store_->account(t.account);
    const auto* c = store_->category(t.category);
    const Day td = fin::today();
    return {{"ok", true}, {"income", t.kind == TxnKind::Income}, {"amount", money(t.amount)},
            {"account", a ? qs(a->name) : QString()}, {"category", c ? qs(c->name) : QString()},
            {"note", qs(t.note)}, {"installments", int(t.installments)}, {"learned", r.learned},
            {"date", t.date == td ? QStringLiteral("hoy") : t.date == td - 1 ? QStringLiteral("ayer") : prettyDate(t.date)}};
}

bool Backend::quickAdd(const QString& text) {
    return guarded([&] {
        auto r = parseQuick(*store_, text.toStdString(), fin::today());
        if (!r.ok) return fail("Escribe al menos un monto, por ejemplo: 25 almuerzo");
        store_->save(r.txn);
        emit toast(QStringLiteral("%1 registrado").arg(money(r.txn.amount)));
        return true;
    });
}

// ---------- Atajos fijos del registro rápido ----------
bool Backend::pinQuick(const QString& text) {
    const QString t = text.simplified();
    return guarded([&] {
        if (!parseQuick(*store_, t.toStdString(), fin::today()).ok) return fail("Ese texto no forma un movimiento válido.");
        QStringList pins = quickPins_;
        if (pins.contains(t)) return true;
        pins.prepend(t);
        while (pins.size() > 12) pins.removeLast();
        store_->setMeta("quick_pins", pins.join('\n').toStdString());
        emit toast(QStringLiteral("Atajo guardado"));
        return true;
    });
}

void Backend::unpinQuick(const QString& text) {
    guarded([&] {
        QStringList pins = quickPins_;
        pins.removeAll(text);
        store_->setMeta("quick_pins", pins.join('\n').toStdString());
        return true;
    });
}

// ---------- Préstamos ----------
bool Backend::saveLoan(const QVariantMap& m) {
    return guarded([&] {
        Loan l;
        l.id = m.value("id").toLongLong();
        if (l.id) {
            const auto* cur = store_->loan(l.id);
            if (!cur) return fail("El préstamo ya no existe.");
            l = *cur;
        }
        l.person = ss(m.value("person"));
        if (l.person.empty()) return fail("Escribe el nombre de la persona.");
        if (m.contains("lent")) l.lent = m.value("lent").toBool();
        const int date = parseDate(m.value("date").toString());
        if (date < 0) return fail("La fecha debe ser AAAA-MM-DD.");
        l.date = date;
        const QString due = m.value("due").toString().trimmed();
        l.due = due.isEmpty() ? 0 : parseDate(due);
        if (l.due < 0) return fail("La fecha de pago debe ser AAAA-MM-DD.");
        if (l.due && l.due < l.date) return fail("La fecha de pago no puede ser antes del préstamo.");
        l.note = ss(m.value("note"));

        if (l.id) {                       // editar: solo datos; el monto se cambia con movimientos
            store_->save(l);
            return true;
        }
        const Money amount = parseMoney(m.value("amount").toString());
        if (amount <= 0) return fail("Escribe un monto válido.");
        const qint64 account = m.value("account").toLongLong();
        if (account && !store_->account(account)) return fail("Elige una cuenta.");
        store_->begin();
        try {
            if (!account) l.opening = amount;        // dinero que ya estaba prestado: no mueve cuentas
            store_->save(l);
            if (account) {
                Txn t; t.loan = l.id; t.kind = disburseKind(l); t.amount = amount; t.account = account; t.date = l.date;
                store_->save(t);
            }
            store_->commit();
        } catch (...) { store_->commit(); throw; }
        emit toast(l.lent ? QStringLiteral("Préstamo a %1 registrado").arg(qs(l.person))
                          : QStringLiteral("Préstamo de %1 registrado").arg(qs(l.person)));
        return true;
    });
}

bool Backend::loanMove(const QVariantMap& m) {
    return guarded([&] {
        const auto* l = store_->loan(m.value("loan").toLongLong());
        if (!l) return fail("El préstamo ya no existe.");
        const bool repay = m.value("repay").toBool();
        Txn t;
        t.loan = l->id;
        t.kind = repay ? repayKind(*l) : disburseKind(*l);
        t.amount = parseMoney(m.value("amount").toString());
        if (t.amount <= 0) return fail("Escribe un monto válido.");
        t.account = m.value("account").toLongLong();
        if (!store_->account(t.account)) return fail("Elige una cuenta.");
        const QString d = m.value("date").toString().trimmed();
        t.date = d.isEmpty() ? fin::today() : parseDate(d);
        if (t.date < 0) return fail("La fecha debe ser AAAA-MM-DD.");
        t.note = ss(m.value("note"));
        if (repay) {
            const auto st = loanStatuses(*store_, fin::today());
            const auto it = std::ranges::find_if(st, [&](const LoanStatus& x) { return x.loan->id == l->id; });
            if (it != st.end() && t.amount > it->pending && it->pending > 0)
                return fail(QStringLiteral("Solo faltan %1.").arg(money(it->pending)));
        }
        const QString who = qs(l->person);
        store_->save(t);
        if (repay) {
            const auto st = loanStatuses(*store_, fin::today());
            const bool done = std::ranges::any_of(st, [&](const LoanStatus& x) { return x.loan->id == t.loan && x.settled; });
            emit toast(done ? QStringLiteral("¡Saldado con %1!").arg(who) : QStringLiteral("Pago registrado"));
        } else emit toast(QStringLiteral("Monto agregado al préstamo"));
        return true;
    });
}

void Backend::closeLoan(qint64 id, bool closed) {
    guarded([&] {
        const auto* cur = store_->loan(id);
        if (!cur) return false;
        Loan l = *cur;
        l.closed = closed;
        store_->save(l);
        return true;
    });
}

void Backend::removeLoan(qint64 id) {
    guarded([&] {
        if (lastDeleted_ && lastDeleted_->loan == id) lastDeleted_.reset();
        store_->removeLoan(id);
        emit toast(QStringLiteral("Préstamo eliminado"));
        return true;
    });
}

// ---------- Exportar ----------
bool Backend::exportCsv(const QUrl& url) {
    QFile f(url.toLocalFile());
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) return fail("No se pudo crear el archivo.");
    QTextStream out(&f);
    out.setEncoding(QStringConverter::Utf8);
    out << "\xEF\xBB\xBF";   // BOM: Excel reconoce las tildes
    auto cell = [](QString v) { v.replace('"', QStringLiteral("\"\"")); return '"' + v + '"'; };
    out << "Fecha;Tipo;Monto;Cuenta;Destino;Categoría;Descripción;Cuotas\n";
    const Day lo = firstDay(month_), hi = lastDay(month_);
    static const char* kinds[] = {"Gasto", "Ingreso", "Transferencia"};
    int n = 0;
    for (auto it = store_->txns.rbegin(); it != store_->txns.rend(); ++it) {
        const Txn& t = *it;
        if (t.date < lo || t.date > hi) continue;
        auto acc = [&](std::int64_t id) { auto* a = store_->account(id); return a ? qs(a->name) : QString(); };
        const auto* c = store_->category(t.category);
        out << dateText(t.date) << ';' << kinds[int(t.kind)] << ';'
            << QString::number(double(t.amount) / 100.0, 'f', 2).replace('.', ',') << ';'
            << cell(acc(t.account)) << ';' << cell(t.kind == TxnKind::Transfer ? acc(t.toAccount) : QString()) << ';'
            << cell(c ? qs(c->name) : QString()) << ';' << cell(qs(t.note)) << ';' << t.installments << '\n';
        ++n;
    }
    emit toast(QStringLiteral("%1 movimientos exportados").arg(n));
    return true;
}
