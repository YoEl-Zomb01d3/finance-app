#include "devtools.hpp"
#include "backend.hpp"
#include <QDir>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QImage>
#include <QImageReader>
#include <QTemporaryDir>
#include <QUrl>
#include <cstdio>
#include <QCoreApplication>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QTimer>
#include <functional>
#include <memory>

namespace devtools {
void installScreenshots(QQmlApplicationEngine& engine) {
    if (const QString shots = qEnvironmentVariable("FINANZAS_SHOTS"); !shots.isEmpty() && !engine.rootObjects().isEmpty()) {
        auto* win = qobject_cast<QQuickWindow*>(engine.rootObjects().first());
        win->resize(qEnvironmentVariableIsSet("FINANZAS_SHOTS_W") ? qEnvironmentVariableIntValue("FINANZAS_SHOTS_W") : 1280,
                    qEnvironmentVariableIsSet("FINANZAS_SHOTS_H") ? qEnvironmentVariableIntValue("FINANZAS_SHOTS_H") : 820);
        auto shoot = std::make_shared<std::function<void(int)>>();
        *shoot = [=](int i) {
            if (i > 0) win->grabWindow().save(QStringLiteral("%1/page%2.png").arg(shots).arg(i - 1));
            if (i == 12) { QCoreApplication::quit(); return; }
            if (i == 6) QMetaObject::invokeMethod(win, "editPlanned", Q_ARG(QVariant, QVariant()));
            else if (i == 7) QMetaObject::invokeMethod(win, "newTxn", Q_ARG(QVariant, 0));
            else if (i == 8) QMetaObject::invokeMethod(win, "quickAdd");
            else if (i == 10) QMetaObject::invokeMethod(win, "openLoan", Q_ARG(QVariant, QVariant(qEnvironmentVariableIntValue("FINANZAS_SHOTS_LOAN"))));
            else if (i == 11) QMetaObject::invokeMethod(win, "showShortcuts");
            else if (i == 9) {
                if (auto* in = win->findChild<QObject*>(QStringLiteral("quickInput")))
                    in->setProperty("text", QStringLiteral("35.50 almuerzo efectivo ayer"));
            }
            else win->setProperty("page", i);
            QTimer::singleShot(900, win, [=] { (*shoot)(i + 1); });
        };
        QTimer::singleShot(600, win, [=] { (*shoot)(0); });
    }
}

// ======================= Autoprueba =======================
namespace {
int g_warnings = 0;
QElapsedTimer g_boot;     // desde antes de cargar el QML
QtMessageHandler g_prev = nullptr;
void handler(QtMsgType t, const QMessageLogContext& ctx, const QString& msg) {
    const QByteArray cat(ctx.category ? ctx.category : "");
    if (t >= QtWarningMsg && !cat.startsWith("qt.qpa") && !cat.startsWith("kf.")) {
        ++g_warnings;
        std::fprintf(stderr, "AVISO: %s\n", qPrintable(msg));
    }
    if (g_prev && t >= QtCriticalMsg) g_prev(t, ctx, msg);
}

struct T {
    int fails = 0, oks = 0;
    void check(bool c, const char* what) {
        if (c) ++oks; else { ++fails; std::fprintf(stderr, "FALLA: %s  (%s)\n", what, qPrintable(Backend::instance->lastError())); }
    }
};

qint64 idByName(const QVariantList& l, const QString& name) {
    for (const auto& v : l) if (v.toMap().value("name").toString() == name) return v.toMap().value("id").toLongLong();
    return 0;
}
qint64 idWhere(const QVariantList& l, const char* key, const QVariant& val) {
    for (const auto& v : l) if (v.toMap().value(key) == val) return v.toMap().value("id").toLongLong();
    return 0;
}
} // namespace

bool selfTestRequested() { return qEnvironmentVariableIsSet("FINANZAS_SELFTEST"); }
void captureMessages() { g_boot.start(); g_prev = qInstallMessageHandler(handler); }

static void runActions(T& t, QTemporaryDir& tmp) {
    Backend& b = *Backend::instance;
    const QString today = b.dateText(b.today());
    const auto accs = b.accounts();
    const qint64 cash = idWhere(accs, "kind", 1), credit = idWhere(accs, "kind", 2);
    const qint64 debit = idWhere(accs, "kind", 0);
    qint64 debit2 = 0;
    for (const auto& v : accs) { auto m = v.toMap(); if (m.value("kind").toInt() == 0 && m.value("id").toLongLong() != debit) { debit2 = m.value("id").toLongLong(); break; } }
    qint64 expCat = 0, incCat = 0;
    for (const auto& v : b.categories()) {
        auto m = v.toMap();
        if (!m.value("income").toBool() && !expCat) expCat = m.value("id").toLongLong();
        if (m.value("income").toBool() && !incCat) incCat = m.value("id").toLongLong();
    }
    t.check(cash && credit && debit && debit2 && expCat && incCat, "cuentas y categorías base");
    auto* model = b.txns();
    const int n0 = model->rowCount();

    // --- Movimientos
    t.check(b.saveTxn({{"kind", 0}, {"amount", "25.50"}, {"date", today}, {"account", cash}, {"category", expCat}, {"note", "Prueba gasto"}}), "gasto");
    t.check(b.saveTxn({{"kind", 1}, {"amount", "1,200.00"}, {"date", today}, {"account", debit}, {"category", incCat}, {"note", "Prueba ingreso"}}), "ingreso");
    t.check(b.saveTxn({{"kind", 2}, {"amount", "50"}, {"date", today}, {"account", debit}, {"toAccount", cash}}), "transferencia");
    t.check(b.saveTxn({{"kind", 0}, {"amount", "300"}, {"date", today}, {"account", credit}, {"category", expCat}, {"installments", 3}, {"note", "Prueba cuotas"}}), "compra en cuotas");
    t.check(model->rowCount() == n0 + 4, "la lista muestra los 4 nuevos");
    t.check(!b.saveTxn({{"kind", 0}, {"amount", "abc"}, {"date", today}, {"account", cash}}), "rechaza monto inválido");
    t.check(!b.lastError().isEmpty(), "explica el error");
    t.check(!b.saveTxn({{"kind", 2}, {"amount", "10"}, {"date", today}, {"account", cash}, {"toAccount", cash}}), "rechaza transferencia a la misma cuenta");
    t.check(!b.saveTxn({{"kind", 0}, {"amount", "10"}, {"date", "2026-13-40"}, {"account", cash}}), "rechaza fecha inválida");
    b.setTxnQuery("Prueba gasto");
    t.check(model->rowCount() == 1, "buscar");
    const qint64 gid = model->data(model->index(0), Qt::UserRole + 1).toLongLong();
    b.setTxnQuery("zzzz-nada");
    t.check(model->rowCount() == 0, "buscar sin resultados");
    b.setTxnQuery("");
    b.setTxnAccount(cash);
    t.check(model->rowCount() >= 2, "filtrar por cuenta");
    b.setTxnAccount(0);
    QVariantMap g = b.txn(gid);
    t.check(g.value("note").toString() == "Prueba gasto", "leer movimiento");
    g["amount"] = "30"; g["date"] = today;
    t.check(b.saveTxn(g), "editar movimiento");
    const int n1 = model->rowCount();
    b.removeTxn(gid);
    t.check(model->rowCount() == n1 - 1, "borrar movimiento");
    b.undo();
    t.check(model->rowCount() == n1, "deshacer borrado");

    // --- Meses y resumen
    const int cur = b.month();
    b.prevMonth(); t.check(b.month() == cur - 1, "mes anterior");
    b.nextMonth(); b.nextMonth(); t.check(b.month() == cur + 1, "mes siguiente");
    b.goToday(); t.check(b.month() == b.currentMonth(), "volver a hoy");
    t.check(b.summary().contains("remaining") && b.projection().size() == 12, "resumen y proyección");

    // --- Cuentas
    t.check(b.saveAccount({{"name", "Interbank Visa (prueba)"}, {"kind", 2}, {"limit", "3000"}, {"closeDay", 5}, {"dueDay", 25}, {"color", "#6E8FB8"}}), "nueva tarjeta");
    const qint64 ib = idByName(b.accounts(), "Interbank Visa (prueba)");
    t.check(ib != 0, "tarjeta creada");
    t.check(b.saveAccount({{"id", ib}, {"name", "Interbank Visa (prueba)"}, {"kind", 2}, {"limit", "4000"}, {"closeDay", 5}, {"dueDay", 25}, {"color", "#6E8FB8"}}), "editar cuenta");
    t.check(!b.saveAccount({{"name", ""}, {"kind", 0}}), "rechaza cuenta sin nombre");
    b.archiveAccount(ib, true);
    t.check(b.accounts().size() == accs.size() + 1, "archivar cuenta");
    b.archiveAccount(ib, false);

    // --- Categorías
    t.check(b.saveCategory({{"name", "Mascotas (prueba)"}, {"income", false}}), "nueva categoría");
    const qint64 pc = idByName(b.categories(), "Mascotas (prueba)");
    t.check(b.saveCategory({{"id", pc}, {"budget", "100"}}), "tope de categoría");
    t.check(b.saveCategory({{"id", pc}, {"archived", true}}), "archivar categoría");

    // --- Fijos
    t.check(b.saveRecurring({{"name", "Gym (prueba)"}, {"type", 2}, {"amount", "80"}, {"account", debit}, {"category", expCat}, {"day", 31}, {"monthMask", 4095}}), "nuevo fijo (día 31)");
    const qint64 rid = idByName(b.recurrings(), "Gym (prueba)");
    t.check(rid != 0 && b.registerRecurring(rid, ""), "registrar fijo");
    t.check(!b.saveRecurring({{"name", "x"}, {"type", 2}, {"amount", "10"}, {"account", debit}, {"monthMask", 0}}), "rechaza fijo sin meses");
    b.removeRecurring(rid);
    t.check(idByName(b.recurrings(), "Gym (prueba)") == 0, "borrar fijo");

    // --- Compras planificadas
    const int ym = b.currentMonth() + 2;
    for (int mode = 0; mode < 3; ++mode)
        t.check(b.savePlanned({{"name", QStringLiteral("Plan %1 (prueba)").arg(mode)}, {"amount", "900"}, {"targetYM", ym}, {"mode", mode},
                               {"installments", 3}, {"account", mode == 1 ? credit : debit}, {"category", expCat}}), "planificar compra");
    t.check(b.simulate("500", ym).value("valid").toBool(), "simular compra");
    const qint64 p0 = idByName(b.planned(), "Plan 0 (prueba)");
    t.check(b.buyPlanned(p0), "marcar comprado");
    t.check(!b.savePlanned({{"name", "Pasado"}, {"amount", "10"}, {"targetYM", b.currentMonth() - 1}}), "rechaza mes pasado");
    for (int mode = 0; mode < 3; ++mode) b.removePlanned(idByName(b.planned(), QStringLiteral("Plan %1 (prueba)").arg(mode)));
    t.check(idByName(b.planned(), "Plan 1 (prueba)") == 0, "borrar planificadas");

    // --- Ahorro
    const QString goal = b.savingsGoal();
    t.check(b.setSavingsGoal("250"), "meta de ahorro");
    b.setSavingsGoal(goal.mid(3));

    // --- Registro rápido
    t.check(b.quickPreview("12 taxi efectivo ayer").value("ok").toBool(), "vista previa rápida");
    t.check(b.quickAdd("12 taxi efectivo ayer"), "registro rápido");
    t.check(!b.quickAdd("taxi"), "rechaza sin monto");
    t.check(b.pinQuick("12 taxi efectivo"), "fijar atajo");
    t.check(b.quickPins().contains("12 taxi efectivo"), "atajo fijado aparece");
    b.unpinQuick("12 taxi efectivo");
    t.check(!b.quickPins().contains("12 taxi efectivo"), "quitar atajo");
    b.quickAdd("12 taxi efectivo");
    t.check(!b.frequents().isEmpty(), "detecta frecuentes");

    // --- Préstamos
    t.check(b.saveLoan({{"person", "Prueba Ana"}, {"lent", true}, {"amount", "400"}, {"account", cash}, {"date", today}, {"due", b.dateText(b.today() + 7)}}), "prestar dinero");
    t.check(b.saveLoan({{"person", "Prueba Luis"}, {"lent", false}, {"amount", "500"}, {"account", 0}, {"date", today}}), "me prestaron (sin cuenta)");
    t.check(!b.saveLoan({{"person", ""}, {"amount", "10"}, {"date", today}}), "rechaza préstamo sin persona");
    t.check(!b.saveLoan({{"person", "X"}, {"amount", "10"}, {"date", today}, {"due", b.dateText(b.today() - 5)}}), "rechaza pago antes del préstamo");
    const qint64 ana = idWhere(b.loans(), "person", "Prueba Ana"), luis = idWhere(b.loans(), "person", "Prueba Luis");
    t.check(b.loanTotals().value("owedToMe").toLongLong() >= 40000, "total me deben");
    t.check(b.loanMove({{"loan", ana}, {"repay", true}, {"amount", "150"}, {"account", cash}}), "pago parcial");
    t.check(!b.loanMove({{"loan", ana}, {"repay", true}, {"amount", "9999"}, {"account", cash}}), "rechaza pagar de más");
    t.check(b.loanMove({{"loan", ana}, {"repay", false}, {"amount", "50"}, {"account", cash}}), "prestar más");
    t.check(b.loanHistory(ana).size() == 3, "historial");
    t.check(b.loanMove({{"loan", luis}, {"repay", true}, {"amount", "500"}, {"account", debit}}), "saldar deuda");
    bool settled = false;
    for (const auto& v : b.loans()) if (v.toMap().value("id").toLongLong() == luis) settled = v.toMap().value("settled").toBool();
    t.check(settled, "queda saldado");
    b.closeLoan(ana, true); b.closeLoan(ana, false);
    t.check(b.people().size() >= 1, "resumen por persona");
    t.check(b.saveLoan({{"id", ana}, {"person", "Prueba Ana"}, {"date", today}, {"note", "editado"}}), "editar préstamo");

    // --- Exportar y copia
    const QString csv = tmp.filePath("mes.csv"), bak = tmp.filePath("copia.db");
    t.check(b.exportCsv(QUrl::fromLocalFile(csv)) && QFileInfo(csv).size() > 50, "exportar CSV");
    t.check(b.backup(QUrl::fromLocalFile(bak)) && QFileInfo(bak).size() > 4096, "copia de seguridad");

    // --- Tema
    const bool d = b.dark();
    b.setDark(!d); t.check(b.dark() == !d, "cambiar tema"); b.setDark(d);
}

void installSelfTest(QQmlApplicationEngine& engine) {
    if (!selfTestRequested() || engine.rootObjects().isEmpty()) return;
    auto* win = qobject_cast<QQuickWindow*>(engine.rootObjects().first());
    auto t = std::make_shared<T>();
    auto tmp = std::make_shared<QTemporaryDir>();
    QElapsedTimer at; at.start();
    runActions(*t, *tmp);
    const double actMs = at.nsecsElapsed() / 1e6;
    std::fprintf(stderr, "Acciones: %d bien, %d fallas · %.1f ms en total (%.2f ms c/u)\n",
                 t->oks, t->fails, actMs, actMs / std::max(1, t->oks + t->fails));

    // Interfaz: cada página en 3 anchos y cada diálogo en ambos temas.
    qint64 loanId = 0, txnId = 0;
    for (const auto& v : Backend::instance->loans()) { loanId = v.toMap().value("id").toLongLong(); break; }
    auto* model = Backend::instance->txns();
    if (model->rowCount()) txnId = model->data(model->index(0), Qt::UserRole + 1).toLongLong();
    const QVariant acc = Backend::instance->accounts().value(0), rec = Backend::instance->recurrings().value(0);

    using Step = std::function<void()>;
    auto steps = std::make_shared<std::vector<Step>>();
    for (int w : {700, 1100, 1920})
        for (int p = 0; p < 6; ++p)
            steps->push_back([=] { win->resize(w, 900); win->setProperty("page", p); });
    for (int theme = 0; theme < 2; ++theme) {
        steps->push_back([=] { win->resize(1280, 860); Backend::instance->setDark(!Backend::instance->dark()); });
        auto dlg = [=](const char* fn, QVariant arg = {}, bool hasArg = false) {
            steps->push_back([=] {
                QMetaObject::invokeMethod(win, "closeDialogs");
                if (hasArg) QMetaObject::invokeMethod(win, fn, Q_ARG(QVariant, arg));
                else QMetaObject::invokeMethod(win, fn);
            });
        };
        dlg("newTxn", 0, true); dlg("newTxn", 1, true); dlg("newTxn", 2, true);
        dlg("editTxn", txnId, true);
        dlg("editAccount", QVariant(), true); dlg("editAccount", acc, true);
        dlg("editRecurring", QVariant(), true); dlg("editRecurring", rec, true);
        dlg("editPlanned", QVariant(), true);
        dlg("quickAdd"); dlg("newLoan", true, true); dlg("newLoan", false, true);
        dlg("openLoan", loanId, true); dlg("showShortcuts");
        steps->push_back([=] { QMetaObject::invokeMethod(win, "closeDialogs"); });
    }

    // Latencia de cada paso: desde el cambio hasta el primer cuadro dibujado (frameSwapped).
    auto worst = std::make_shared<double>(0.0);
    auto worstAt = std::make_shared<size_t>(0);
    auto total = std::make_shared<double>(0.0);
    auto clock = std::make_shared<QElapsedTimer>();
    auto waiting = std::make_shared<bool>(false);
    auto current = std::make_shared<size_t>(0);
    QObject::connect(win, &QQuickWindow::frameSwapped, win, [=] {
        if (!*waiting) return;
        *waiting = false;
        const double ms = clock->nsecsElapsed() / 1e6;
        *total += ms;
        if (ms > *worst) { *worst = ms; *worstAt = *current; }
    });
    auto run = std::make_shared<std::function<void(size_t)>>();
    *run = [=](size_t i) {
        if (i < steps->size()) {
            *current = i; *waiting = true; clock->start();
            (*steps)[i]();
            win->update();
            QTimer::singleShot(160, win, [=] { (*run)(i + 1); });
            return;
        }
        std::fprintf(stderr, "Interfaz: %zu pasos, %d avisos de QML\n", steps->size(), g_warnings);
        std::fprintf(stderr, "Tiempo hasta el primer cuadro: promedio %.1f ms · peor %.1f ms (paso %zu)\n",
                     *total / double(steps->size()), *worst, *worstAt);
        // Presupuesto de latencia: 100 ms (FINANZAS_SELFTEST_MAXMS lo sube en CI, donde se dibuja por software).
        const double budget = qEnvironmentVariableIsSet("FINANZAS_SELFTEST_MAXMS")
                                  ? qEnvironmentVariable("FINANZAS_SELFTEST_MAXMS").toDouble() : 100.0;
        const bool ok = t->fails == 0 && g_warnings == 0 && *worst < budget;
        std::fprintf(stderr, ok ? "AUTOPRUEBA OK\n" : "AUTOPRUEBA CON ERRORES\n");
        QCoreApplication::exit(ok ? 0 : 1);
    };
    std::fprintf(stderr, "Cargar la interfaz: %lld ms\n", g_boot.elapsed());
    auto firstShown = std::make_shared<bool>(false);
    QObject::connect(win, &QQuickWindow::frameSwapped, win, [=] {
        if (*firstShown) return;
        *firstShown = true;
        std::fprintf(stderr, "Ventana visible (primer cuadro): %lld ms\n", g_boot.elapsed());
    });
    QTimer::singleShot(300, win, [=] { (*run)(0); });
}

// ======================= Ícono =======================
bool renderIcon() {
    const QString out = qEnvironmentVariable("FINANZAS_RENDER_ICON");
    if (out.isEmpty()) return false;
    QDir().mkpath(out);
    for (int s : {16, 24, 32, 48, 64, 128, 256}) {
        QImageReader r(QStringLiteral(":/qt/qml/Finanzas/assets/icon.svg"));   // plugin SVG de Qt
        r.setScaledSize(QSize(s, s));
        const QImage img = r.read();
        if (img.isNull()) { std::fprintf(stderr, "No se pudo leer el SVG: %s\n", qPrintable(r.errorString())); return true; }
        img.save(QStringLiteral("%1/icon-%2.png").arg(out).arg(s));
    }
    return true;
}
}
