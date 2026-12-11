#pragma once

#include <QtGlobal>

namespace Wird::Protocol {

inline constexpr int Version = 1;
inline constexpr qsizetype MaxMessageBytes = 1024 * 1024;
inline constexpr char Hello[] = "hello";
inline constexpr char GetState[] = "getState";
inline constexpr char GetAyah[] = "getAyah";
inline constexpr char Command[] = "command";
inline constexpr char Shutdown[] = "shutdown";
inline constexpr char Event[] = "event";
inline constexpr char StateChanged[] = "stateChanged";
inline constexpr char ReminderDue[] = "reminderDue";
inline constexpr char PositionChanged[] = "positionChanged";
inline constexpr char ProgressChanged[] = "progressChanged";
inline constexpr char GoalChanged[] = "goalChanged";
inline constexpr char SettingsChanged[] = "settingsChanged";
inline constexpr char SurahCompleted[] = "surahCompleted";
inline constexpr char GoalReached[] = "goalReached";
inline constexpr char KhatmaCompleted[] = "khatmaCompleted";

} // namespace Wird::Protocol
