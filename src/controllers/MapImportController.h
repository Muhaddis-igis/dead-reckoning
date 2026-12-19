#pragma once
// Bridge between the import dialog (QML) and the GeoPackage importer.
// Inspects a file (layers, fields, value counts, suggested settings), runs
// the import on a worker thread (QtConcurrent) and hands the finished City
// to the SimulationController. Settings travel as plain QVariantMaps so QML
// never sees the C++ types.

#include "geodata/MapImporter.h"

#include <QObject>
#include <QUrl>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

namespace dr::ui {

class SimulationController;

class MapImportController : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Owned by SimulationController")
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)

public:
    explicit MapImportController(SimulationController& simulation, QObject* parent = nullptr);

    bool busy() const { return m_busy; }

    // {ok, error, path, fileName, layers:[...], settings:{...}, reference:{x, y, text}}
    Q_INVOKABLE QVariantMap inspect(const QUrl& file) const;
    // Suggested settings after the user picked other layers.
    Q_INVOKABLE QVariantMap suggestFor(const QString& path, const QString& buildingLayer, const QString& roadLayer) const;
    // [{value, count, role}] for one field (role = suggested role key).
    Q_INVOKABLE QVariantList fieldValues(const QString& path, const QString& layer, const QString& field) const;
    // [{key, label}] for the role choosers.
    Q_INVOKABLE QVariantList roleOptions() const;
    // Starts the import; finished() reports the result.
    Q_INVOKABLE void start(const QVariantMap& settings);

    // Synchronous import with the suggested settings (command line --map).
    // extraRoles: "field=value=Role" entries applied on top of the suggestion.
    bool importWithDefaults(const QString& path, const QStringList& extraRoles = {}, QString* error = nullptr);

    static QVariantMap toMap(const MapImportSettings& s);
    static MapImportSettings fromMap(const QVariantMap& m);
    static QVariantMap reportToMap(const ImportReport& r);
    static QString summary(const ImportReport& r);

signals:
    void busyChanged();
    void finished(bool ok, const QString& message, const QVariantMap& report);

private:
    void apply(ImportResult result);

    SimulationController& m_simulation;
    bool m_busy = false;
};

} // namespace dr::ui
