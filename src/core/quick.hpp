// Registro rápido: convierte una frase en un movimiento.
//   "35.50 almuerzo"            → gasto S/ 35.50, categoría/cuenta aprendidas del historial
//   "12 uber efectivo ayer"     → gasto en la cuenta Efectivo, fecha ayer
//   "+600 quincena sueldo"      → ingreso a la cuenta Sueldo
//   "200 ropa tarjeta 3 cuotas" → gasto en 3 cuotas con la tarjeta
#pragma once
#include "store.hpp"

namespace fin {

struct QuickResult {
    bool ok = false;
    Txn txn;                  // listo para guardar (id = 0)
    bool learned = false;     // categoría/cuenta deducidas del historial
};

QuickResult parseQuick(const Store& s, std::string_view text, Day today);

// Movimientos cotidianos: los que repites (mismo monto, descripción, cuenta y categoría)
// en los últimos `days` días. `text` es una frase que parseQuick convierte de vuelta en el mismo movimiento.
struct Frequent {
    std::string text;
    Txn   txn;
    int   count = 0;
    Day   last = 0;
};
std::vector<Frequent> frequentEntries(const Store& s, Day today, size_t limit = 6, int days = 120);

// Palabra que identifica a una sola cuenta ("efectivo", "personal", "io"); vacío si no hay.
std::string accountKeyword(const Store& s, std::int64_t account);

} // namespace fin
