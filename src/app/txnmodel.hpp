// Lista de movimientos para QML. No copia datos: guarda índices al vector del Store.
#pragma once
#include <QAbstractListModel>
#include <QQmlEngine>
#include "core/store.hpp"

class TxnModel : public QAbstractListModel {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Lo crea Backend")
public:
    enum Roles { IdRole = Qt::UserRole + 1, DateRole, DayLabelRole, KindRole, AmountRole, AmountTextRole,
                 TitleRole, SubtitleRole, AccountRole, ToAccountRole, CategoryRole, InstallmentsRole,
                 NoteRole, ColorRole };
    explicit TxnModel(fin::Store& s, QObject* parent = nullptr) : QAbstractListModel(parent), s_(s) {}
    int rowCount(const QModelIndex& = {}) const override { return static_cast<int>(ids_.size()); }
    QVariant data(const QModelIndex& idx, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    // Si el filtro no cambió, aplica solo las diferencias (filas insertadas/borradas):
    // la lista anima esas filas en vez de redibujarse completa.
    void refresh(fin::YM ym, qint64 account, const QString& query);
private:
    fin::Store& s_;
    std::vector<std::uint32_t> rows_;  // índices en s_.txns (sin copiar movimientos)
    std::vector<std::int64_t> ids_;    // ids de esas filas, para calcular diferencias
    QString key_;
};
