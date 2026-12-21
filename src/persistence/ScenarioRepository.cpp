#include "persistence/ScenarioRepository.h"

#include "events/Event.h"
#include "models/Exceptions.h"
#include "simulation/SimulationEngine.h"

#include <QDateTime>
#include <QFile>
#include <QJsonArray>
#include <QJsonObject>
#include <QSaveFile>
#include <QtConcurrent/QtConcurrentRun>

namespace dr {

QJsonDocument ScenarioRepository::toDocument(const SimulationEngine& engine)
{
    QJsonObject root;
    root[QStringLiteral("application")] = QStringLiteral("DEAD RECKONING");
    root[QStringLiteral("formatVersion")] = FormatVersion;
    root[QStringLiteral("savedAt")] = QDateTime::currentDateTime().toString(Qt::ISODate);
    root[QStringLiteral("clock")] = engine.clock().totalMinutes();
    root[QStringLiteral("clockText")] = engine.clock().toLongString();
    root[QStringLiteral("initialCity")] = engine.initialCity().toJson();
    root[QStringLiteral("events")] = engine.log().toJson();
    // Informational copy of the latest state; on load it is rebuilt by replay.
    root[QStringLiteral("currentState")] = engine.snapshotJson();
    return QJsonDocument(root);
}

SaveResult ScenarioRepository::save(const QString& path, const QJsonDocument& doc)
{
    SaveResult result;
    result.path = path;
    // [CS-212: File handling] atomic write: temporary file, then rename
    QSaveFile file(path); // writes to a temp file and renames: no half-written saves
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        result.error = file.errorString();
        return result;
    }
    file.write(doc.toJson(QJsonDocument::Indented));
    if (!file.commit()) {
        result.error = file.errorString();
        return result;
    }
    result.ok = true;
    return result;
}

QFuture<SaveResult> ScenarioRepository::saveAsync(const QString& path, const SimulationEngine& engine)
{
    const QJsonDocument doc = toDocument(engine); // snapshot taken on the caller's thread
    // [CS-212: Multithreading] the file is written on a thread-pool thread
    return QtConcurrent::run([path, doc]() { return save(path, doc); });
}

void ScenarioRepository::load(const QString& path, SimulationEngine& engine)
{
    // [CS-212: File handling] read and parse a JSON scenario
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        throw PersistenceError(QStringLiteral("Cannot open '%1': %2").arg(path, file.errorString()));

    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (doc.isNull() || !doc.isObject())
        throw PersistenceError(QStringLiteral("'%1' is not valid JSON: %2").arg(path, parseError.errorString()));

    const QJsonObject root = doc.object();
    if (root.value(QStringLiteral("application")).toString() != QLatin1String("DEAD RECKONING"))
        throw PersistenceError(QStringLiteral("'%1' is not a DEAD RECKONING scenario").arg(path));
    if (root.value(QStringLiteral("formatVersion")).toInt() > FormatVersion)
        throw PersistenceError(QStringLiteral("Scenario was saved by a newer version of the application"));

    City initial = City::fromJson(root.value(QStringLiteral("initialCity")).toObject());

    std::vector<std::unique_ptr<Event>> events;
    for (const auto& v : root.value(QStringLiteral("events")).toArray())
        events.push_back(Event::fromJson(v.toObject()));

    try {
        engine.restore(std::move(initial), std::move(events),
                       SimTime(root.value(QStringLiteral("clock")).toInt(SimTime::ScenarioStart.totalMinutes())));
    } catch (const PersistenceError&) {
        throw;
    } catch (const SimulationError& e) {
        // [CS-212: Exception handling] exception translation: rethrown as PersistenceError
        // An event in the file does not fit the city: the file is inconsistent.
        throw PersistenceError(QStringLiteral("Event history could not be replayed: %1").arg(e.message()));
    }
}

} // namespace dr
