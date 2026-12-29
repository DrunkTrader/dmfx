// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include "gtest_support.h"

#include <QApplication>
#include <QByteArray>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTemporaryDir>
#include <QToolButton>

#include <dm/Config/DMFXContext.h>
#include <dm/Config/MapConfig.h>
#include <dm/Config/MapOptions.h>
#include <dm/Core/DMFXInfo.h>
#include <dm/Core/MapData.h>
#include <dm/Core/TextMapToBinaryConverter.h>
#include <dm/Layout/DiffWindow.h>
#include <dm/Layout/ELFDiffWindow.h>
#include <dm/Support/Util.h>
#include <dm/Widgets/BuildSizeDiffTable.h>
#include <dm/Widgets/PaddingTableView.h>

#include <fstream>
#include <iostream>
#include <string>

namespace {

std::string writeMap(const QTemporaryDir &directory, const QString &name,
                     const std::string &codeSize) {
  const std::string textMapPath = directory.filePath(name).toStdString();
  std::ofstream(textMapPath)
      << "# Output Section and Layout\n"
         ".text\t0x1000\t"
      << codeSize
      << " # Offset: 0x1000, Alignment: 0x4, Flags: "
         "SHF_ALLOC|SHF_EXECINSTR, Type: SHT_PROGBITS\n"
         "PADDING\t0x1010\t0x20\t0xaa\n";

  DMFX::TextMapToBinaryConverter converter;
  std::string binaryMapPath;
  std::string error;
  EXPECT_TRUE(converter.convert(textMapPath, binaryMapPath, error)) << error;
  return binaryMapPath;
}

std::string cellText(const QTableWidget &table, int row, int column) {
  const auto *item = table.item(row, column);
  return item ? item->text().toStdString() : "<missing>";
}

} // namespace

TEST(TableSizeUnits, CellTextMatchesHeaderUnit) {
  QTemporaryDir directory;
  ASSERT_TRUE(directory.isValid());
  DMFX::MapConfig oldConfig;
  oldConfig.setMapFileName(writeMap(directory, "old.map", "0x500000"));
  DMFX::MapConfig newConfig;
  newConfig.setMapFileName(writeMap(directory, "new.map", "0x700000"));
  DMFX::MapData oldMapData(&oldConfig);
  DMFX::MapData newMapData(&newConfig);
  ASSERT_EQ(0, oldMapData.readBinaryMap()) << "read old map";
  ASSERT_EQ(0, newMapData.readBinaryMap()) << "read new map";

  DMFX::BuildSizeDiffTable buildSizeDiff(&oldMapData, &newMapData);
  const auto *table = buildSizeDiff.findChild<QTableWidget *>();
  ASSERT_NE(nullptr, table) << "find Build Size Diff table";
  int codeColumn = -1;
  for (int column = 0; column < table->columnCount(); ++column)
    if (table->horizontalHeaderItem(column)->text() ==
        QStringLiteral("Code (MB)"))
      codeColumn = column;
  ASSERT_NE(-1, codeColumn) << "find Code column in MB";
  EXPECT_EQ("5", cellText(*table, 0, codeColumn)) << "old size in MB";
  EXPECT_EQ("7", cellText(*table, 1, codeColumn)) << "new size in MB";
  EXPECT_EQ("+2", cellText(*table, 2, codeColumn)) << "delta in MB";
}

TEST(TableSizeUnits, PaddingOffsetsAndFillAreHexadecimal) {
  QTemporaryDir directory;
  ASSERT_TRUE(directory.isValid());
  DMFX::MapConfig config;
  config.setMapFileName(writeMap(directory, "padding.map", "0x100"));
  DMFX::MapData mapData(&config);
  ASSERT_EQ(0, mapData.readBinaryMap()) << "read map";

  DMFX::MapOptions options;
  DMFX::PaddingTableView paddingView(nullptr, &config, nullptr, &options,
                                     &mapData);
  paddingView.prepareView(DMFX::DMFXContext::defaultContext());
  const auto *table = paddingView.findChild<QTableWidget *>();
  ASSERT_NE(nullptr, table) << "find padding table";
  ASSERT_EQ(1, table->rowCount());
  EXPECT_EQ("0x10", cellText(*table, 0, 1)) << "start offset";
  EXPECT_EQ("0x30", cellText(*table, 0, 2)) << "end offset";
  EXPECT_EQ("32", cellText(*table, 0, 3)) << "padding size";
  EXPECT_EQ("0xaa", cellText(*table, 0, 4)) << "fill value";
}

