// The implementation of CLI11, compiled once, so that a file that includes it
// builds fast: a new CLI11 with a new impl/ file needs a new line here. compile_flags.txt defines
// CLI11_COMPILE, so <CLI/CLI.hpp> gives only declarations elsewhere; the
// definitions are here, in the order of Precompile.cpp of CLI11.
#include <CLI/impl/App_inl.hpp>
#include <CLI/impl/Argv_inl.hpp>
#include <CLI/impl/Config_inl.hpp>
#include <CLI/impl/Encoding_inl.hpp>
#include <CLI/impl/ExtraValidators_inl.hpp>
#include <CLI/impl/Formatter_inl.hpp>
#include <CLI/impl/Option_inl.hpp>
#include <CLI/impl/Split_inl.hpp>
#include <CLI/impl/StringTools_inl.hpp>
#include <CLI/impl/Validators_inl.hpp>
