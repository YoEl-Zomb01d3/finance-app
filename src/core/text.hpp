// Texto y dinero sin Qt: formato "S/ 1,234.50", lectura de montos escritos a mano
// y normalización para comparar palabras sin tildes ni mayúsculas.
#pragma once
#include "types.hpp"
#include <string>
#include <string_view>
#include <vector>

namespace fin {

// "S/ 1,234.50" · negativo "−S/ 50.00" · sign=true pone "+S/" a los positivos.
std::string formatMoney(Money cents, bool sign = false);

// Acepta "1234.5", "1,234.50", "1.234,50", "12,5", "S/ 20". Devuelve -1 si no es válido.
Money parseMoney(std::string_view text);

// minúsculas + sin tildes (á→a, ñ→n, ü→u). Pensado para español.
std::string fold(std::string_view text);

// Divide por espacios.
std::vector<std::string_view> words(std::string_view text);

} // namespace fin
