#pragma once
#include "ItineraryEditor.h"
#include <string>
namespace weekend {
std::string executeCommand(ItineraryEditor& editor, const std::string& command);
std::string catalogJson(const POIRepository&);
}