TEST(TableSizeUnits, ScalesSizesAndRestoresColumns) {
  const int argc = DMFXTest::argumentCount();
  char **argv = DMFXTest::arguments();
  if (argc != 2) {
    std::cerr << "usage: " << argv[0] << " <map-file>\n";
    FAIL() << "Invalid probe arguments";
  }

  DMFX::MapConfig oldConfig;
  oldConfig.setMapFileName(argv[1]);
  DMFX::MapConfig newConfig;
  newConfig.setMapFileName(argv[1]);

  DMFX::MapData oldMapData(&oldConfig);
  DMFX::MapData newMapData(&newConfig);
  EXPECT_EQ(0, oldMapData.readBinaryMap()) << "read old map";
  EXPECT_EQ(0, newMapData.readBinaryMap()) << "read new map";

  DMFX::DMFXInfo dInfo;
  DMFX::DiffWindow diffWindow(&oldConfig, &newConfig, &dInfo, &oldMapData,
                              &newMapData);
  EXPECT_TRUE(diffWindow.validateWindow()) << "validate Diff window";
  EXPECT_NE(nullptr, diffWindow.findChild<QToolButton *>(
                         QStringLiteral("ColumnsToolButton")))
      << "find Diff Columns button";

  DMFX::ELFDiffWindow elfDiffWindow(&oldConfig, &newConfig, &dInfo, &oldMapData,
                                    &newMapData);
  EXPECT_NE(nullptr, elfDiffWindow.findChild<QToolButton *>(
                         QStringLiteral("ColumnsToolButton")))
      << "find ELF Diff Columns button";

  EXPECT_EQ(DMFX::Util::SizeUnit::KB, DMFX::Util::getSizeUnit({0, 1024, 1536}))
      << "select KB from smallest non-zero value";
  EXPECT_EQ(DMFX::Util::SizeUnit::MB,
            DMFX::Util::getSizeUnit({1024 * 1024, 3 * 1024 * 1024}))
      << "select MB from smallest non-zero value";
  EXPECT_EQ(DMFX::Util::SizeUnit::Bytes, DMFX::Util::getSizeUnit({0, 0}))
      << "all-zero values use Bytes";
  EXPECT_EQ(QStringLiteral("1.5"),
            DMFX::Util::formatSize(1536, DMFX::Util::SizeUnit::KB))
      << "format fractional KB value";
  EXPECT_EQ(QStringLiteral("+2"),
            DMFX::Util::formatSizeDelta(1024, 3072, DMFX::Util::SizeUnit::KB))
      << "format scaled size delta";
  EXPECT_EQ(QStringLiteral("1536 Bytes"), DMFX::Util::formatExactBytes(1536))
      << "format exact-byte tooltip";

  const QStringList unitlessSizeHeaders = {
      "Size",  "File Size", "Memory Size",  "Old Size",  "New Size",
      "Delta", "Padding",   "Padding Size", "Entry Size"};
  const QStringList sizeUnits = {"(Bytes)", "(KB)", "(MB)", "(GB)", "(TB)"};
  int unitHeaderCount = 0;
  int exactByteTooltipCount = 0;
  const auto tables = diffWindow.findChildren<QTableWidget *>();
  EXPECT_TRUE(tables.size() >= 4) << "find Diff tables";
  for (const auto *table : tables) {
    for (int column = 0; column < table->columnCount(); ++column) {
      const auto *header = table->horizontalHeaderItem(column);
      if (!header)
        continue;
      const QString text = header->text();
      EXPECT_FALSE(unitlessSizeHeaders.contains(text))
          << "Diff table has no unitless size header";
      bool hasSizeUnit = false;
      for (const QString &unit : sizeUnits)
        hasSizeUnit = hasSizeUnit || text.endsWith(unit);
      if (!hasSizeUnit)
        continue;
      ++unitHeaderCount;
      for (int row = 0; row < table->rowCount(); ++row) {
        const auto *item = table->item(row, column);
        if (item && item->toolTip().contains(QStringLiteral("Bytes")))
          ++exactByteTooltipCount;
      }
    }
  }
  EXPECT_EQ(13, unitHeaderCount) << "Diff unit-labeled header count";
  EXPECT_TRUE(exactByteTooltipCount > 0) << "Diff exact-byte tooltips";

  DMFX::DMFXContext::deleteDefaultContext();
  if (testing::Test::HasFailure())
    return;
  std::cout << "Table size units probe passed\n";
}
