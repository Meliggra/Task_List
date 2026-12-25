#ifndef POMODORO_H
#define POMODORO_H
#include <string>


class PomodoroTimer {
private:
    int phase_code;
    int completed_sessions;
    int focus_seconds;
    int short_break_seconds;
    int long_break_seconds;
    bool long_break_enabled;
    int sessions_before_long_break;
public:
    PomodoroTimer();

    int getPhaseSeconds() const;
    int getCompletedSessionsCount() const;
    std::string getPhaseName() const;
    bool isLongBreakEnabled() const;

    bool enableLongBreak();
    bool setPhaseDuration(int focus_seconds, int short_break_seconds, int long_break_seconds);
    void finishCurrentPhase();
    bool setSessionsBeforeLongBreak(int sessions);
    void reset();
};

#endif // POMODORO_H
