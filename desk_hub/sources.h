// Teams and leagues shown in the matches app.
// To add one, copy a line and change the name and the code.
#pragma once

// TEAM:   the number in the address of its ESPN page (.../time/_/id/86/real-madrid)
// LEAGUE: the code in the ESPN address. Some of them: "eng.1" Premier League, "esp.1" La Liga,
//         "bra.copa_do_brazil" Copa do Brasil
enum SourceType { TEAM, LEAGUE };
struct Source { const char *name; SourceType type; const char *code; };

// The names are shown on the screen; up to 12 letters fit best
const Source SOURCES[] = {
  { "Real Madrid", TEAM,   "86" },
  { "Santos",      TEAM,   "2674" },
  { "Brasileirão", LEAGUE, "bra.1" },
  { "Champions",   LEAGUE, "uefa.champions" },
};
const int NUM_SOURCES = sizeof(SOURCES) / sizeof(SOURCES[0]);
