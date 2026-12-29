// The headers that most of the sources include and that change only with
// TensorFlow or the compiler: make compiles them once, into pch.h.gch, as they
// take most of the time of a build. No source includes this file, the Makefile
// gives it to each. A source still includes all it uses: clang-tidy reads it
// without this file, so scripts/lint.sh finds an #include that is missing.

#pragma once

#include <algorithm>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

#include "tensorflow/core/framework/function.pb.h"
#include "tensorflow/core/framework/graph.pb.h"
#include "tensorflow/core/framework/op_def.pb.h"
