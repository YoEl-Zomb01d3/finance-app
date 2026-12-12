// Formato para la interfaz (QString). La lógica real vive en core/text.* (sin Qt).
#pragma once
#include <QString>
#include <QVariant>
#include <cstdint>
#include <string>

namespace ui {

QString money(qint64 cents, bool sign = false);       // "S/ 1,234.50"
qint64  parseMoney(const QString& text);              // -1 = inválido
QString monthName(int ym, bool shortName = false);    // "Diciembre 2026" / "Dic"
QString dateText(int day);                            // "2026-12-11"
int     parseDate(const QString& text);               // -1 = inválido
QString prettyDate(int day, bool withYear = false);   // "jue 11 dic"
QString monthsText(std::uint16_t mask);               // "Cada mes" / "Jul y Dic"
QString colorHex(std::uint32_t rgb);                  // "#2F5BEA"

inline QString qs(const std::string& s) { return QString::fromStdString(s); }
inline std::string ss(const QVariant& v) { return v.toString().trimmed().toStdString(); }

} // namespace ui
