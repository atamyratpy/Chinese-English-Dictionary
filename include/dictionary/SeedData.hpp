// SeedData.hpp
// Built-in starter content for the Chinese-English dictionary.
//
// Why compile seed data instead of shipping a hand-written CSV?
//   The CSV writer is the only component that knows the escaping rules, so the
//   first run generates data/dictionary.csv through CsvStorage::save().  That
//   guarantees the shipped data is exactly what the loader/parser accepts and
//   avoids a second, hand-maintained format definition.

#pragma once

#include <vector>

#include "dictionary/Types.hpp"

namespace dictionary {

/// ~50 common English headwords with Chinese senses and example sentences.
std::vector<Entry> builtinEntries();

}  // namespace dictionary
