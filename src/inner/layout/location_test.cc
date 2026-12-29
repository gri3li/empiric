#include <optional>
#include <string>

#include "inner/layout/location.h"
#include "unit.h"

namespace empiric::inner::layout {

    // The meaning of `path` as one text: the kind, the function, the name and the
    // library; "none" for a path outside the layout.
    static std::string Meaning(const std::string& path) {
        const std::optional<Location> location = Location::Parse(path);
        if (!location) {
            return "none";
        }
        std::string kind;
        switch (location->kind) {
            case Kind::kRoot:
                kind = "root";
                break;
            case Kind::kInfo:
                kind = "info";
                break;
            case Kind::kSnapshot:
                kind = "snapshot";
                break;
            case Kind::kServer:
                kind = "server";
                break;
            case Kind::kLogdir:
                kind = "logdir";
                break;
            case Kind::kOps:
                kind = "ops";
                break;
            case Kind::kOpLibrary:
                kind = "op library";
                break;
            case Kind::kOpLibraryPath:
                kind = "op library path";
                break;
            case Kind::kOp:
                kind = "op";
                break;
            case Kind::kLibrary:
                kind = "library";
                break;
            case Kind::kFunctionDir:
                kind = "function dir";
                break;
            case Kind::kFunction:
                kind = "function";
                break;
            case Kind::kFunctionDraft:
                kind = "function draft";
                break;
            case Kind::kScope:
                kind = "scope";
                break;
            case Kind::kNode:
                kind = "node";
                break;
            case Kind::kResources:
                kind = "resources";
                break;
        }

        return kind + "|" + location->function + "|" + location->name + "|" + location->library;
    }

    DOCTEST_TEST_CASE("Location::Parse: the root and .empiric/") {
        DOCTEST_CHECK(Meaning("") == "root|||");
        DOCTEST_CHECK(Meaning("/") == "root|||");
        DOCTEST_CHECK(Meaning(".empiric") == "info|||");
        DOCTEST_CHECK(Meaning("/.empiric/graph.pb") == "snapshot|||");
        DOCTEST_CHECK(Meaning("/.empiric/server") == "server|||");
        DOCTEST_CHECK(Meaning("/.empiric/logdir") == "logdir|||");
        DOCTEST_CHECK(Meaning("/.empiric/nope") == "none");
        DOCTEST_CHECK(Meaning("/.empiric/server/x") == "none");
        DOCTEST_CHECK(Meaning("/nope") == "none");
    }

    DOCTEST_TEST_CASE("Location::Parse: the ops") {
        DOCTEST_CHECK(Meaning("/.empiric/ops") == "ops|||");
        DOCTEST_CHECK(Meaning("/.empiric/ops/tensorflow") == "op library|||tensorflow");
        DOCTEST_CHECK(Meaning("/.empiric/ops/tensorflow/MatMul") == "op||MatMul|tensorflow");
        DOCTEST_CHECK(Meaning("/.empiric/ops/mine/.library") == "op library path|||mine");
        DOCTEST_CHECK(Meaning("/.empiric/ops/tensorflow/MatMul/x") == "none");
    }

    DOCTEST_TEST_CASE("Location::Parse: the nodes and scopes of the graph") {
        DOCTEST_CHECK(Meaning("/nodes") == "scope|||");
        DOCTEST_CHECK(Meaning("nodes/y.pbtxt") == "node||y|");
        DOCTEST_CHECK(Meaning("/nodes/layer/dense/mul.pbtxt") == "node||layer/dense/mul|");
        DOCTEST_CHECK(Meaning("/nodes/layer/dense") == "scope||layer/dense|");
        DOCTEST_CHECK(Meaning("/nodes/layer/.keep.pbtxt") == "node||layer/.keep|");
        // A slash more changes nothing.
        DOCTEST_CHECK(Meaning("//nodes//layer/") == "scope||layer|");
        // An extension with no name before it is not a node.
        DOCTEST_CHECK(Meaning("/nodes/.pbtxt") == "scope||.pbtxt|");
        DOCTEST_CHECK(Meaning("/nodes/y.pbtxt~") == "scope||y.pbtxt~|");
        // Only the last part is the file of a node.
        DOCTEST_CHECK(Meaning("/nodes/y.pbtxt/x") == "scope||y.pbtxt/x|");
    }

    DOCTEST_TEST_CASE("Location::Parse: the functions") {
        DOCTEST_CHECK(Meaning("/library") == "library|||");
        DOCTEST_CHECK(Meaning("/library/f") == "function dir|f||");
        DOCTEST_CHECK(Meaning("/library/f/function.pbtxt") == "function|f||");
        DOCTEST_CHECK(Meaning("/library/f/function.pbtxt~") == "function draft|f|function.pbtxt~|");
        DOCTEST_CHECK(Meaning("/library/f/nodes") == "scope|f||");
        DOCTEST_CHECK(Meaning("/library/f/nodes/a/mul.pbtxt") == "node|f|a/mul|");
        DOCTEST_CHECK(Meaning("/library/f/a/b") == "none");
        DOCTEST_CHECK(Meaning("/library/f/function.pbtxt/x") == "none");
        // Hidden names are left for what the library has besides.
        DOCTEST_CHECK(Meaning("/library/.git") == "none");
        DOCTEST_CHECK(Meaning("/library/.git/nodes/x.pbtxt") == "none");
    }

    DOCTEST_TEST_CASE("Location::Parse: the resources, which have no extension") {
        DOCTEST_CHECK(Meaning("/resources") == "resources|||");
        DOCTEST_CHECK(Meaning("/resources/layer/w") == "resources||layer/w|");
        DOCTEST_CHECK(Meaning("/resources/w.pbtxt") == "resources||w.pbtxt|");
    }

    DOCTEST_TEST_CASE("Location: a path it makes is parsed back") {
        DOCTEST_CHECK(Location::NodePath("", "layer/mul") == "nodes/layer/mul.pbtxt");
        DOCTEST_CHECK(Location::NodePath("f", "mul") == "library/f/nodes/mul.pbtxt");
        DOCTEST_CHECK(Meaning(Location::NodePath("f", "a/mul")) == "node|f|a/mul|");
        DOCTEST_CHECK(Meaning(Location::FunctionPath("f")) == "function dir|f||");
        DOCTEST_CHECK(Meaning(Location::AreaPath("")) == "scope|||");
        DOCTEST_CHECK(Meaning(Location::AreaPath("f")) == "scope|f||");
    }

}
