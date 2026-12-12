// Motor de cálculo: "¿cuánto puedo gastar este mes?".
//
//   Libre(mes) = ingresos fijos + pasivos + otros ingresos
//              − gastos fijos − cuotas del mes − compras planificadas del mes
//              − reserva para compras futuras (modo "ahorrar") − meta de ahorro
//   Queda(mes) = Libre − gasto variable ya hecho en el mes
//
// Criterio "devengado": un gasto cuenta en el mes en que lo haces, pagues con débito,
// efectivo o tarjeta. Las compras en cuotas cuentan una cuota por mes. Pagar la tarjeta es
// una transferencia (no es gasto), así nada se cuenta dos veces.
//
// Todo se calcula en UNA pasada por los movimientos para toda la ventana de meses.
#pragma once
#include "store.hpp"

namespace fin {

enum class LineType : std::uint8_t { IncomeFixed, IncomePassive, Fixed, Installment, Planned, Reserve, Savings };

struct Line {
    std::string name;
    Money       amount = 0;
    LineType    type = LineType::Fixed;
    bool        done = false;    // ya registrado / ya ocurrió
    Day         date = 0;        // fecha esperada (si aplica)
    std::int64_t refId = 0;      // recurring/plan/txn
};

struct MonthPlan {
    YM    ym = 0;
    Money incomeFixed = 0, incomePassive = 0, incomeOther = 0;
    Money fixedExpenses = 0, installments = 0, planned = 0, reserve = 0, savings = 0;
    Money variableSpent = 0;
    Money free() const noexcept {
        return incomeFixed + incomePassive + incomeOther - fixedExpenses - installments - planned - reserve - savings;
    }
    Money remaining() const noexcept { return free() - variableSpent; }
    Money income() const noexcept { return incomeFixed + incomePassive + incomeOther; }
    Money commitments() const noexcept { return fixedExpenses + installments + planned + reserve + savings; }
};

// "A este ritmo…": extrapola el gasto del día a día del mes en curso.
struct Pace {
    bool  valid = false;       // necesita al menos 3 días transcurridos
    Money projectedSpent = 0;  // gasto variable estimado a fin de mes
    Money projectedEnd = 0;    // Libre − gasto estimado (negativo = no llegas)
};
Pace paceFor(const MonthPlan& m, Day today) noexcept;

struct CategorySpend { std::int64_t category; Money spent; Money budget; };

struct CardStatus {
    std::int64_t account = 0;
    Money debt = 0, available = 0, limit = 0;
    Money statement = 0;     // a pagar en el próximo vencimiento (estimado)
    Money cycleSpent = 0;    // consumido en el ciclo abierto
    Day   nextClose = 0, nextDue = 0;
};

struct Simulation {           // "¿me alcanza para comprar X en el mes M?"
    Money oneShotLeft = 0;    // Libre del mes M si pagas todo ese mes
    Money saveUpPerMonth = 0; // reservar por mes desde hoy hasta M
    Money saveUpWorstLeft = 0;// el peor Libre entre hoy y M ahorrando así
    int   months = 0;
    Money cuota3 = 0, cuota6 = 0, cuota12 = 0;
    Money cuotaWorstLeft6 = 0;
};

class Engine {
public:
    explicit Engine(const Store& s) : s_(s) {}

    // Calcula [from, from+n). Lines opcional: detalle del mes "detailYM".
    std::vector<MonthPlan> plan(YM from, int n, Day today, YM detailYM = -1, std::vector<Line>* lines = nullptr) const;
    std::vector<CategorySpend> spendByCategory(YM ym) const;
    std::vector<CardStatus> cards(Day today) const;
    Simulation simulate(Money amount, YM target, Day today) const;

    static Day addMonths(Day d, int k) noexcept;
    static Day nextDayOfMonth(Day from, unsigned dom) noexcept;  // primer día >= from con ese día del mes

private:
    const Store& s_;
};

} // namespace fin
