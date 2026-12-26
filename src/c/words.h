// Word list from Google Creative Lab's Morse Learn, scripts/words.js.
// Copyright 2018 Google Inc. Licensed under the Apache License, Version 2.0.
// Changed for Dashhund: converted to C and deduplicated.
#pragma once

static const char *const WORDS[] = {
  "EAT", "TEA", "ATE", "TIE", "TAI", "AIT", "MAT", "MET",
  "TEAM", "MATE", "MEET", "MITT", "MEAT", "AIM", "TAME", "SAME",
  "SAT", "SIT", "SET", "STEAM", "TEAMS", "MEATS", "MEETS", "MATES",
  "MATS", "TIES", "EATS", "AIMS", "SOME", "TOSS", "TIME", "MOM",
  "SOMETIMES", "OSMOSIS", "MOSS", "MOOSE", "TOMATO", "HOME", "HOT", "HAT",
  "HAM", "SHOOT", "SHOT", "MOSH", "MASH", "STASH", "HASH", "HOMES",
  "MOTH", "MATH", "THE", "SON", "NOSE", "NET", "NOT", "NOTE",
  "TENT", "SOMEONE", "MINT", "HINT", "STONE", "MOAN", "HONEST", "CAT",
  "COME", "CAN", "MATHEMATICS", "SONIC", "TONIC", "CHASE", "MATCH", "HATCH",
  "MOOCH", "NOTCH", "CASH", "CAR", "RAT", "RICE", "EAR", "RACECAR",
  "RAN", "CRAM", "CRASH", "HARM", "MONITOR", "ROAM", "RUNNER", "RUTTER",
  "HOTTER", "DAD", "DATE", "DOT", "DASH", "CRASHED", "HONED", "MINTED",
  "DIMINISH", "CREDIT", "HONORED", "CRUSH", "MINUTE", "DUST", "CRUST", "CRUSADE",
  "CRUDE", "DOCK", "MAKE", "ROCK", "RUCKUS", "KOOK", "ROOKIE", "DUCK",
  "CRUDITE", "HUNK", "THINK", "SHOCK", "LAKE", "LET", "LAND", "LOSE",
  "SMALL", "LOST", "CLOCK", "LOCK", "LUCK", "LUNCH", "DROOL", "LOUD",
  "ANGEL", "ANGLE", "LLAMA", "FAKE", "FAT", "FUN", "FUR", "FAST",
  "FLUFF", "FLUKE", "FLUSTERED", "RUFFLE", "DUFFLE", "BAT", "BALL", "BUT",
  "BLACK", "BLAST", "BACK", "BACKSIDE", "CURB", "BASKETBALL", "BASEBALL", "BALLET",
  "BOTTLE", "BUMBLE", "BABBLE", "BETTER", "RUMBLE", "PET", "PAL", "HELP",
  "UP", "PLASTER", "CRUMPLE", "POSTMARK", "PRETEND", "PUB", "LUMP", "BUMP",
  "DUMP", "HUMP", "PRESCRIBED", "GREAT", "GET", "GAME", "GAIN", "DOG",
  "BIG", "GAPING", "PAGING", "PAGE", "BAGGAGE", "PACKAGE", "RAMPAGE", "JUMP",
  "JET", "JUGGLE", "JACKET", "JAGUAR", "JAPAN", "JAM", "JETPACK", "JUNGLE",
  "VAN", "VET", "VACUUM", "VACANT", "PAVE", "VAMPIRE", "VOLCANO", "QUESTION",
  "QUICK", "QUIT", "QUILT", "QUADRATIC", "QUANTUM", "QUAINT", "QUERY", "QUAIL",
  "SQUAT", "SQUAD", "EQUAL", "WITH", "WATER", "WEAR", "WHAT", "WEATHER",
  "JAW", "PAW", "WEEKEND", "WEEK", "WAVE", "WAFFLE", "GUFFAW", "BEESWAX",
  "WAX", "TAX", "APEX", "AXEL", "FLAX", "JINX", "BOXED", "BOXER",
  "TOXIC", "DETOX", "EXILE", "EXIT", "VERY", "YES", "JELLY", "JELLYFISH",
  "WALKWAY", "YESTERDAY", "ZIPPER", "ZEBRA", "DIZZY", "GRAZE", "ZESTY", "RAZER",
  "BRAZIL", "ZONE", "JAZZ", "ZERO", "TEE", "IT", "MIME", "ITEM",
  "ME", "META", "SEEM", "SEAM", "MISS", "MIST", "ESTEEM", "STEER",
  "SEAT", "TOO", "TO", "SO", "SOOT", "MOOT", "MOAT", "MISO",
  "HOST", "TEETH", "SEETHE", "HOOT", "HOIST", "HEIST", "HASTE", "SOOTHE",
  "OH",
};
#define NUM_WORDS ((int)(sizeof(WORDS) / sizeof(WORDS[0])))
