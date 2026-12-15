#pragma once
// Generic list model for QML: each row is a QVariantMap, each map key is a
// role. setRows() works out whether rows were only updated (emits
// dataChanged, so QML delegates and their 3D nodes are kept) or the set of
// rows changed (model reset). This keeps the 3D scene in step with the C++
// model without recreating every object on each change.

#include <QAbstractListModel>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

namespace dr::ui {

class MapListModel : public QAbstractListModel {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Provided by SimulationController")
    Q_PROPERTY(int count READ count NOTIFY countChanged)
public:
    // keyRole: the map key that identifies a row (e.g. "entityId").
    MapListModel(QStringList roles, QString keyRole, QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const { return int(m_rows.size()); }
    Q_INVOKABLE QVariantMap get(int row) const;
    Q_INVOKABLE int indexOf(const QString& key) const;

    void setRows(QList<QVariantMap> rows);

signals:
    void countChanged();

private:
    QStringList m_roles;
    QString m_keyRole;
    QList<QVariantMap> m_rows;
};

} // namespace dr::ui
