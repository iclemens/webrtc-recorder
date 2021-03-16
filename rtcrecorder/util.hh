#ifndef __UTIL__
#define __UTIL__
#pragma once

#include <string>
#include <vector>

enum filter { everything, files, directories };
std::vector<std::string> listDir(std::string directory, filter f);
std::vector<std::string> listFilesRecursively(std::string directory);

#endif
