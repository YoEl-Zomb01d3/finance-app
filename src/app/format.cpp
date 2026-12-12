#include "format.hpp"
#include "core/text.hpp"
#include <QStringList>

using namespace fin;

namespace ui {
namespace {
constexpr const char* kMonths[] = {"Enero", "Febrero", "Marzo", "Abril", "Mayo", "Junio", "Julio",
                                   "Agosto", "Septiembre", "Octubre", "Noviembre", "Diciembre"};
constexpr const char* kMonthsShort[] = {"Ene", "Feb", "Mar", "Abr", "May", "Jun",
                                        "Jul", "Ago", "Sep", "Oct", "Nov", "Dic"};
constexpr const char* kWeek[] = {"dom", "lun", "mar", "mié", "jue", "vie", "sáb"};
} // namespace

QString money(qint64 cents, bool sign) { return QString::fromStdString(formatMoney(cents, sign)); }

qint64 parseMoney(const QString& text) { return fin::parseMoney(text.trimmed().toStdString()); }

QString monthName(int ym, bool shortName) {
    const auto m = ymMonth(ym) - 1;
    return shortName ? QString::fromUtf8(kMonthsShort[m])
                     : QStringLiteral("%1 %2").arg(QString::fromUtf8(kMonths[m])).arg(ymYear(ym));
}

QString dateText(int day) {
    const auto c = civilFromDays(day);
    return QStringLiteral("%1-%2-%3").arg(c.y, 4, 10, QLatin1Char('0'))
        .arg(c.m, 2, 10, QLatin1Char('0')).arg(c.d, 2, 10, QLatin1Char('0'));
}

int parseDate(const QString& text) {
    const auto p = text.trimmed().split('-');
    if (p.size() != 3) return -1;
    bool a, b, c;
    const int y = p[0].toInt(&a), m = p[1].toInt(&b), d = p[2].toInt(&c);
    if (!a || !b || !c || y < 1970 || y > 2200 || m < 1 || m > 12 || d < 1 || d > int(daysInMonth(y, unsigned(m)))) return -1;
    return daysFromCivil(y, unsigned(m), unsigned(d));
}

QString prettyDate(int day, bool withYear) {
    const auto c = civilFromDays(day);
    const int wd = ((day % 7) + 7 + 4) % 7;  // 1970-01-01 fue jueves
    QString s = QStringLiteral("%1 %2 %3").arg(QString::fromUtf8(kWeek[wd])).arg(c.d)
        .arg(QString::fromUtf8(kMonthsShort[c.m - 1]).toLower());
    if (withYear && c.y != civilFromDays(fin::today()).y) s += QStringLiteral(" %1").arg(c.y);
    return s;
}

QString monthsText(std::uint16_t mask) {
    if ((mask & 0xFFF) == 0xFFF) return QStringLiteral("Cada mes");
    QStringList l;
    for (int i = 0; i < 12; ++i) if (mask >> i & 1) l << QString::fromUtf8(kMonthsShort[i]);
    return l.size() == 2 ? l.join(QStringLiteral(" y ")) : l.join(QStringLiteral(", "));
}

QString colorHex(std::uint32_t c) { return QStringLiteral("#%1").arg(c & 0xFFFFFF, 6, 16, QLatin1Char('0')); }

} // namespace ui
