// Estado de préstamos, derivado de los movimientos enlazados (una pasada).
//   Le presté (lent):  gasto enlazado = entrega · ingreso enlazado = me devolvió
//   Me prestó (!lent): ingreso enlazado = recibí · gasto enlazado = le devolví
#pragma once
#include "store.hpp"

namespace fin {

struct LoanStatus {
    const Loan* loan = nullptr;
    Money principal = 0;   // total prestado
    Money returned = 0;    // total devuelto
    Money pending = 0;     // lo que falta (0 si está saldado o cerrado)
    Day   lastMove = 0;    // último movimiento (o la fecha del préstamo)
    int   moves = 0;       // cantidad de movimientos enlazados
    bool  settled = false; // devuelto completo o cerrado a mano
    bool  overdue = false; // tiene fecha, ya pasó y sigue pendiente
    int   daysToDue = 0;   // negativo = días de atraso
};

struct LoanTotals {
    Money owedToMe = 0;    // me deben
    Money iOwe = 0;        // debo
    int   overdue = 0;     // préstamos vencidos y pendientes
    int   open = 0;        // préstamos pendientes
};

std::vector<LoanStatus> loanStatuses(const Store& s, Day today);
LoanTotals loanTotals(const std::vector<LoanStatus>& v) noexcept;

// Tipo de movimiento que entrega dinero en ese préstamo (gasto si yo presto).
constexpr TxnKind disburseKind(const Loan& l) noexcept { return l.lent ? TxnKind::Expense : TxnKind::Income; }
constexpr TxnKind repayKind(const Loan& l) noexcept { return l.lent ? TxnKind::Income : TxnKind::Expense; }

} // namespace fin
