#include "controllers/MapListModel.h"

namespace dr::ui {

MapListModel::MapListModel(QStringList roles, QString keyRole, QObject* parent)
    : QAbstractListModel(parent), m_roles(std::move(roles)), m_keyRole(std::move(keyRole))
{
}

int MapListModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : int(m_rows.size());
}

QVariant MapListModel::data(const QModelIndex& index, int role) const
{
    const int r = index.row();
    const int k = role - Qt::UserRole;
    if (r < 0 || r >= m_rows.size() || k < 0 || k >= m_roles.size())
        return {};
    return m_rows.at(r).value(m_roles.at(k));
}

QHash<int, QByteArray> MapListModel::roleNames() const
{
    QHash<int, QByteArray> names;
    for (int i = 0; i < m_roles.size(); ++i)
        names.insert(Qt::UserRole + i, m_roles.at(i).toUtf8());
    return names;
}

QVariantMap MapListModel::get(int row) const
{
    return (row >= 0 && row < m_rows.size()) ? m_rows.at(row) : QVariantMap();
}

int MapListModel::indexOf(const QString& key) const
{
    for (int i = 0; i < m_rows.size(); ++i)
        if (m_rows.at(i).value(m_keyRole).toString() == key)
            return i;
    return -1;
}

void MapListModel::setRows(QList<QVariantMap> rows)
{
    bool sameKeys = rows.size() == m_rows.size();
    for (int i = 0; sameKeys && i < rows.size(); ++i)
        sameKeys = rows.at(i).value(m_keyRole) == m_rows.at(i).value(m_keyRole);

    if (!sameKeys) {
        beginResetModel();
        m_rows = std::move(rows);
        endResetModel();
        emit countChanged();
        return;
    }
    // Same rows: only notify the ones whose values changed.
    for (int i = 0; i < rows.size(); ++i) {
        if (rows.at(i) == m_rows.at(i))
            continue;
        m_rows[i] = rows.at(i);
        emit dataChanged(index(i), index(i));
    }
}

} // namespace dr::ui
