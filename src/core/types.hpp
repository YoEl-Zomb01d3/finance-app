// Tipos base del núcleo. Sin Qt: se puede probar y reutilizar solo.
// Dinero = int64 en céntimos (nunca double: los double pierden céntimos).
// Fecha  = int32 días desde 1970-01-01. Mes = int32 "ym" = año*12 + (mes-1).
#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <chrono>
#include <ctime>

namespace fin {

using Money = std::int64_t;  // céntimos
using Day   = std::int32_t;  // días desde epoch
using YM    = std::int32_t;  // año*12 + mes0

// ---- Fechas (algoritmos de H. Hinnant, sin tablas ni ramas caras) ----
constexpr Day daysFromCivil(int y, unsigned m, unsigned d) noexcept {
    y -= m <= 2;
    const int era = (y >= 0 ? y : y - 399) / 400;
    const unsigned yoe = static_cast<unsigned>(y - era * 400);
    const unsigned doy = (153 * (m > 2 ? m - 3 : m + 9) + 2) / 5 + d - 1;
    const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + static_cast<int>(doe) - 719468;
}

struct Civil { int y; unsigned m, d; };

constexpr Civil civilFromDays(Day z) noexcept {
    z += 719468;
    const int era = (z >= 0 ? z : z - 146096) / 146097;
    const unsigned doe = static_cast<unsigned>(z - era * 146097);
    const unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    const int y = static_cast<int>(yoe) + era * 400;
    const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const unsigned mp = (5 * doy + 2) / 153;
    const unsigned d = doy - (153 * mp + 2) / 5 + 1;
    const unsigned m = mp < 10 ? mp + 3 : mp - 9;
    return {y + (m <= 2), m, d};
}

constexpr YM ymOf(int y, unsigned m) noexcept { return y * 12 + static_cast<int>(m) - 1; }
constexpr YM ymOfDay(Day d) noexcept { auto c = civilFromDays(d); return ymOf(c.y, c.m); }
constexpr int ymYear(YM ym) noexcept { return ym >= 0 ? ym / 12 : (ym - 11) / 12; }
constexpr unsigned ymMonth(YM ym) noexcept { return static_cast<unsigned>(ym - ymYear(ym) * 12) + 1; }
constexpr bool isLeap(int y) noexcept { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }
constexpr unsigned daysInMonth(int y, unsigned m) noexcept {
    constexpr unsigned t[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    return m == 2 && isLeap(y) ? 29 : t[m - 1];
}
constexpr unsigned daysInYM(YM ym) noexcept { return daysInMonth(ymYear(ym), ymMonth(ym)); }
constexpr Day firstDay(YM ym) noexcept { return daysFromCivil(ymYear(ym), ymMonth(ym), 1); }
constexpr Day lastDay(YM ym) noexcept { return firstDay(ym) + static_cast<Day>(daysInYM(ym)) - 1; }
// Día "d" del mes, recortado al último día (p.ej. día 31 en febrero -> 28/29).
constexpr Day dayInYM(YM ym, unsigned d) noexcept {
    const unsigned n = daysInYM(ym);
    return firstDay(ym) + static_cast<Day>((d < 1 ? 1 : d > n ? n : d) - 1);
}

// Fecha local de hoy. Usa localtime (portátil: GCC 12, Clang, MSVC) en lugar de
// std::chrono::zoned_time, que libstdc++ solo trae desde GCC 14.
inline Day today() noexcept {
    using namespace std::chrono;
    const std::time_t t = std::time(nullptr);
    std::tm lt{};
#ifdef _WIN32
    localtime_s(&lt, &t);
#else
    localtime_r(&t, &lt);
#endif
    const sys_days d{year{lt.tm_year + 1900} / month{unsigned(lt.tm_mon + 1)} / day{unsigned(lt.tm_mday)}};
    return static_cast<Day>(d.time_since_epoch().count());
}

// ---- Entidades ----
enum class AccountKind : std::uint8_t { Debit = 0, Cash = 1, Credit = 2, Restricted = 3 };
enum class TxnKind     : std::uint8_t { Expense = 0, Income = 1, Transfer = 2 };
enum class PlanMode    : std::uint8_t { OneShot = 0, Installments = 1, SaveUp = 2 };

struct Account {
    std::int64_t id = 0;
    std::string  name;
    AccountKind  kind = AccountKind::Debit;
    std::string  currency = "PEN";
    Money        opening = 0;      // saldo inicial (en crédito: deuda inicial en negativo)
    Money        creditLimit = 0;  // solo tarjetas
    std::uint8_t closeDay = 0;     // día de cierre/corte (tarjeta)
    std::uint8_t dueDay = 0;       // día de pago (tarjeta)
    bool         spendable = true; // ¿cuenta para "disponible"? (CTS = no)
    bool         archived = false;
    std::uint32_t color = 0x2F5BEA;
    // Derivado (no se guarda): saldo actual.
    Money        balance = 0;
};

struct Category {
    std::int64_t id = 0;
    std::string  name;
    bool         income = false;
    Money        budget = 0;       // tope mensual opcional (0 = sin tope)
    bool         archived = false;
};

struct Txn {
    std::int64_t id = 0;
    Day          date = 0;
    TxnKind      kind = TxnKind::Expense;
    Money        amount = 0;       // siempre > 0
    std::int64_t account = 0;
    std::int64_t toAccount = 0;    // solo transferencias
    std::int64_t category = 0;     // 0 = sin categoría
    std::uint16_t installments = 1;// cuotas (tarjeta)
    std::int64_t recurring = 0;    // si vino de un fijo
    std::int64_t planned = 0;      // si es la compra planificada
    std::int64_t loan = 0;         // si es dinero de un préstamo (no cuenta como gasto/ingreso)
    std::string  note;
};

// Préstamo: a quién le presté (lent) o quién me prestó (!lent).
// Lo prestado = opening (sin cuenta, p. ej. antes de usar la app) + movimientos de entrega.
// Lo devuelto = movimientos en sentido contrario. Todo se deriva: no se guardan saldos.
struct Loan {
    std::int64_t id = 0;
    std::string  person;
    bool         lent = true;      // true: me deben · false: debo
    Money        opening = 0;
    Day          date = 0;         // cuándo se hizo
    Day          due = 0;          // fecha acordada de pago (0 = sin fecha)
    std::string  note;
    bool         closed = false;   // cerrado a mano (perdonado / dado por perdido)
};

struct Recurring {
    std::int64_t id = 0;
    std::string  name;
    bool         income = false;
    bool         passive = false;  // ingreso pasivo (intereses, alquiler…)
    Money        amount = 0;
    std::int64_t account = 0;
    std::int64_t category = 0;
    std::uint8_t day = 1;
    std::uint16_t monthMask = 0x0FFF; // bit i = mes i+1 (gratificación: jul+dic)
    YM           startYM = 0;
    YM           endYM = 0;        // 0 = sin fin
    bool         active = true;

    bool appliesTo(YM ym) const noexcept {
        if (!active || ym < startYM || (endYM && ym > endYM)) return false;
        return (monthMask >> (ymMonth(ym) - 1)) & 1u;
    }
};

struct Planned {
    std::int64_t id = 0;
    std::string  name;
    Money        amount = 0;
    YM           targetYM = 0;
    PlanMode     mode = PlanMode::OneShot;
    std::uint16_t installments = 1;
    YM           createdYM = 0;    // desde cuándo se ahorra (SaveUp)
    std::int64_t account = 0;
    std::int64_t category = 0;
    bool         done = false;
};

// Reparte "total" en n partes enteras; la parte k (0-based) — el resto va en las primeras.
constexpr Money splitPart(Money total, int n, int k) noexcept {
    const Money base = total / n, rem = total % n;
    return base + (k < rem ? 1 : 0);
}

} // namespace fin
