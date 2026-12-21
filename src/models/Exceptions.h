#pragma once
// Exception hierarchy of the application. Rules throw these; the GUI catches
// them and shows the message, so an invalid request never corrupts state.

#include <QString>
#include <stdexcept>

namespace dr {

// [CS-212: Exception handling] base of the application's exceptions
class SimulationError : public std::runtime_error {
public:
    explicit SimulationError(const QString& message)
        : std::runtime_error(message.toStdString()), m_message(message) {}

    const QString& message() const noexcept { return m_message; }

private:
    QString m_message;
};

// The chosen entity cannot be the target of the requested action.
// [CS-212: Inheritance] exception hierarchy; constructors inherited with using
class InvalidTargetError : public SimulationError {
public:
    using SimulationError::SimulationError;
};

// The action is valid in general but not in the current state
// (e.g. dispatching a vehicle that is already busy).
class InvalidOperationError : public SimulationError {
public:
    using SimulationError::SimulationError;
};

// Reading or writing a scenario file failed.
class PersistenceError : public SimulationError {
public:
    using SimulationError::SimulationError;
};

// A map file (GeoPackage) could not be read or does not fit the import settings.
class GeoDataError : public PersistenceError {
public:
    using PersistenceError::PersistenceError;
};

} // namespace dr
