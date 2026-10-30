// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include "gtest_support.h"

#include <dm/Config/MapConfig.h>
#include <dm/Core/MapData.h>
#include <dm/Widgets/InputSectionsTableData.h>
#include <dm/Widgets/SymbolsTableData.h>

#include <map>
#include <set>
#include <string>

TEST(DiscardedRecords, FiltersDisplayDataWithoutChangingSourceIDs) {
  ASSERT_EQ(4, DMFXTest::argumentCount());
  DMFX::MapConfig config;
  config.setMapFileName(DMFXTest::arguments()[1]);
  DMFX::MapData data(&config);
  ASSERT_EQ(0, data.readBinaryMap());
  ASSERT_EQ(6, data.getInputSectionVector().size());
  ASSERT_EQ(10, data.getResolvedSymbolVector().size());
  DMFX::InputSectionsTableData sections(&config, nullptr, &data);
  ASSERT_TRUE(sections.prepareInputSectionsData());
  std::set<uint64_t> sectionIDs;
  for (const auto &row : sections.getRows())
    sectionIDs.insert(row.id);
  EXPECT_EQ((std::set<uint64_t>{1, 4, 5}), sectionIDs);
  EXPECT_EQ((std::vector<uint64_t>{1, 4, 5}),
            data.getInputSectionIDsForRule(1));
  EXPECT_EQ((std::vector<uint64_t>{1}), data.getSymbolIDsForInputSection(1));
  EXPECT_TRUE(data.getSymbolIDsForInputSection(2).empty());
  EXPECT_TRUE(data.getSymbolIDsForInputSection(3).empty());
  DMFX::SymbolsTableData symbols(&config, nullptr, &data);
  ASSERT_TRUE(symbols.prepareSymbolsData());
  std::set<uint64_t> symbolIDs;
  for (const auto &row : symbols.getRows())
    symbolIDs.insert(row.id);
  EXPECT_EQ((std::set<uint64_t>{1, 4, 5, 8, 9}), symbolIDs);
  for (const uint64_t index : {2, 3, 6, 7})
    EXPECT_TRUE(data.isDiscardedSymbol(index));
  for (const uint64_t index : {1, 4, 5, 8, 9})
    EXPECT_FALSE(data.isDiscardedSymbol(index));
  EXPECT_FALSE(data.isDiscardedSymbol(999));
  std::set<std::string> analysisSections;
  for (const auto &section : data.getInputAnalysisInputSectionVector())
    if (!data.getInputSectionName(section).empty())
      analysisSections.insert(data.getInputSectionName(section));
  EXPECT_EQ((std::set<std::string>{".retained", ".retained_zero"}),
            analysisSections);
  std::set<std::string> analysisSymbols;
  for (const auto &symbol : data.getInputAnalysisResolvedSymbolVector())
    if (!data.getSymbolName(symbol).empty())
      analysisSymbols.insert(data.getSymbolName(symbol));
  EXPECT_EQ((std::set<std::string>{"retained_symbol", "retained_zero_symbol",
                                   "retained_absolute", "retained_common"}),
            analysisSymbols);
  const auto diffs =
      DMFX::MapData::buildOutputSectionSymbolDiff(nullptr, &data);
  std::set<std::string> addedSymbols;
  for (const auto &section : diffs)
    for (const auto &symbol : section.added_symbols)
      if (!symbol.symbol_name.empty())
        addedSymbols.insert(symbol.symbol_name);
  EXPECT_EQ((std::set<std::string>{"retained_symbol", "retained_zero_symbol",
                                   "retained_absolute", "retained_common",
                                   "retained_debug_symbol"}),
            addedSymbols);
}

TEST(DiscardedRecords, DisplaysELFFallbackWhenAllMapSymbolsAreExcluded) {
  ASSERT_EQ(4, DMFXTest::argumentCount());
  DMFX::MapConfig config;
  config.setMapFileName(DMFXTest::arguments()[2]);
  config.setELFFileName(DMFXTest::arguments()[3]);
  DMFX::MapData data(&config);
  ASSERT_EQ(0, data.readBinaryMap());
  const auto &elfSymbols = data.getELFSymbolInfo();
  ASSERT_FALSE(elfSymbols.empty());
  for (size_t index = 1; index < data.getResolvedSymbolVector().size(); ++index)
    EXPECT_TRUE(data.isDiscardedSymbol(index));
  DMFX::SymbolsTableData symbols(&config, nullptr, &data);
  ASSERT_TRUE(symbols.prepareSymbolsData());
  ASSERT_EQ(elfSymbols.size(), symbols.getRows().size());
  std::map<uint64_t, const DMFX::MapData::SymbolELFInfo *> expected;
  for (const auto &symbol : elfSymbols)
    expected.emplace(symbol.index, &symbol);
  for (const auto &row : symbols.getRows()) {
    const auto found = expected.find(row.id);
    ASSERT_NE(expected.end(), found);
    const auto &symbol = *found->second;
    EXPECT_EQ(symbol.name.empty() ? "<?>" : symbol.name, row.name);
    EXPECT_EQ(symbol.size, row.size);
    EXPECT_EQ(symbol.value, row.value);
    EXPECT_EQ(symbol.section_index, row.outputSectionID);
    EXPECT_EQ(symbol.section_name, row.outputSection);
    EXPECT_EQ(symbol.type_name, row.type);
    EXPECT_EQ(symbol.binding_name, row.binding);
    EXPECT_EQ(std::string::npos, row.name.find("excluded_"));
  }
  EXPECT_TRUE(symbols.prepareSymbolsData());
  EXPECT_EQ(elfSymbols.size(), symbols.getRows().size());
  DMFX::InputSectionsTableData sections(&config, nullptr, &data);
  EXPECT_FALSE(sections.prepareInputSectionsData());
  EXPECT_TRUE(sections.getRows().empty());
}
