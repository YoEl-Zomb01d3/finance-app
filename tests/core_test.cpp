// Pruebas del núcleo (sin framework: falla con mensaje y código != 0).
#include "core/engine.hpp"
#include "core/quick.hpp"
#include "core/loans.hpp"
#include "core/text.hpp"
#include <cstdio>
#include <filesystem>

using namespace fin;
static int fails = 0;
#define CHECK_EQ(a, b) do { auto _a = (a); auto _b = (b); if (_a != _b) { \
    std::printf("FALLA %s:%d  %s = %lld, esperado %lld\n", __FILE__, __LINE__, #a, (long long)_a, (long long)_b); ++fails; } } while (0)

int main() {
    static_assert(civilFromDays(daysFromCivil(2026, 2, 28)).d == 28);
    static_assert(dayInYM(ymOf(2027, 2), 31) == daysFromCivil(2027, 2, 28));
    static_assert(ymMonth(ymOf(2026, 12)) == 12 && ymYear(ymOf(2026, 12)) == 2026);
    static_assert(splitPart(1000, 3, 0) == 334 && splitPart(1000, 3, 2) == 333);

    const auto path = std::filesystem::temp_directory_path() / "finanzas_test.db";
    std::filesystem::remove(path);
    std::filesystem::remove(path.string() + "-wal");
    {
        Store s(path.string());
        CHECK_EQ(s.accounts.size(), size_t(5));
        const auto personal = s.accounts[0].id, io = s.accounts[3].id;
        const Day today = daysFromCivil(2026, 12, 11);
        const YM dic = ymOf(2026, 12);

        Recurring sueldo; sueldo.name = "Sueldo"; sueldo.income = true; sueldo.amount = 300000;
        sueldo.account = personal; sueldo.day = 30; sueldo.startYM = dic; s.save(sueldo);
        Recurring grati; grati.name = "Gratificación"; grati.income = true; grati.amount = 300000;
        grati.account = personal; grati.day = 15; grati.monthMask = (1 << 6) | (1 << 11); grati.startYM = dic; s.save(grati);
        Recurring renta; renta.name = "Alquiler"; renta.amount = 80000; renta.account = personal;
        renta.day = 1; renta.startYM = dic; s.save(renta);
        s.setSavingsGoal(20000);

        // Gasto variable de 150 en efectivo y compra de 1200 en 3 cuotas con la tarjeta.
        Txn g; g.date = today; g.amount = 15000; g.account = s.accounts[4].id; s.save(g);
        Txn c; c.date = today; c.amount = 120000; c.account = io; c.installments = 3; s.save(c);
        // Registro el alquiler real (pagué 800).
        Txn a; a.date = daysFromCivil(2026, 12, 1); a.amount = 80000; a.account = personal; a.recurring = renta.id; s.save(a);

        // Compra planificada: laptop 3000 en marzo 2027 ahorrando desde dic (4 meses).
        Planned lap; lap.name = "Laptop"; lap.amount = 300000; lap.targetYM = ymOf(2027, 3);
        lap.mode = PlanMode::SaveUp; lap.createdYM = dic; s.save(lap);

        Engine e(s);
        std::vector<Line> lines;
        auto p = e.plan(dic, 13, today, dic, &lines);
        // Dic: 3000 + 3000 grati − 800 alquiler − 400 cuota − 750 reserva − 200 ahorro = 3850
        CHECK_EQ(p[0].income(), Money(600000));
        CHECK_EQ(p[0].installments, Money(40000));
        CHECK_EQ(p[0].reserve, Money(75000));
        CHECK_EQ(p[0].free(), Money(385000));
        CHECK_EQ(p[0].remaining(), Money(370000));
        // Ene: 3000 − 800 − 400 − 750 − 200 = 850
        CHECK_EQ(p[1].free(), Money(85000));
        // Abr: ya no hay cuotas ni reserva: 3000 − 800 − 200 = 2000
        CHECK_EQ(p[4].free(), Money(200000));
        // Jul: grati
        CHECK_EQ(p[7].income(), Money(600000));
        CHECK_EQ(s.accounts[3].balance, Money(-120000));

        // Pago de tarjeta = transferencia: no cambia "Libre".
        Txn pay; pay.kind = TxnKind::Transfer; pay.date = today; pay.amount = 40000; pay.account = personal; pay.toAccount = io; s.save(pay);
        CHECK_EQ(e.plan(dic, 1, today)[0].free(), Money(385000));
        CHECK_EQ(s.accounts[3].balance, Money(-80000));

        auto sim = e.simulate(60000, ymOf(2027, 2), today);
        CHECK_EQ(sim.months, 3);
        CHECK_EQ(sim.saveUpPerMonth, Money(20000));
        CHECK_EQ(sim.oneShotLeft, Money(85000 - 60000));

        auto cards = e.cards(today);
        CHECK_EQ(cards.size(), size_t(1));
        CHECK_EQ(cards[0].debt, Money(80000));
        CHECK_EQ(cards[0].nextClose, daysFromCivil(2026, 12, 20));
        CHECK_EQ(cards[0].nextDue, daysFromCivil(2026, 12, 15));

        // Ritmo: 11 días, gasté 150 en variables → ~423 a fin de mes.
        auto pc = paceFor(e.plan(dic, 1, today)[0], today);
        CHECK_EQ(pc.valid, true);
        CHECK_EQ(pc.projectedSpent, Money(15000 * 31 / 11));

        // Registro rápido
        auto q = parseQuick(s, "35.50 almuerzo efectivo ayer", today);
        CHECK_EQ(q.ok, true);
        CHECK_EQ(q.txn.amount, Money(3550));
        CHECK_EQ(q.txn.account, s.accounts[4].id);
        CHECK_EQ(q.txn.date, today - 1);
        CHECK_EQ(q.txn.note == "almuerzo", true);
        Txn al = q.txn; al.category = s.categories[0].id; s.save(al);           // lo guardo como "Comida"
        auto q2 = parseQuick(s, "20 Almuerzo", today);                           // aprende categoría y cuenta
        CHECK_EQ(q2.learned, true);
        CHECK_EQ(q2.txn.category, s.categories[0].id);
        CHECK_EQ(q2.txn.account, s.accounts[4].id);
        auto q3 = parseQuick(s, "+600 quincena sueldo", today);
        CHECK_EQ(int(q3.txn.kind), int(TxnKind::Income));
        CHECK_EQ(q3.txn.account, s.accounts[1].id);
        auto q4 = parseQuick(s, "300 zapatillas tarjeta 3 cuotas", today);
        CHECK_EQ(q4.txn.account, io);
        CHECK_EQ(int(q4.txn.installments), 3);
        CHECK_EQ(parseQuick(s, "almuerzo", today).ok, false);
        s.removeTxn(al.id);

        // Movimientos frecuentes: 3 cafés iguales → aparece y su frase reproduce el movimiento
        for (int k = 0; k < 3; ++k) { Txn c; c.date = today - k; c.amount = 850; c.account = s.accounts[4].id;
                                      c.category = s.categories[0].id; c.note = "Café"; s.save(c); }
        auto fr = frequentEntries(s, today);
        CHECK_EQ(fr.empty(), false);
        CHECK_EQ(fr[0].count, 3);
        CHECK_EQ(fr[0].text == "8.50 Café efectivo", true);
        auto back = parseQuick(s, fr[0].text, today);
        CHECK_EQ(back.txn.amount, Money(850));
        CHECK_EQ(back.txn.account, s.accounts[4].id);
        CHECK_EQ(back.txn.category, s.categories[0].id);

        // Préstamos: le presto 300 a Ana desde Efectivo, me devuelve 100 → me debe 200
        const Money cashBefore = s.account(s.accounts[4].id)->balance;
        const Money freeBefore = e.plan(dic, 1, today)[0].remaining();
        Loan ana; ana.person = "Ana"; ana.lent = true; ana.date = today; ana.due = today - 1; s.save(ana);
        Txn give; give.date = today; give.kind = TxnKind::Expense; give.amount = 30000; give.account = s.accounts[4].id; give.loan = ana.id; s.save(give);
        Txn back1; back1.date = today; back1.kind = TxnKind::Income; back1.amount = 10000; back1.account = s.accounts[4].id; back1.loan = ana.id; s.save(back1);
        // Me prestó Luis 500 antes de usar la app (sin cuenta)
        Loan luis; luis.person = "Luis"; luis.lent = false; luis.opening = 50000; luis.date = today - 40; s.save(luis);
        auto ls = loanStatuses(s, today);
        CHECK_EQ(ls.size(), size_t(2));
        CHECK_EQ(ls[0].loan->person == "Ana", true);        // vencido primero
        CHECK_EQ(ls[0].pending, Money(20000));
        CHECK_EQ(ls[0].overdue, true);
        auto lt = loanTotals(ls);
        CHECK_EQ(lt.owedToMe, Money(20000));
        CHECK_EQ(lt.iOwe, Money(50000));
        CHECK_EQ(lt.overdue, 1);
        CHECK_EQ(s.account(s.accounts[4].id)->balance, cashBefore - 20000);  // el dinero sí se movió
        CHECK_EQ(e.plan(dic, 1, today)[0].remaining(), freeBefore);          // pero no es "gasto"
        Txn back2 = back1; back2.id = 0; back2.amount = 20000; s.save(back2);
        CHECK_EQ(loanStatuses(s, today)[1].settled, true);                   // saldado → al final
        s.removeLoan(ana.id);
        CHECK_EQ(s.account(s.accounts[4].id)->balance, cashBefore);          // borra sus movimientos
        for (auto& x : std::vector<Txn>(s.txns)) if (x.note == "Café") s.removeTxn(x.id);

        // Persistencia: reabrir y comprobar.
        s.removeTxn(g.id);
    }
    {
        Store s(path.string());
        CHECK_EQ(s.txns.size(), size_t(3));
        CHECK_EQ(s.savingsGoal(), Money(20000));
        CHECK_EQ(s.recurrings.size(), size_t(3));
    }
    std::filesystem::remove(path);
    // Texto
    CHECK_EQ(parseMoney("1,234.50"), Money(123450));
    CHECK_EQ(parseMoney("1.234,50"), Money(123450));
    CHECK_EQ(parseMoney("12,5"), Money(1250));
    CHECK_EQ(parseMoney("S/ 20"), Money(2000));
    CHECK_EQ(parseMoney("abc"), Money(-1));
    CHECK_EQ(formatMoney(123456789) == "S/ 1,234,567.89", true);
    CHECK_EQ(fold("Crédito ÑANDÚ") == "credito nandu", true);

    std::printf(fails ? "%d prueba(s) fallaron\n" : "OK: todas las pruebas pasaron\n", fails);
    return fails != 0;
}
