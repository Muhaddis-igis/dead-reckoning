#pragma once
// Exception hierarchy of the application. Rules throw these; the GUI catches
// them and shows the message, so an invalid request never corrupts state.

#include <QString>
#include <stdexcept>

namespace dr {

class SimulationError : public std::runtime_error {
public:
    explicit SimulationError(const QString& message)
        : std::runtime_error(message.toStdString()), m_message(message) {}

    const QString& message() const noexcept { return m_message; }

private:
    QString m_message;
};

// The chosen entity cannot be the target of the requested action.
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

} // namespace dr
