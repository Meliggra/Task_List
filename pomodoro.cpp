#include "pomodoro.h"

enum class Phases{
    Focus = 0,
    ShortBreak = 1,
    LongBreak = 2
};

constexpr int SecondsInMinute = 60;
constexpr int DefaultFocusSeconds = 25 * SecondsInMinute;
constexpr int DefaultShortBreakSeconds = 5 * SecondsInMinute;
constexpr int DefaultLongBreakSeconds = 15 * SecondsInMinute;
constexpr int DefaultSessionsBeforeLongBreak = 4;


PomodoroTimer::PomodoroTimer()
    : phase_code(static_cast<int>(Phases::Focus)),
    completed_sessions(0),
    focus_seconds(DefaultFocusSeconds),
    short_break_seconds(DefaultShortBreakSeconds),
    long_break_seconds(DefaultLongBreakSeconds),
    long_break_enabled(false),
    sessions_before_long_break(DefaultSessionsBeforeLongBreak) {}

int PomodoroTimer::getPhaseSeconds() const {
    switch (static_cast<Phases>(phase_code)) {
    case Phases::Focus:
        return focus_seconds;
    case Phases::ShortBreak:
        return short_break_seconds;
    case Phases::LongBreak:
        return long_break_seconds;
    default:
        return focus_seconds;
    }
}

int PomodoroTimer::getCompletedSessionsCount() const {
    return completed_sessions;
}

std::string PomodoroTimer::getPhaseName() const {
    switch (static_cast<Phases>(phase_code)) {
    case Phases::Focus:
        return "Фокус";
    case Phases::ShortBreak:
        return "Короткий перерыв";
    case Phases::LongBreak:
        return "Длинный перерыв";
    default:
        return "Фокус";
    }
}

bool PomodoroTimer::isLongBreakEnabled() const {
    return long_break_enabled;
}

bool PomodoroTimer::enableLongBreak() {
    if (long_break_enabled || long_break_seconds <= 0) {
        return false;
    }

    long_break_enabled = true;
    return true;
}

bool PomodoroTimer::setPhaseDuration(int focus_sec, int short_break_sec, int long_break_sec) {
    if (focus_sec <= 0 || short_break_sec <= 0 || long_break_sec <= 0) {
        return false;
    }

    focus_seconds = focus_sec;
    short_break_seconds = short_break_sec;
    long_break_seconds = long_break_sec;
    return true;
}

void PomodoroTimer::finishCurrentPhase() {
    switch (static_cast<Phases>(phase_code)) {
    case Phases::Focus:
        ++completed_sessions;
        if (long_break_enabled && sessions_before_long_break > 0 &&
            completed_sessions % sessions_before_long_break == 0) {
            phase_code = static_cast<int>(Phases::LongBreak);
        } else {
            phase_code = static_cast<int>(Phases::ShortBreak);
        }
        break;
    case Phases::ShortBreak:
    case Phases::LongBreak:
    default:
        phase_code = static_cast<int>(Phases::Focus);
        break;
    }
}

bool PomodoroTimer::setSessionsBeforeLongBreak(int sessions) {
    if (sessions <= 0) {
        return false;
    }

    sessions_before_long_break = sessions;
    return true;
}

void PomodoroTimer::reset() {
    phase_code = static_cast<int>(Phases::Focus);
    completed_sessions = 0;
}
