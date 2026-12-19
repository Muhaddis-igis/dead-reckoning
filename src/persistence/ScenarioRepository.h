#pragma once
// Data layer: saves and loads scenarios as readable JSON files.
// A file stores the initial city, the full event history and the clock; the
// current state is rebuilt on load by replaying the events, so the saved
// history and the restored city can never disagree.

#include <QFuture>
#include <QJsonDocument>
#include <QString>

namespace dr {

class SimulationEngine;

struct SaveResult {
    bool ok = false;
    QString path;
    QString error;
};

class ScenarioRepository {
public:
    // 2: road paths, building outlines, map frame (format 1 files still load).
    static constexpr int FormatVersion = 2;

    // Build the JSON document for the engine's scenario (call on the GUI thread).
    static QJsonDocument toDocument(const SimulationEngine& engine);

    // Synchronous save. Returns a result instead of throwing so it can also
    // run on a worker thread.
    static SaveResult save(const QString& path, const QJsonDocument& doc);

    // Asynchronous save: serialises now, writes the file on a thread-pool
    // thread (QtConcurrent) so the interface stays responsive.
    static QFuture<SaveResult> saveAsync(const QString& path, const SimulationEngine& engine);

    // Load and replace the engine's scenario. Throws PersistenceError on any
    // problem; the engine is left unchanged in that case.
    static void load(const QString& path, SimulationEngine& engine);
};

} // namespace dr
