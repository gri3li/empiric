// What a *_test.cc includes for its tests: doctest, by its long names only,
// DOCTEST_TEST_CASE and DOCTEST_CHECK. The headers of TensorFlow have a CHECK of
// their own, which ends the program at the first failure.

#pragma once

#define DOCTEST_CONFIG_NO_SHORT_MACRO_NAMES
#include <doctest/doctest.h>
