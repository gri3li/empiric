// empiric: the client of a mount of empiricd, for what files alone do not give.

#include "cmd/empiric/router.h"
#include "inner/log/stderr_holder.h"

int main(int argc, char* argv[]) {
    // First, or no message is seen.
    empiric::inner::log::StderrHolder().Release();

    return empiric::cmd::empiric::Router().Run(argc, argv);
}
