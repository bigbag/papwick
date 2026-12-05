#pragma once

#include <cstdint>

// X(key, English text). Each user interface string has one key. A translation gives a text for each key.
// FMT_ keys are printf formats.
// clang-format off
#define PAPWICK_STRINGS(X) \
  /* Button hints */ \
  X(BACK, "back") \
  X(NEXT, "next") \
  X(OPEN, "open") \
  X(SWIPE_TO_MOVE, "Swipe to move the app") \
  X(TIME_NOT_SYNCED, "Time not synced") \
  X(TAP_FOR_SETTINGS, "Tap the icon for the app settings") \
  X(YES, "yes") \
  X(NO, "no") \
  X(CANCEL, "cancel") \
  X(DONE, "done") \
  X(UNDO, "undo") \
  X(START, "start") \
  X(PAUSE, "pause") \
  X(RESUME, "resume") \
  X(SKIP, "skip") \
  X(NEW_GAME, "new game") \
  X(NEXT_LEVEL, "next level") \
  X(HOTSPOT, "hotspot") \
  X(FORGET, "forget") \
  X(RETRY, "retry") \
  X(TALK, "talk") \
  X(STOP, "stop") \
  X(RESET, "reset") \
  /* Options */ \
  X(ON, "On") \
  X(OFF, "Off") \
  X(LOW, "Low") \
  X(MEDIUM, "Med") \
  X(HIGH, "High") \
  X(MAX, "Max") \
  X(SLEEP_30S, "30 s") \
  X(SLEEP_1MIN, "1 min") \
  X(SLEEP_2MIN, "2 min") \
  X(SLEEP_5MIN, "5 min") \
  X(NEVER, "Never") \
  X(OFF_15MIN, "15 min") \
  X(OFF_30MIN, "30 min") \
  X(OFF_1H, "1 h") \
  X(OFF_2H, "2 h") \
  X(METRIC, "Metric") \
  X(IMPERIAL, "Imperial") \
  X(SOFT, "Soft") \
  X(BRIGHT, "Bright") \
  X(EASY, "Easy") \
  X(NORMAL, "Normal") \
  X(HARD, "Hard") \
  X(AUTO, "Auto") \
  X(MANUAL, "Manual") \
  /* Shell */ \
  X(HOME, "Home") \
  X(SETTINGS, "Settings") \
  X(POWER_OFF_Q, "Power off?") \
  X(SCREEN_OFF_Q, "Screen off? (USB)") \
  X(POWER_OFF, "Power off") \
  X(OUT_OF_MEMORY, "Out of memory") \
  /* Settings */ \
  X(DEVICE, "Device") \
  X(TIME, "Time") \
  X(WIFI, "Wi-Fi") \
  X(APPS, "Apps") \
  X(ABOUT, "About") \
  X(FMT_APPS_PAGE, "Apps %d/%d") \
  X(BRIGHTNESS, "Brightness") \
  X(SLEEP, "Sleep") \
  X(AUTO_OFF, "Auto off") \
  X(SOUND, "Sound") \
  X(VIBRATION, "Vibration") \
  X(UNITS, "Units") \
  X(ZONE, "Zone") \
  X(TIME_ZONE, "Time zone") \
  X(SET_TIME, "Set time") \
  X(SYNC_NOW, "Sync now") \
  X(NOT_SYNCED, "never") \
  X(HOUR, "Hour") \
  X(MINUTE, "Minute") \
  X(DAY, "Day") \
  X(MONTH, "Month") \
  X(YEAR, "Year") \
  X(ADD_NETWORK, "Add network") \
  X(NAME, "Name") \
  X(VERSION, "Version") \
  X(BATTERY, "Battery") \
  X(FREE_RAM, "Free RAM") \
  X(RESET_ALL, "Reset all") \
  X(CLEAR_DATA, "Clear data") \
  X(FMT_ENTRIES, "%u entries") \
  X(FORGET_Q, "Forget network?") \
  X(CLEAR_DATA_Q, "Clear app data?") \
  X(RESET_ALL_Q, "Reset all data?") \
  /* Time sync and Wi-Fi setup */ \
  X(SYNC_CONNECTING, "connecting") \
  X(SYNC_GETTING_TIME, "getting time") \
  X(SYNC_DONE, "done") \
  X(SYNC_FAILED, "failed") \
  X(SYNC_NO_WIFI, "no Wi-Fi") \
  X(LOOKING_FOR_NETWORKS, "Looking for networks") \
  X(CONNECTING_TO, "Connecting to") \
  X(OPEN_ON_PHONE, "Open on phone") \
  X(JOIN_WITH_PHONE, "1. Join with phone") \
  X(OPEN_THE_PAGE, "2. Open the page") \
  X(FMT_PASSWORD, "password %s") \
  X(TIME_SYNC, "Time sync") \
  X(SAVED, "Saved") \
  X(WIFI_START_FAILED, "Wi-Fi start failed") \
  /* Games */ \
  X(NEW_GAME_Q, "New game?") \
  X(GAME_OVER, "Game over") \
  X(SOLVED, "Solved!") \
  X(WIN_2048, "2048!") \
  X(THEME, "Theme") \
  X(FMT_SCORE, "%lu   best %lu") \
  X(FMT_MOVES, "%lu moves") \
  X(LIGHTS_OUT, "Lights Out") \
  X(SOKOBAN, "Sokoban") \
  X(FMT_LEVEL, "Level %d") \
  X(FMT_MOVES_PUSHES, "%lu moves  %lu pushes") \
  X(RESTART_LEVEL_Q, "Restart level?") \
  X(RESET_TIMER_Q, "Reset the timer?") \
  X(HOLD_TO_RESTART, "Hold the screen to restart") \
  X(HOLD_TO_RESET, "Hold the screen to reset") \
  X(CONNECT4, "Four in a Row") \
  X(DIFFICULTY, "Difficulty") \
  X(YOUR_TURN, "Your turn") \
  X(THINKING, "Thinking") \
  X(YOU_WIN, "You win") \
  X(DEVICE_WINS, "Device wins") \
  X(DRAW, "Draw") \
  X(FMT_TOTALS, "you %u : %u device") \
  X(MINI_GOLF, "Mini golf") \
  X(FMT_LEVEL_PAR, "Level %d   par %s") \
  X(FMT_PAR, "par %s") \
  X(FMT_PAR_BEST, "par %s   best %s") \
  X(FMT_STARS, "%d of %d stars") \
  X(HOLD_TO_CALIBRATE, "Hold the screen to calibrate") \
  X(CALIBRATION, "Calibration") \
  X(PLACE_FLAT, "Put the device on a flat surface") \
  X(CALIBRATE, "calibrate") \
  X(NEW_BEST, "New best!") \
  X(RING_RUN, "Ring run") \
  X(RING_JUMP, "Green: jump, hold for higher") \
  X(RING_TILT, "Tilt: run faster or slower") \
  X(FMT_RING_DASH, "Tap: dash for %d coins") \
  X(FMT_BEST, "best %lu") \
  X(GRAVITY, "Gravity") \
  X(GRAVITY_TILT, "Turn the device: gravity turns") \
  X(GREEN_JUMP, "Green: jump") \
  X(GRAVITY_TAP, "Tap: swap the blocks") \
  X(MAGIC_BALL, "Magic Ball") \
  X(BALL_HINT, "Ask, then shake or tap") \
  X(ASK, "ask") \
  /* Magic ball texts in this order: 20 yes, 10 maybe, 10 no, 5 grumbles, 2 night, 2 morning. \n splits the lines. */ \
  X(BALL_FLOOR_IT, "FLOOR\nIT") \
  X(BALL_GREEN_LIGHT, "GREEN\nLIGHT") \
  X(BALL_KEEP_DRIVING, "KEEP\nDRIVING") \
  X(BALL_TAKE_EXIT, "TAKE\nTHE EXIT") \
  X(BALL_ROAD_CLEAR, "ROAD IS\nCLEAR") \
  X(BALL_FULL_SPEED, "FULL\nSPEED") \
  X(BALL_RIGHT_ROAD, "RIGHT\nROAD") \
  X(BALL_GO_FOR_IT, "GO FOR\nIT") \
  X(BALL_SMOOTH_RIDE, "SMOOTH\nRIDE") \
  X(BALL_GET_THERE, "YOU'LL\nGET THERE") \
  X(BALL_ALL_CLEAR, "ALL\nCLEAR") \
  X(BALL_HIT_GAS, "HIT THE\nGAS") \
  X(BALL_OPEN_ROAD, "OPEN\nROAD") \
  X(BALL_BUCKLE_UP, "BUCKLE\nUP") \
  X(BALL_WIND, "WIND AT\nYOUR BACK") \
  X(BALL_FAST_LANE, "FAST\nLANE") \
  X(BALL_CRUISE, "CRUISE\nON") \
  X(BALL_FULL_TANK, "FULL\nTANK") \
  X(BALL_WORTH_TRIP, "WORTH\nTHE TRIP") \
  X(BALL_SHORTCUT, "FOUND A\nSHORTCUT") \
  X(BALL_FOG, "FOG\nAHEAD") \
  X(BALL_NEXT_MILE, "ASK AT\nNEXT MILE") \
  X(BALL_DETOUR, "DETOUR\nAHEAD") \
  X(BALL_YIELD, "YIELD\nAND WAIT") \
  X(BALL_NOT_ON_MAP, "NOT ON\nTHE MAP") \
  X(BALL_CHECK_MAP, "CHECK\nTHE MAP") \
  X(BALL_SLOW_DOWN, "SLOW\nDOWN") \
  X(BALL_CLOUDS, "CLOUDS\nAHEAD") \
  X(BALL_REFUEL, "REFUEL\nFIRST") \
  X(BALL_CROSSROAD, "AT THE\nCROSSROAD") \
  X(BALL_DEAD_END, "DEAD\nEND") \
  X(BALL_ROAD_CLOSED, "ROAD\nCLOSED") \
  X(BALL_TURN_BACK, "TURN\nBACK") \
  X(BALL_WRONG_WAY, "WRONG\nWAY") \
  X(BALL_RED_LIGHT, "RED\nLIGHT") \
  X(BALL_NO_EXIT, "NO\nEXIT") \
  X(BALL_STOP_SIGN, "STOP\nSIGN") \
  X(BALL_FLAT_TIRE, "FLAT\nTIRE") \
  X(BALL_OUT_OF_GAS, "OUT OF\nGAS") \
  X(BALL_U_TURN, "MAKE A\nU-TURN") \
  X(BALL_HEARD_YOU, "I HEARD\nYOU") \
  X(BALL_STOP_ASKING, "STOP\nASKING") \
  X(BALL_ASKED, "ASKED\nALREADY") \
  X(BALL_NOTHING_CHANGED, "NOTHING\nCHANGED") \
  X(BALL_EASY, "EASY,\nDRIVER") \
  X(BALL_SLEEP, "SLEEP\nON IT") \
  X(BALL_DAYLIGHT, "ASK IN\nDAYLIGHT") \
  X(BALL_COFFEE, "COFFEE\nFIRST") \
  X(BALL_WAKE_UP, "WAKE UP\nFIRST") \
  /* Pomodoro */ \
  X(POMODORO, "Pomodoro") \
  X(FOCUS, "Focus") \
  X(SHORT_BREAK, "Short break") \
  X(LONG_BREAK, "Long break") \
  X(FMT_SESSION, "session %u of 4") \
  X(READY, "ready") \
  X(PAUSED, "paused") \
  X(START_BREAK, "start the break") \
  X(START_FOCUS, "start to focus") \
  X(START_MODE, "Start mode") \
  /* Walkie-talkie */ \
  X(WALKIE_TALKIE, "Walkie-talkie") \
  X(NO_WIFI_NETWORK, "No Wi-Fi network") \
  X(ADD_IN_SETTINGS, "Add one in Settings") \
  X(CONNECTING, "Connecting") \
  X(NO_CONNECTION, "No connection") \
  X(NO_OTHER_DEVICES, "No other devices") \
  X(SEARCHING, "Searching") \
  X(SWIPE_TO_SEARCH, "Swipe down to search") \
  X(TALKING, "Talking") \
  X(PUSH_TO_TALK, "Push green to talk") \
  X(PUSH_TO_STOP, "Push green to stop") \
  X(TAP_TO_CONNECT, "Tap a device to connect") \
  X(CONFIRM_ON_OTHER, "Confirm on the other device") \
  X(FMT_CONNECT_Q, "Connect %s?") \
  X(FMT_FORGET_Q, "Forget %s?") \
  X(FMT_ROW, "%s (%s)") \
  X(STATUS_NEW, "new") \
  X(STATUS_WAITING, "waiting") \
  X(STATUS_OFFLINE, "offline") \
  X(WAIT, "Wait") \
  X(IS_TALKING, "is talking") \
  X(BUSY, "Busy") \
  X(REFUSED, "Refused") \
  X(NO_ANSWER, "No answer") \
  X(CONNECTED, "Connected") \
  X(FORGOTTEN, "Forgotten") \
  X(NOBODY_ONLINE, "No paired device online") \
  X(LIST_FULL, "The list is full") \
  X(MIC_ERROR, "Microphone error") \
  /* Noise meter */ \
  X(NOISE_METER, "Noise meter") \
  X(NORMAL_LEVEL, "Normal level") \
  X(FMT_MAX_AVG, "max %d   avg %d") \
  X(CORRECTION, "Correction, dB") \
  X(NOISE_TAP, "Tap: normal level") \
  X(NOISE_HOLD, "Hold: calibrate") \
  X(FMT_DB, "%d dB") \
  X(FMT_LEQ, "Leq %.1f dB(A)") \
  X(DBA, "dB(A)") \
  X(OVERLOAD, "overload") \
  /* Stopwatch */ \
  X(STOPWATCH, "Stopwatch") \
  X(FMT_LAP, "Lap %d") \
  X(FMT_LAP_TIME, "Lap %d   %s") \
  X(TAP_FOR_LAP, "Tap the screen for a lap") \
  X(NO_MORE_LAPS, "No more laps") \
  /* The date on the home screen */ \
  X(MON, "Mon") X(TUE, "Tue") X(WED, "Wed") X(THU, "Thu") X(FRI, "Fri") X(SAT, "Sat") X(SUN, "Sun") \
  X(JAN, "Jan") X(FEB, "Feb") X(MAR, "Mar") X(APR, "Apr") X(MAY, "May") X(JUN, "Jun") \
  X(JUL, "Jul") X(AUG, "Aug") X(SEP, "Sep") X(OCT, "Oct") X(NOV, "Nov") X(DEC, "Dec")
// clang-format on

enum class StrId : uint16_t {
#define PAPWICK_STRING_ID(key, text) STR_##key,
  PAPWICK_STRINGS(PAPWICK_STRING_ID)
#undef PAPWICK_STRING_ID
      STR__COUNT
};

namespace i18n {

// Returns the text of id in the current language. Only English exists now.
// Call it at run time, not in a static initializer. Then a language that loads at start-up applies to all texts.
const char* get(StrId id);

}  // namespace i18n

// The key is not macro-expanded, so keys such as LOW and DEC do not clash with Arduino macros.
#define tr(key) ::i18n::get(StrId::STR_##key)
