#!/bin/bash

# Qt Project Cleanup Script for Storage
# This removes ~290MB of generated files that can be rebuilt from source

echo "🧹 Cleaning up Qt build files for storage..."
echo "This will remove generated files but keep all source code."
echo ""

# Navigate to Poker directory
cd "$(dirname "$0")/Poker" || exit 1

echo "📊 Current size before cleanup:"
du -sh . | cut -f1

echo ""
echo "🗑️  Removing generated files..."

# Remove the largest files first
echo "  - Removing qrc_Image.cpp (208MB)..."
rm -f qrc_Image.cpp

echo "  - Removing qrc_Image.o (41MB)..."
rm -f qrc_Image.o

echo "  - Removing Poker.app (41MB)..."
rm -rf Poker.app

echo "  - Removing all object files (*.o)..."
rm -f *.o

echo "  - Removing MOC generated files..."
rm -f moc_*.cpp moc_*.o moc_predefs.h

echo "  - Removing UI generated files..."
rm -f ui_*.h

echo "  - Removing build files..."
rm -f Makefile .qmake.stash

echo ""
echo "📊 Size after cleanup:"
du -sh . | cut -f1

echo ""
echo "✅ Cleanup complete!"
echo ""
echo "📁 Files kept (source code):"
echo "  ✅ All .cpp, .hpp, .h files"
echo "  ✅ Poker.pro (project file)"
echo "  ✅ All .ui files (UI layouts)"
echo "  ✅ Image.qrc (resource file)"
echo "  ✅ All images/ directory"
echo ""
echo "🔄 To rebuild the project:"
echo "  1. cd Poker/"
echo "  2. qmake Poker.pro"
echo "  3. make"
echo "  4. open Poker.app"
echo ""
echo "💾 Project is now ready for storage/backup!"
